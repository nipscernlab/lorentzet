// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/athena/TileLookupLoader.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <fstream>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "CaloIdentifier/TileID.h"
#include "GeoModelInterfaces/IGeoModelSvc.h"
#include "TileDetDescr/TileDddbManager.h"
#include "TileGeoG4SD/TileGeoG4Lookup.hh"
#include "TileGeoG4SD/TileGeoG4LookupBuilder.hh"
#include "TileGeoModel/TileDetectorTool.h"

namespace lorentzet::athena {
namespace {

std::atomic<std::uint64_t> &cellMisses() {
    static std::atomic<std::uint64_t> count{0};
    return count;
}

struct CellRow {
    int detector = 0;
    int cellNum = 0;
    int tower = 0;
    int sample = 0;
    double sinTh = 0;
    double r = 0;
    int firstRow = 0;
    int lastRow = 0;
    int nrOfPMT = 0;
    double zMin = 0;
    double zMax = 0;
    double zMin2 = 0;
    double zMax2 = 0;
    std::vector<int> tilesInRow;
    std::vector<int> holes;
};

struct SampleRow {
    int firstRow = 0;
    int lastRow = 0;
    std::vector<CellRow> cells;
};

struct SectionRow {
    int modules = 0;
    int periods = 0;
    int scintillators = 0;
    int physical = 0;
    int physicalNegative = 0;
    std::vector<SampleRow> samples;
    // The sample and cell of each scintillator, (-1, -1) for none.
    std::vector<std::pair<int, int>> scintillatorCells;
};

using PmtKey = std::tuple<int, int, int, int, int, int>;

struct TileLookupTable {
    std::map<int, SectionRow> sections;
    std::map<std::string, std::array<std::array<int, 64>, 2>> pmtCounts;
    std::map<PmtKey, Identifier::value_type> pmts;
    int uShape = 0;
};

std::optional<TileLookupTable> &table() {
    static std::optional<TileLookupTable> loaded;
    return loaded;
}

const TileLookupTable &loadedTable() {
    const std::optional<TileLookupTable> &loaded = table();
    if (!loaded.has_value()) {
        throw std::runtime_error("Tile lookup requested before loadTileLookup()");
    }
    return loaded.value();
}

std::runtime_error malformed(const std::string &path, std::size_t line) {
    return std::runtime_error("Tile lookup: malformed line " + std::to_string(line) + " of " +
                              path);
}

// The fixed fields, then the tiles in each row up to ";", then the holes up to the end of the line.
// Returns nothing if a fixed field is missing.
std::optional<CellRow> readCell(std::istringstream &fields) {
    CellRow cell;
    fields >> cell.detector >> cell.cellNum >> cell.tower >> cell.sample >> cell.sinTh >> cell.r >>
        cell.firstRow >> cell.lastRow >> cell.nrOfPMT >> cell.zMin >> cell.zMax >> cell.zMin2 >>
        cell.zMax2;
    if (fields.fail()) {
        return std::nullopt;
    }
    std::string token;
    std::vector<int> *target = &cell.tilesInRow;
    while (fields >> token) {
        if (token == ";") {
            target = &cell.holes;
        } else {
            target->push_back(std::stoi(token));
        }
    }
    return cell;
}

// The cells of the lookup outlive every event: TileGeoG4Section does not own them, and Athena
// builds a new lookup for each event and never frees the old one. lorentzet builds the lookup once;
// TileGeoG4LookupBuilder::ResetCells returns it to its initial state at the end of every event, so
// the next event sees the same lookup as with a new build.
std::vector<std::unique_ptr<TileGeoG4Cell>> &ownedCells() {
    static std::vector<std::unique_ptr<TileGeoG4Cell>> cells;
    return cells;
}

std::vector<std::unique_ptr<TileGeoG4Sample>> &ownedSamples() {
    static std::vector<std::unique_ptr<TileGeoG4Sample>> samples;
    return samples;
}

} // namespace

void loadTileLookup(const std::string &path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Tile lookup: cannot open " + path +
                                 " (run scripts/export_tile_lookup.sh)");
    }
    TileLookupTable loaded;
    std::string line;
    std::size_t number = 0;
    while (std::getline(input, line)) {
        ++number;
        if (line.empty() || line.front() == '#') {
            continue;
        }
        std::istringstream fields(line);
        std::string kind;
        fields >> kind;
        if (kind == "section") {
            int key = 0;
            std::string name;
            SectionRow section;
            fields >> key >> name >> section.modules >> section.periods >> section.scintillators >>
                section.physical >> section.physicalNegative;
            loaded.sections[key] = section;
        } else if (kind == "sample") {
            int key = 0;
            std::size_t index = 0;
            SampleRow sample;
            fields >> key >> index >> sample.firstRow >> sample.lastRow;
            auto &samples = loaded.sections.at(key).samples;
            if (index != samples.size()) {
                throw malformed(path, number);
            }
            samples.push_back(sample);
        } else if (kind == "cell") {
            int key = 0;
            std::size_t sampleIndex = 0;
            std::size_t cellIndex = 0;
            fields >> key >> sampleIndex >> cellIndex;
            auto &cells = loaded.sections.at(key).samples.at(sampleIndex).cells;
            if (cellIndex != cells.size()) {
                throw malformed(path, number);
            }
            const auto cell = readCell(fields);
            if (!cell) {
                throw malformed(path, number);
            }
            cells.push_back(*cell);
            continue;
        } else if (kind == "scin") {
            int key = 0;
            std::size_t index = 0;
            int sample = 0;
            int cell = 0;
            fields >> key >> index >> sample >> cell;
            auto &map = loaded.sections.at(key).scintillatorCells;
            if (index != map.size()) {
                throw malformed(path, number);
            }
            map.emplace_back(sample, cell);
        } else if (kind == "npmt") {
            std::string name;
            std::size_t side = 0;
            fields >> name >> side;
            auto &counts = loaded.pmtCounts[name].at(side);
            for (int &count : counts) {
                fields >> count;
            }
        } else if (kind == "pmt") {
            int section = 0;
            int side = 0;
            int module = 0;
            int tower = 0;
            int sample = 0;
            int pmt = 0;
            Identifier::value_type compact = 0;
            fields >> section >> side >> module >> tower >> sample >> pmt >> compact;
            loaded.pmts[{section, side, module, tower, sample, pmt}] = compact;
        } else if (kind == "ushape") {
            fields >> loaded.uShape;
        } else {
            throw malformed(path, number);
        }
        if (fields.fail()) {
            throw malformed(path, number);
        }
    }
    table() = std::move(loaded);
}

void TileLookupLoader::build(TileGeoG4LookupBuilder &builder, bool testBeam) {
    if (testBeam) {
        throw std::runtime_error("Tile lookup: the test beam layout is not supported");
    }
    const TileLookupTable &lookup = loadedTable();
    builder.m_cellMap = std::make_unique<TileGeoG4LookupBuilder::TileGeoG4CellMap>();
    builder.m_sectionMap = std::make_unique<TileGeoG4LookupBuilder::TileGeoG4SectionMap>();
    for (const auto &[key, row] : lookup.sections) {
        auto section = std::make_unique<TileGeoG4Section>(builder.m_verboseLevel);
        section->nrOfModules = row.modules;
        section->nrOfPeriods = row.periods;
        section->nrOfScintillators = row.scintillators;
        std::vector<std::vector<TileGeoG4Cell *>> cells;
        for (const SampleRow &sampleRow : row.samples) {
            auto &sample = ownedSamples().emplace_back(std::make_unique<TileGeoG4Sample>());
            sample->firstRow = sampleRow.firstRow;
            sample->lastRow = sampleRow.lastRow;
            cells.emplace_back();
            for (const CellRow &cellRow : sampleRow.cells) {
                auto &cell = ownedCells().emplace_back(std::make_unique<TileGeoG4Cell>());
                cell->detector = cellRow.detector;
                cell->cellNum = cellRow.cellNum;
                cell->tower = cellRow.tower;
                cell->sample = cellRow.sample;
                cell->sinTh = cellRow.sinTh;
                cell->r = cellRow.r;
                cell->firstRow = cellRow.firstRow;
                cell->lastRow = cellRow.lastRow;
                cell->nrOfTilesInRow = cellRow.tilesInRow;
                cell->nrOfPMT = cellRow.nrOfPMT;
                cell->holes = cellRow.holes;
                cell->zMin = cellRow.zMin;
                cell->zMax = cellRow.zMax;
                cell->zMin2 = cellRow.zMin2;
                cell->zMax2 = cellRow.zMax2;
                sample->cells.push_back(cell.get());
                cells.back().push_back(cell.get());
            }
            section->samples.push_back(sample.get());
        }

        // The end of TileGeoG4LookupBuilder::CreateGeoG4Sections: the row shift is that of the
        // first cell of the section, and the gap and crack scintillators map one to one.
        const int rowShift = row.samples.front().cells.front().firstRow - 1;
        const bool gapCrack =
            key == TileDddbManager::TILE_PLUG3 || key == TileDddbManager::TILE_PLUG4;
        section->ScinToCell(gapCrack, rowShift);
        for (int module = 0; module < section->nrOfModules; ++module) {
            section->AddModuleToCell(false);
            if (key != TileDddbManager::TILE_BARREL) {
                section->AddModuleToCell(true);
            }
        }

        const std::string where = "Tile lookup, section " + std::to_string(key);
        if (section->nrOfPhysicalSections != row.physical ||
            section->nrOfPhysicalSections_negative != row.physicalNegative) {
            throw std::runtime_error(where + ": physical sections differ from the table");
        }
        for (std::size_t n = 0; n < row.scintillatorCells.size(); ++n) {
            const auto [sample, cell] = row.scintillatorCells[n];
            const TileGeoG4Cell *expected =
                sample < 0
                    ? nullptr
                    : cells.at(static_cast<std::size_t>(sample)).at(static_cast<std::size_t>(cell));
            if (section->ScinToCell(static_cast<int>(n)) != expected) {
                throw std::runtime_error(where + ": scintillator " + std::to_string(n) +
                                         " maps to another cell than in the table");
            }
        }
        builder.m_sectionMap->emplace(static_cast<TileDddbManager::TileSections>(key),
                                      std::move(section));
    }
    for (std::size_t side = 0; side < 2; ++side) {
        for (std::size_t module = 0; module < 64; ++module) {
            builder.m_npmtC10[side][module] = lookup.pmtCounts.at("C10").at(side).at(module);
            builder.m_npmtD4[side][module] = lookup.pmtCounts.at("D4").at(side).at(module);
            builder.m_npmtE5[side][module] = lookup.pmtCounts.at("E5").at(side).at(module);
        }
    }
}

std::uint64_t tileIdentifierMisses() {
    return cellMisses();
}

} // namespace lorentzet::athena

// The lorentzet replacements of the Athena services that the Tile calculator reads.

const TileID *TileID::instance() {
    static const TileID helper;
    lorentzet::athena::loadedTable();
    return &helper;
}

Identifier TileID::pmt_id(int section, int side, int module, int tower, int sample, int pmt) const {
    const auto &pmts = lorentzet::athena::loadedTable().pmts;
    const auto found = pmts.find({section, side, module, tower, sample, pmt});
    if (found == pmts.end()) {
        // The calculator asks for both PMTs of every cell and leaves out the second of a cell that
        // has one, so only a cell without its first PMT is missing.
        if (!pmts.contains({section, side, module, tower, sample, 0})) {
            ++lorentzet::athena::cellMisses();
        }
        return {};
    }
    return Identifier(found->second);
}

std::string TileID::to_string(const Identifier &id, int /*level*/) const {
    return id.getString();
}

IGeoModelSvc *IGeoModelSvc::instance() {
    static IGeoModelSvc service;
    return &service;
}

const IGeoModelTool *IGeoModelSvc::getTool(const std::string &name) const {
    if (name != "TileDetectorTool") {
        return nullptr;
    }
    static const TileDetectorTool tool(lorentzet::athena::loadedTable().uShape);
    return &tool;
}
