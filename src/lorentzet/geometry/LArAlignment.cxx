// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/geometry/LArAlignment.h"

#include <array>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <stdexcept>

#include "GeoModelKernel/GeoAlignableTransform.h"
#include "GeoModelKernel/GeoIdentifierTag.h"
#include "GeoModelKernel/GeoLogVol.h"
#include "GeoModelKernel/GeoTransform.h"

namespace lorentzet::geometry {
namespace {

// The volumes that contain LAr alignable transforms, as LArGeoAlgsNV, LArGeoBarrel, LArGeoEndcap,
// LArGeoHec and LArGeoFcal of Athena 25.0.62 build them. The walk descends only into these.
const std::set<std::string> &containers() {
    static const std::set<std::string> names{
        "LAr::Barrel::Cryostat::MotherVolume",
        "LAr::Barrel::Cryostat::TotalLAr",
        "LAr::Endcap::Cryostat::MotherVolume",
        "LAr::Endcap::Cryostat::EmecHecLAr",
        "LAr::FCAL::LiquidArgonC",
    };
    return names;
}

std::string side(double z) {
    return z > 0 ? "_POS" : "_NEG";
}

// The key under which Athena records the alignable transform that places the volume `name`
// (StoredAlignX in the detector store), or nothing for a volume Athena does not align.
std::optional<std::string> keyFor(const std::string &name, double z, int identifier) {
    if (name == "LAr::Barrel::Cryostat::MotherVolume") {
        return "LARCRYO_B";
    }
    if (name == "LAr::Endcap::Cryostat::MotherVolume") {
        return "LARCRYO_EC" + side(z);
    }
    if (name == "LAr::Barrel::Cryostat::HalfLAr::Pos") {
        return "EMB_POS";
    }
    if (name == "LAr::Barrel::Cryostat::HalfLAr::Neg") {
        return "EMB_NEG";
    }
    // BarrelCryostatConstruction places the solenoid cylinders with the SOLENOID transform.
    if (name.starts_with("LAr::Barrel::Cryostat::Cylinder::")) {
        return "SOLENOID";
    }
    if (name == "LAr::EMEC::Mother") {
        return "EMEC" + side(z);
    }
    // EndcapCryostatConstruction tags the front HEC wheel 0 and the rear one 1.
    if (name == "LAr::HEC::LiquidArgon" && (identifier == 0 || identifier == 1)) {
        return "HEC" + std::to_string(identifier + 1) + side(z);
    }
    if (name == "LAr::FCAL::LiquidArgonC") {
        return "FCAL" + side(z);
    }
    for (const char module : {'1', '2', '3'}) {
        if (name == std::string("LAr::FCAL::Module") + module + "::Absorber") {
            return std::string("FCAL") + module + side(z);
        }
    }
    return std::nullopt;
}

struct Walk {
    const AlignmentTable &table;
    std::map<const GeoAlignableTransform *, std::string> assigned;
    std::map<std::string, AlignedKey> keys;

    void assign(const GeoAlignableTransform *transform, const std::string &key) {
        const auto [it, inserted] = assigned.emplace(transform, key);
        if (!inserted) {
            if (it->second != key) {
                throw std::runtime_error("LAr alignment: one transform has keys " + it->second +
                                         " and " + key);
            }
            return;
        }
        AlignedKey &aligned = keys[key];
        ++aligned.transforms;
        // GeoModel keeps the delta in the node; the tree is ours, so the const of the read
        // interface is cast away here, as Athena changes the same nodes through StoredAlignX.
        auto *node = const_cast<GeoAlignableTransform *>(transform);
        const auto delta = table.find(key);
        if (delta != table.end()) {
            node->setDelta(delta->second);
            aligned.inTable = true;
            // GeoModel gives the delta only as part of the transform.
            aligned.translation =
                (node->getDefTransform().inverse() * node->getTransform()).translation();
        } else {
            node->clearDelta();
        }
    }

    // GeoModel places each child volume with the product of the transforms that precede it since
    // the previous volume, and an identifier tag applies to the next volume only.
    void descend(const GeoVPhysVol &parent, const GeoTrf::Transform3D &absolute) {
        GeoTrf::Transform3D local = GeoTrf::Transform3D::Identity();
        const GeoAlignableTransform *alignable = nullptr;
        int identifier = -1;
        for (unsigned int i = 0; i < parent.getNChildNodes(); ++i) {
            const GeoGraphNode *node = *parent.getChildNode(i);
            if (const auto *align = dynamic_cast<const GeoAlignableTransform *>(node)) {
                local = local * align->getDefTransform();
                alignable = align;
            } else if (const auto *transform = dynamic_cast<const GeoTransform *>(node)) {
                local = local * transform->getDefTransform();
            } else if (const auto *tag = dynamic_cast<const GeoIdentifierTag *>(node)) {
                identifier = tag->getIdentifier();
            } else if (const auto *volume = dynamic_cast<const GeoVPhysVol *>(node)) {
                const GeoTrf::Transform3D placed = absolute * local;
                const std::string &name = volume->getLogVol()->getName();
                if (alignable != nullptr) {
                    const auto key = keyFor(name, placed.translation().z(), identifier);
                    if (key) {
                        assign(alignable, *key);
                    } else if (name.starts_with("LAr::")) {
                        throw std::runtime_error("LAr alignment: no key for the alignable "
                                                 "transform of " +
                                                 name);
                    }
                }
                if (containers().contains(name)) {
                    descend(*volume, placed);
                }
                local = GeoTrf::Transform3D::Identity();
                alignable = nullptr;
                identifier = -1;
            }
        }
    }
};

} // namespace

AlignmentTable readLArAlignment(const std::string &path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("LAr alignment: cannot open " + path +
                                 " (run scripts/export_lar_alignment.sh)");
    }
    AlignmentTable table;
    std::string line;
    std::size_t number = 0;
    while (std::getline(input, line)) {
        ++number;
        if (line.empty() || line.front() == '#') {
            continue;
        }
        std::istringstream fields(line);
        std::string key;
        std::array<double, 12> m{};
        fields >> key;
        for (double &value : m) {
            fields >> value;
        }
        if (!fields) {
            throw std::runtime_error("LAr alignment: malformed line " + std::to_string(number) +
                                     " of " + path);
        }
        GeoTrf::Transform3D delta = GeoTrf::Transform3D::Identity();
        // The table gives the 3x4 matrix row by row.
        for (std::size_t k = 0; k < m.size(); ++k) {
            delta(static_cast<Eigen::Index>(k / 4), static_cast<Eigen::Index>(k % 4)) = m[k];
        }
        if (!table.emplace(key, delta).second) {
            throw std::runtime_error("LAr alignment: repeated key at line " +
                                     std::to_string(number) + " of " + path);
        }
    }
    return table;
}

std::map<std::string, AlignedKey> applyLArAlignment(const PVConstLink &world,
                                                    const AlignmentTable &table) {
    Walk walk{table, {}, {}};
    walk.descend(*world, GeoTrf::Transform3D::Identity());
    for (const auto &[key, delta] : table) {
        if (!walk.keys.contains(key)) {
            throw std::runtime_error("LAr alignment: no transform for the key " + key);
        }
    }
    return walk.keys;
}

} // namespace lorentzet::geometry
