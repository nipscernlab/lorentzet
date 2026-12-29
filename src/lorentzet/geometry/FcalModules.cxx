// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/geometry/FcalModules.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>

#include "G4LogicalVolume.hh"
#include "G4Tubs.hh"
#include "G4VPhysicalVolume.hh"

namespace lorentzet::geometry {

namespace {

// The logical volumes of the absorbers of the three modules, which FCALModule::getMaterialGeom
// returns in Athena (LArGeoFcal, FCALConstruction).
constexpr std::array<const char *, 3> absorbers = {"LArMgr::LAr::FCAL::Module1::Absorber",
                                                   "LArMgr::LAr::FCAL::Module2::Absorber",
                                                   "LArMgr::LAr::FCAL::Module3::Absorber"};

void search(const G4VPhysicalVolume &volume, const HepGeom::Transform3D &mother,
            std::vector<FcalModule> &modules) {
    const HepGeom::Transform3D global =
        mother *
        HepGeom::Transform3D(volume.GetObjectRotationValue(), volume.GetObjectTranslation());
    const G4LogicalVolume &logical = *volume.GetLogicalVolume();
    for (std::size_t i = 0; i < absorbers.size(); ++i) {
        if (static_cast<const std::string &>(logical.GetName()) == absorbers.at(i)) {
            const auto *tube = dynamic_cast<const G4Tubs *>(logical.GetSolid());
            if (tube == nullptr) {
                throw std::runtime_error(std::string(absorbers.at(i)) + " is not a tube");
            }
            modules.push_back({.module = static_cast<int>(i) + 1,
                               .endcap = global.getTranslation().z() > 0 ? 1 : 0,
                               .transform = global,
                               .rMin = tube->GetInnerRadius(),
                               .rMax = tube->GetOuterRadius(),
                               .zHalfLength = tube->GetZHalfLength()});
            return;
        }
    }
    // The FCAL modules are plain placements; replicated and parameterised volumes hold none.
    if (volume.IsReplicated() || volume.IsParameterised()) {
        return;
    }
    // Geant4 counts daughters in std::size_t and indexes them with G4int.
    for (std::size_t i = 0; i < logical.GetNoDaughters(); ++i) {
        search(*logical.GetDaughter(static_cast<G4int>(i)), global, modules);
    }
}

} // namespace

std::vector<FcalModule> findFcalModules(const G4VPhysicalVolume &world) {
    std::vector<FcalModule> modules;
    search(world, HepGeom::Transform3D(), modules);
    std::ranges::sort(modules, [](const FcalModule &a, const FcalModule &b) {
        return a.endcap != b.endcap ? a.endcap < b.endcap : a.module < b.module;
    });
    if (modules.size() != 6) {
        throw std::runtime_error("FCAL modules: " + std::to_string(modules.size()) +
                                 " found instead of 6");
    }
    for (std::size_t i = 0; i < modules.size(); ++i) {
        if (modules.at(i).endcap != static_cast<int>(i / 3) ||
            modules.at(i).module != static_cast<int>(i % 3) + 1) {
            throw std::runtime_error("FCAL modules: each module must be placed once on each side");
        }
    }
    return modules;
}

} // namespace lorentzet::geometry
