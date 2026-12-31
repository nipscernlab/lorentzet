// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/athena/EmecDataStore.h"

#include <cstddef>
#include <fstream>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace lorentzet::athena {
namespace {

template <typename Row> using Member = std::variant<double Row::*, int Row::*, std::string Row::*>;

template <typename Row> using FieldMap = std::map<std::string, Member<Row>>;

// The members of each struct of GeoSpecialShapes/EMECData.h, by the field name that
// toEMECData() reads from the geometry database.
const FieldMap<EMECGEOMETRY> &geometryFields() {
    static const FieldMap<EMECGEOMETRY> fields{
        {"EFIELD", &EMECGEOMETRY::EFIELD},
        {"MLGAP", &EMECGEOMETRY::MLGAP},
        {"SABL", &EMECGEOMETRY::SABL},
        {"SBAR", &EMECGEOMETRY::SBAR},
        {"SBRN", &EMECGEOMETRY::SBRN},
        {"SCRB", &EMECGEOMETRY::SCRB},
        {"Z1", &EMECGEOMETRY::Z1},
        {"Z0", &EMECGEOMETRY::Z0},
        {"DCF", &EMECGEOMETRY::DCF},
        {"RLIMIT", &EMECGEOMETRY::RLIMIT},
        {"EPS", &EMECGEOMETRY::EPS},
        {"RHOIN", &EMECGEOMETRY::RHOIN},
        {"RCKP", &EMECGEOMETRY::RCKP},
        {"ETOT", &EMECGEOMETRY::ETOT},
        {"EKAP", &EMECGEOMETRY::EKAP},
        {"ECU", &EMECGEOMETRY::ECU},
        {"EPREP", &EMECGEOMETRY::EPREP},
        {"EINOX", &EMECGEOMETRY::EINOX},
        {"NLAYER", &EMECGEOMETRY::NLAYER},
        {"RMIN", &EMECGEOMETRY::RMIN},
        {"RMAX", &EMECGEOMETRY::RMAX},
        {"DZENDE", &EMECGEOMETRY::DZENDE},
        {"ZORIG", &EMECGEOMETRY::ZORIG},
        {"DCRACK", &EMECGEOMETRY::DCRACK},
        {"DZPLA", &EMECGEOMETRY::DZPLA},
        {"DZDSE", &EMECGEOMETRY::DZDSE},
        {"DZDSM", &EMECGEOMETRY::DZDSM},
        {"DZDSI", &EMECGEOMETRY::DZDSI},
        {"NUREG", &EMECGEOMETRY::NUREG},
        {"DETA_0", &EMECGEOMETRY::DETA_0},
        {"DETA_1", &EMECGEOMETRY::DETA_1},
        {"DETA_2", &EMECGEOMETRY::DETA_2},
        {"DETA_3", &EMECGEOMETRY::DETA_3},
        {"DETA_4", &EMECGEOMETRY::DETA_4},
        {"DETA_5", &EMECGEOMETRY::DETA_5},
        {"DETA_6", &EMECGEOMETRY::DETA_6},
        {"DETA_7", &EMECGEOMETRY::DETA_7},
        {"DETA_8", &EMECGEOMETRY::DETA_8},
        {"DETA_9", &EMECGEOMETRY::DETA_9},
        {"DETA_10", &EMECGEOMETRY::DETA_10},
        {"DPHI_0", &EMECGEOMETRY::DPHI_0},
        {"DPHI_1", &EMECGEOMETRY::DPHI_1},
        {"DPHI_2", &EMECGEOMETRY::DPHI_2},
        {"DPHI_3", &EMECGEOMETRY::DPHI_3},
        {"DPHI_4", &EMECGEOMETRY::DPHI_4},
        {"DPHI_5", &EMECGEOMETRY::DPHI_5},
        {"DPHI_6", &EMECGEOMETRY::DPHI_6},
        {"DPHI_7", &EMECGEOMETRY::DPHI_7},
        {"DPHI_8", &EMECGEOMETRY::DPHI_8},
        {"DPHI_9", &EMECGEOMETRY::DPHI_9},
        {"DPHI_10", &EMECGEOMETRY::DPHI_10},
        {"ETASTR_0", &EMECGEOMETRY::ETASTR_0},
        {"ETASTR_1", &EMECGEOMETRY::ETASTR_1},
        {"ETASTR_2", &EMECGEOMETRY::ETASTR_2},
        {"ETASTR_3", &EMECGEOMETRY::ETASTR_3},
        {"ETASTR_4", &EMECGEOMETRY::ETASTR_4},
        {"ETASTR_5", &EMECGEOMETRY::ETASTR_5},
        {"ETASTR_6", &EMECGEOMETRY::ETASTR_6},
        {"EMHIT", &EMECGEOMETRY::EMHIT},
        {"EMDIGI", &EMECGEOMETRY::EMDIGI},
        {"GAP0", &EMECGEOMETRY::GAP0},
        {"ZSHIFT", &EMECGEOMETRY::ZSHIFT},
    };
    return fields;
}

const FieldMap<EMECPARAMS> &paramsFields() {
    static const FieldMap<EMECPARAMS> fields{
        {"PHIROTATION", &EMECPARAMS::PHIROTATION},
        {"SAGGING", &EMECPARAMS::SAGGING},
        {"INNERSLANTPARAM", &EMECPARAMS::INNERSLANTPARAM},
        {"OUTERSLANTPARAM", &EMECPARAMS::OUTERSLANTPARAM},
    };
    return fields;
}

const FieldMap<EMECWHEELPARAMETERS> &wheelFields() {
    static const FieldMap<EMECWHEELPARAMETERS> fields{
        {"IWHEEL", &EMECWHEELPARAMETERS::IWHEEL}, {"NABS", &EMECWHEELPARAMETERS::NABS},
        {"NACC", &EMECWHEELPARAMETERS::NACC},     {"ETAINT", &EMECWHEELPARAMETERS::ETAINT},
        {"ETAEXT", &EMECWHEELPARAMETERS::ETAEXT}, {"NWSAMP", &EMECWHEELPARAMETERS::NWSAMP},
    };
    return fields;
}

const FieldMap<EMECMAGICNUMBERS> &magicFields() {
    static const FieldMap<EMECMAGICNUMBERS> fields{
        {"STRAIGHTSTARTSECTION", &EMECMAGICNUMBERS::STRAIGHTSTARTSECTION},
        {"FOCALTOREF", &EMECMAGICNUMBERS::FOCALTOREF},
        {"REFTOACTIVE", &EMECMAGICNUMBERS::REFTOACTIVE},
        {"ACTIVELENGTH", &EMECMAGICNUMBERS::ACTIVELENGTH},
        {"REFTOPRESAMPLER", &EMECMAGICNUMBERS::REFTOPRESAMPLER},
        {"PRESAMPLERLENGTH", &EMECMAGICNUMBERS::PRESAMPLERLENGTH},
    };
    return fields;
}

const FieldMap<COLDCONTRACTION> &contractionFields() {
    static const FieldMap<COLDCONTRACTION> fields{
        {"ABSORBERCONTRACTION", &COLDCONTRACTION::ABSORBERCONTRACTION},
        {"G10RINGCONTRACTION", &COLDCONTRACTION::G10RINGCONTRACTION},
        {"MOTHERBOARDCONTRACTION", &COLDCONTRACTION::MOTHERBOARDCONTRACTION},
        {"CABLECONTRACTION", &COLDCONTRACTION::CABLECONTRACTION},
        {"COLDWINDOWCONTRACTION", &COLDCONTRACTION::COLDWINDOWCONTRACTION},
        {"ELECTRODEINVCONTRACTION", &COLDCONTRACTION::ELECTRODEINVCONTRACTION},
    };
    return fields;
}

const FieldMap<EMECFAN> &fanFields() {
    static const FieldMap<EMECFAN> fields{
        {"LEADTHICKNESSINNER", &EMECFAN::LEADTHICKNESSINNER},
        {"LEADTHICKNESSOUTER", &EMECFAN::LEADTHICKNESSOUTER},
        {"STEELTHICKNESS", &EMECFAN::STEELTHICKNESS},
        {"GLUETHICKNESS", &EMECFAN::GLUETHICKNESS},
        {"ELECTRODETOTALTHICKNESS", &EMECFAN::ELECTRODETOTALTHICKNESS},
    };
    return fields;
}

struct Entry {
    std::size_t row;
    std::string field;
    std::string value;
};

template <typename Row>
void fill(std::vector<Row> &rows, const std::vector<Entry> &entries, const FieldMap<Row> &fields,
          const std::string &table) {
    for (const Entry &entry : entries) {
        const auto member = fields.find(entry.field);
        if (member == fields.end()) {
            throw std::runtime_error("EMEC data: unknown field " + entry.field + " in table " +
                                     table);
        }
        if (rows.size() <= entry.row) {
            // Value-initialised, so that a field the table does not give is zero, not garbage.
            rows.resize(entry.row + 1, Row{});
        }
        Row &row = rows[entry.row];
        std::visit(
            [&](auto pointer) {
                using Value = std::remove_reference_t<decltype(row.*pointer)>;
                if constexpr (std::is_same_v<Value, std::string>) {
                    row.*pointer = entry.value;
                } else if constexpr (std::is_same_v<Value, int>) {
                    row.*pointer = std::stoi(entry.value);
                } else {
                    row.*pointer = std::stod(entry.value);
                }
            },
            member->second);
    }
}

std::optional<EMECData> &store() {
    static std::optional<EMECData> data;
    return data;
}

} // namespace

void loadEmecData(const std::string &path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("EMEC data: cannot open " + path +
                                 " (run scripts/export_emec_data.sh)");
    }
    std::map<std::string, std::vector<Entry>> tables;
    std::string line;
    std::size_t number = 0;
    while (std::getline(input, line)) {
        ++number;
        if (line.empty() || line.front() == '#') {
            continue;
        }
        std::istringstream fields(line);
        std::string table;
        Entry entry;
        if (!(fields >> table >> entry.row >> entry.field >> entry.value)) {
            throw std::runtime_error("EMEC data: malformed line " + std::to_string(number) +
                                     " of " + path);
        }
        tables[table].push_back(entry);
    }

    const auto entries = [&](const char *table) -> const std::vector<Entry> & {
        const auto found = tables.find(table);
        if (found == tables.end()) {
            throw std::runtime_error("EMEC data: no table " + std::string(table) + " in " + path);
        }
        return found->second;
    };

    EMECData data;
    fill(data.emecgeometry, entries("emecgeometry"), geometryFields(), "emecgeometry");
    fill(data.emecparams, entries("emecparams"), paramsFields(), "emecparams");
    fill(data.emecwheelparameters, entries("emecwheelparameters"), wheelFields(),
         "emecwheelparameters");
    fill(data.emecmagicnumbers, entries("emecmagicnumbers"), magicFields(), "emecmagicnumbers");
    fill(data.coldcontraction, entries("coldcontraction"), contractionFields(), "coldcontraction");
    fill(data.emecfan, entries("emecfan"), fanFields(), "emecfan");
    store() = std::move(data);
}

const EMECData &emecData() {
    const std::optional<EMECData> &data = store();
    if (!data.has_value()) {
        throw std::runtime_error("EMEC data requested before loadEmecData()");
    }
    return data.value();
}

} // namespace lorentzet::athena
