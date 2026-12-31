// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/athena/LArTables.h"

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <initializer_list>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "CaloIdentifier/CaloCell_ID.h"
#include "CaloIdentifier/LArEM_ID.h"
#include "CaloIdentifier/LArFCAL_ID.h"
#include "CaloIdentifier/LArHEC_ID.h"
#include "GaudiKernel/SmartIF.h"
#include "GeoModelInterfaces/IGeoModelSvc.h"
#include "GeoModelUtilities/DecodeVersionKey.h"
#include "LArGeoCode/VDetectorParameters.h"
#include "LArReadoutGeometry/FCAL_ChannelMap.h"
#include "LArReadoutGeometry/HECDetectorManager.h"
#include "RDBAccessSvc/IRDBAccessSvc.h"

namespace lorentzet::athena {
namespace {

// The fields of a cell packed in one key, 12 bits each; fields outside [-2048, 2047] make no key.
std::optional<std::uint64_t> cellKey(std::initializer_list<int> fields) {
    std::uint64_t key = 0;
    for (const int field : fields) {
        if (field < -2048 || field > 2047) {
            return std::nullopt;
        }
        key = (key << 12U) | static_cast<std::uint64_t>(field + 2048);
    }
    return key;
}

struct Tube {
    int sampling = 0;
    int copy = 0;
    unsigned int key = 0;
    unsigned int tile = 0;
    float x = 0;
    float y = 0;
    std::string hv;
};

struct Tables {
    std::unordered_map<std::uint64_t, Identifier::value_type> em;
    std::unordered_map<std::uint64_t, Identifier::value_type> hec;
    std::unordered_map<std::uint64_t, Identifier::value_type> fcal;
    // The cells in the order of the CaloCell_ID hash, and that hash for each cell.
    std::vector<Identifier::value_type> caloCells;
    std::unordered_map<Identifier::value_type, unsigned int> caloHashes;
    CaloCell_ID caloCellId;
    std::map<std::pair<std::string, int>, double, std::less<>> parameters;
    std::string larTag;
    std::string larNode;
    std::map<std::string, std::vector<std::map<std::string, double>>> records;
    std::unique_ptr<HECDetectorManager> hecManager;
    std::unique_ptr<FCAL_ChannelMap> fcalMap;
};

std::unique_ptr<Tables> &tablesSlot() {
    static std::unique_ptr<Tables> tables;
    return tables;
}

std::atomic<std::uint64_t> &misses() {
    static std::atomic<std::uint64_t> count{0};
    return count;
}

const Tables &loaded() {
    const auto &tables = tablesSlot();
    if (!tables) {
        throw std::runtime_error("LAr tables requested before loadLArTables()");
    }
    return *tables;
}

std::runtime_error malformed(const std::string &path, std::size_t line) {
    return std::runtime_error("LAr tables: malformed line " + std::to_string(line) + " in " + path);
}

std::ifstream open(const std::string &path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("LAr tables: cannot open " + path +
                                 " (scripts/export_lar_tables.sh writes it)");
    }
    return input;
}

void readCells(const std::string &path, Tables &tables) {
    std::ifstream input = open(path);
    std::string line;
    std::size_t number = 0;
    bool checks = false;
    // The cells of each helper by their hash in that helper: EM, HEC and FCAL.
    std::array<std::vector<std::optional<Identifier::value_type>>, 3> byHash;
    while (std::getline(input, line)) {
        ++number;
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream fields(line);
        std::string kind;
        fields >> kind;
        if (kind == "checks") {
            checks = true;
            continue;
        }
        std::array<int, 5> f{};
        Identifier::value_type compact = 0;
        unsigned int hash = 0;
        const int count = kind == "fcal" ? 4 : 5;
        for (int i = 0; i < count; ++i) {
            fields >> f.at(static_cast<std::size_t>(i));
        }
        fields >> compact >> hash;
        if (!fields) {
            throw malformed(path, number);
        }
        auto &table = kind == "em" ? tables.em : kind == "hec" ? tables.hec : tables.fcal;
        if (kind != "em" && kind != "hec" && kind != "fcal") {
            throw malformed(path, number);
        }
        const auto key = count == 4 ? cellKey({f[0], f[1], f[2], f[3]})
                                    : cellKey({f[0], f[1], f[2], f[3], f[4]});
        if (!key || !table.emplace(*key, compact).second) {
            throw malformed(path, number);
        }
        auto &cells = byHash.at(kind == "em" ? 0 : kind == "hec" ? 1 : 2);
        if (hash >= cells.size()) {
            cells.resize(hash + 1);
        }
        if (cells.at(hash)) {
            throw malformed(path, number);
        }
        cells.at(hash) = compact;
    }
    if (!checks || tables.em.empty() || tables.hec.empty() || tables.fcal.empty()) {
        throw std::runtime_error("LAr tables: " + path + " is incomplete");
    }
    // CaloCell_ID numbers the cells of LArEM_ID, LArHEC_ID and LArFCAL_ID one after the other, each
    // helper from the end of the previous one (CaloCell_Base_ID::initialize in Athena), so the hash
    // of every helper has to run over all its cells with no gap.
    for (const auto &cells : byHash) {
        for (const auto &cell : cells) {
            if (!cell) {
                throw std::runtime_error("LAr tables: " + path + " has a gap in the cell hashes");
            }
            tables.caloHashes.emplace(*cell, static_cast<unsigned int>(tables.caloCells.size()));
            tables.caloCells.push_back(*cell);
        }
    }
}

// The name of a tile as FCAL_ChannelMap::add_tube reads it: the eta index in characters 6 to 8 and
// the phi index in characters 3 and 4.
std::string tileName(unsigned int tile) {
    const unsigned int phi = tile & 0xFFFFU;
    const unsigned int eta = tile >> 16U;
    if (phi > 99 || eta > 999) {
        throw std::runtime_error("LAr tables: FCAL tile out of range");
    }
    std::ostringstream name;
    name << "T0-" << (phi < 10 ? "0" : "") << phi << '-' << (eta < 100 ? "0" : "")
         << (eta < 10 ? "0" : "") << eta;
    return name.str();
}

// Rebuilds the tube map with the add_tube calls of Athena, in the order of the copy numbers, and
// checks that every tube reads back as exported.
std::unique_ptr<FCAL_ChannelMap> buildFcalMap(int flags, const std::vector<Tube> &tubes) {
    auto map = std::make_unique<FCAL_ChannelMap>(flags);
    for (const Tube &tube : tubes) {
        const int i = static_cast<int>(tube.key & 0xFFFFU) - 200;
        const int j = static_cast<int>(tube.key >> 16U) - 200;
        map->add_tube(tileName(tube.tile), tube.sampling, 0, i, j, tube.x / 10., tube.y / 10.,
                      tube.hv);
    }
    map->finish();
    for (const Tube &tube : tubes) {
        const auto found = map->getTubeByCopyNumber(tube.sampling, tube.copy);
        if (found->first != tube.key || found->second.get_tileName() != tube.tile ||
            found->second.x() != tube.x || found->second.y() != tube.y) {
            throw std::runtime_error("LAr tables: FCAL tube " + std::to_string(tube.copy) +
                                     " of sampling " + std::to_string(tube.sampling) +
                                     " does not read back as exported");
        }
    }
    return map;
}

void readGeometry(const std::string &path, Tables &tables) {
    std::ifstream input = open(path);
    std::string line;
    std::size_t number = 0;
    std::vector<HECLongBlock::Dimensions> blocks;
    std::vector<std::vector<std::optional<HECRadialSegment>>> segments;
    std::vector<Tube> tubes;
    int fcalFlags = -1;
    while (std::getline(input, line)) {
        ++number;
        if (line.empty() || line[0] == '#') {
            continue;
        }
        std::istringstream fields(line);
        std::string kind;
        fields >> kind;
        if (kind == "parameter") {
            std::string name;
            std::string index;
            double value = 0;
            fields >> name >> index >> value;
            const int i = index == "-" ? INT_MIN : std::stoi(index);
            tables.parameters[{name, i}] = value;
        } else if (kind == "hecblock") {
            std::size_t index = 0;
            HECLongBlock::Dimensions block;
            unsigned int count = 0;
            fields >> index >> block.blockNumber >> block.depth >> block.innerRadius >>
                block.outerRadius >> block.frontPlateThickness >> count;
            if (index != blocks.size()) {
                throw malformed(path, number);
            }
            blocks.push_back(block);
            segments.emplace_back(count);
        } else if (kind == "hecsegment") {
            std::size_t block = 0;
            std::size_t segment = 0;
            std::string first;
            fields >> block >> segment >> first;
            if (first != "none") {
                double maxVal = 0;
                fields >> maxVal;
                segments.at(block).at(segment).emplace(std::stod(first), maxVal);
            }
        } else if (kind == "fcalinvert") {
            int x = 0;
            int xy = 0;
            fields >> x >> xy;
            fcalFlags = (x != 0 ? 1 : 0) | (xy != 0 ? 2 : 0);
        } else if (kind == "fcaltube") {
            Tube tube;
            fields >> tube.sampling >> tube.copy >> tube.key >> tube.tile >> tube.x >> tube.y >>
                tube.hv;
            if (tube.hv == "-") {
                tube.hv.clear();
            }
            tubes.push_back(tube);
        } else if (kind == "larkey") {
            fields >> tables.larTag >> tables.larNode;
        } else if (kind == "record") {
            std::string table;
            std::size_t row = 0;
            std::string column;
            double value = 0;
            fields >> table >> row >> column >> value;
            auto &rows = tables.records[table];
            if (row >= rows.size()) {
                rows.resize(row + 1);
            }
            rows.at(row)[column] = value;
        } else {
            throw malformed(path, number);
        }
        if (!fields) {
            throw malformed(path, number);
        }
    }
    if (blocks.empty() || tubes.empty() || fcalFlags < 0 || tables.larTag.empty()) {
        throw std::runtime_error("LAr tables: " + path + " is incomplete");
    }
    std::vector<HECLongBlock> hecBlocks;
    hecBlocks.reserve(blocks.size());
    for (std::size_t b = 0; b < blocks.size(); ++b) {
        hecBlocks.emplace_back(blocks[b], std::move(segments[b]));
    }
    tables.hecManager = std::make_unique<HECDetectorManager>(std::move(hecBlocks));
    tables.fcalMap = buildFcalMap(fcalFlags, tubes);
}

Identifier find(const std::unordered_map<std::uint64_t, Identifier::value_type> &table,
                std::optional<std::uint64_t> key, const char *helper) {
    if (key) {
        const auto found = table.find(*key);
        if (found != table.end()) {
            return Identifier(found->second);
        }
    }
    ++misses();
    throw LArID_Exception(std::string(helper) + ": no cell with these fields in the table", 0);
}

} // namespace

void loadLArTables(const std::string &cellsPath, const std::string &geometryPath) {
    auto tables = std::make_unique<Tables>();
    readCells(cellsPath, *tables);
    readGeometry(geometryPath, *tables);
    declareService<HECDetectorManager>("", tables->hecManager.get());
    declareService<FCAL_ChannelMap>("", tables->fcalMap.get());
    declareService<CaloCell_ID>("CaloCell_ID", &tables->caloCellId);
    tablesSlot() = std::move(tables);
}

std::uint64_t larIdentifierMisses() {
    return misses();
}

} // namespace lorentzet::athena

// The lorentzet replacements of the Athena services that the LAr calculators read.

Identifier LArEM_ID::channel_id(int barrel_ec, int sampling, int region, int eta, int phi) const {
    return lorentzet::athena::find(
        lorentzet::athena::loaded().em,
        lorentzet::athena::cellKey({barrel_ec, sampling, region, eta, phi}), "LArEM_ID");
}

Identifier LArHEC_ID::channel_id(int pos_neg, int sampling, int region, int eta, int phi) const {
    return lorentzet::athena::find(
        lorentzet::athena::loaded().hec,
        lorentzet::athena::cellKey({pos_neg, sampling, region, eta, phi}), "LArHEC_ID");
}

Identifier LArFCAL_ID::channel_id(int pos_neg, int module, int eta, int phi) const {
    return lorentzet::athena::find(lorentzet::athena::loaded().fcal,
                                   lorentzet::athena::cellKey({pos_neg, module, eta, phi}),
                                   "LArFCAL_ID");
}

IdentifierHash CaloCell_ID::calo_cell_hash(const Identifier cellId) const {
    const auto &hashes = lorentzet::athena::loaded().caloHashes;
    const auto found = hashes.find(cellId.get_compact());
    return found == hashes.end() ? IdentifierHash() : IdentifierHash(found->second);
}

Identifier CaloCell_ID::cell_id(const IdentifierHash caloHash) const {
    const auto &cells = lorentzet::athena::loaded().caloCells;
    const unsigned int hash = caloHash;
    return hash < cells.size() ? Identifier(cells[hash]) : Identifier();
}

const LArGeo::VDetectorParameters *LArGeo::VDetectorParameters::GetInstance() {
    static const VDetectorParameters parameters;
    lorentzet::athena::loaded();
    return &parameters;
}

double LArGeo::VDetectorParameters::GetValue(std::string_view name, int i0, int i1, int i2, int i3,
                                             int i4) const {
    const auto &parameters = lorentzet::athena::loaded().parameters;
    const auto found = parameters.find(std::make_pair(std::string(name), i0));
    if (found == parameters.end() || i1 != INT_MIN || i2 != INT_MIN || i3 != INT_MIN ||
        i4 != INT_MIN) {
        throw std::runtime_error("LAr detector parameter " + std::string(name) +
                                 " was not exported");
    }
    return found->second;
}

IRDBRecordset_ptr IRDBAccessSvc::getRecordsetPtr(const std::string &table,
                                                 const std::string & /*tag*/,
                                                 const std::string & /*node*/) const {
    std::vector<IRDBRecord> rows;
    const auto &records = lorentzet::athena::loaded().records;
    const auto found = records.find(table);
    if (found == records.end()) {
        // DetDescrDBEnvelopeSvc asks for the envelopes, which the geometry database of the
        // reference does not have, and then takes those of inputs/envelopes.txt.
        if (table.ends_with("Envelope")) {
            return nullptr;
        }
        throw std::runtime_error("LAr record table " + table + " was not exported");
    }
    for (const auto &columns : found->second) {
        rows.emplace_back(columns);
    }
    return std::make_shared<const IRDBRecordset>(std::move(rows));
}

DecodeVersionKey::DecodeVersionKey(const IGeoModelSvc * /*geoModel*/, const std::string &node) {
    if (node != "LAr") {
        throw std::runtime_error("DecodeVersionKey: only the LAr key was exported");
    }
    m_tag = lorentzet::athena::loaded().larTag;
    m_node = lorentzet::athena::loaded().larNode;
}

const std::string &IGeoModelSvc::atlasVersion() const {
    // The LAr key of the reference is the geometry tag itself, under the node ATLAS.
    const auto &tables = lorentzet::athena::loaded();
    if (tables.larNode != "ATLAS") {
        throw std::runtime_error("IGeoModelSvc: the LAr key is not the geometry tag");
    }
    return tables.larTag;
}
