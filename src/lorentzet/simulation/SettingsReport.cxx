// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/SettingsReport.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <iomanip>
#include <map>
#include <ostream>
#include <stdexcept>
#include <string>
#include <tuple>
#include <typeinfo>
#include <vector>

#include <boost/core/demangle.hpp>

#include "AthenaBaseComps/AthService.h"
#include "AthenaStackingAction.h"
#include "CLHEP/Units/SystemOfUnits.h"
#include "G4ChordFinder.hh"
#include "G4DynamicParticle.hh"
#include "G4EmParameters.hh"
#include "G4Field.hh"
#include "G4FieldManager.hh"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4MagIntegratorStepper.hh"
#include "G4Neutron.hh"
#include "G4ProcessManager.hh"
#include "G4ProductionCuts.hh"
#include "G4Region.hh"
#include "G4RegionStore.hh"
#include "G4RunManager.hh"
#include "G4Track.hh"
#include "G4TransportationManager.hh"
#include "G4UserSteppingAction.hh"
#include "G4VProcess.hh"
#include "G4VSensitiveDetector.hh"

namespace lorentzet::simulation {
namespace {

void reportCuts(std::ostream &out) {
    // Sorted by name: the order of the store is that of creation.
    std::map<std::string, const G4Region *> regions;
    for (const G4Region *region : *G4RegionStore::GetInstance()) {
        regions.emplace(region->GetName(), region);
    }
    for (const auto &[name, region] : regions) {
        const G4ProductionCuts *cuts = region->GetProductionCuts();
        out << "setting cuts " << name;
        if (cuts == nullptr) {
            out << " none\n";
            continue;
        }
        for (const char *particle : {"gamma", "e-", "e+", "proton"}) {
            out << ' ' << particle << ' ' << cuts->GetProductionCut(particle) / CLHEP::mm << " mm";
        }
        out << '\n';
    }
}

void reportElectromagnetic(std::ostream &out) {
    const G4EmParameters &parameters = *G4EmParameters::Instance();
    out << "setting em applyCuts " << parameters.ApplyCuts() << '\n'
        << "setting em generalProcess " << parameters.GeneralProcessActive() << '\n'
        << "setting em woodcock " << parameters.GetWoodcockTrackingRegionName() << '\n';
}

// G4NeutronKiller does not give its limit back, so the process is asked about a neutron just before
// and just after the limit of the reference: a step of zero length is one that it kills.
void reportNeutronLimit(std::ostream &out) {
    G4Neutron *neutron = G4Neutron::Definition();
    const G4ProcessVector &processes = *neutron->GetProcessManager()->GetProcessList();
    G4VProcess *killer = nullptr;
    for (std::size_t i = 0; i < processes.size(); ++i) {
        G4VProcess *process = processes[static_cast<G4int>(i)];
        if (process->GetProcessName() == "nKiller") {
            killer = process;
        }
    }
    if (killer == nullptr) {
        out << "setting neutron nKiller absent\n";
        return;
    }
    for (const double time : {149.9 * CLHEP::ns, 150.1 * CLHEP::ns}) {
        const G4Track track(new G4DynamicParticle(neutron, G4ThreeVector(0, 0, 1), 1. * CLHEP::MeV),
                            time, {});
        G4ForceCondition condition = NotForced;
        const double length = killer->PostStepGetPhysicalInteractionLength(track, 0., &condition);
        out << "setting neutron 1 MeV at " << time / CLHEP::ns << " ns "
            << (length > 0 ? "lives" : "killed") << '\n';
    }
}

void reportStackingAction(std::ostream &out) {
    const auto *action = dynamic_cast<const G4UA::AthenaStackingAction *>(
        G4RunManager::GetRunManager()->GetUserStackingAction());
    out << "setting stacking AthenaStackingAction " << (action != nullptr ? "set" : "absent")
        << '\n';
}

// The stepping actions that follow those of the truth, in their order.
void reportSteppingActions(std::ostream &out, const std::vector<G4UserSteppingAction *> &steps) {
    out << "setting stepping actions";
    for (const G4UserSteppingAction *step : steps) {
        out << ' ' << boost::core::demangle(typeid(*step).name());
    }
    out << '\n';
}

// The field at the centre of the ITk, off its axis, in the EM barrel and in the barrel toroid.
void reportField(std::ostream &out) {
    const G4Field *field =
        G4TransportationManager::GetTransportationManager()->GetFieldManager()->GetDetectorField();
    if (field == nullptr) {
        throw std::runtime_error("settings: the world has no magnetic field");
    }
    constexpr std::array<std::array<double, 3>, 4> points = {
        {{0, 0, 0}, {800, 300, 2000}, {1600, 0, 500}, {6000, 3000, 1000}}};
    for (const auto &point : points) {
        const std::array<double, 4> position = {point[0] * CLHEP::mm, point[1] * CLHEP::mm,
                                                point[2] * CLHEP::mm, 0};
        std::array<double, 6> value{};
        field->GetFieldValue(position.data(), value.data());
        out << "setting field at " << point[0] << ' ' << point[1] << ' ' << point[2] << " mm:";
        for (std::size_t i = 0; i < 3; ++i) {
            out << ' ' << std::fixed << std::setprecision(5) << value.at(i) / CLHEP::tesla
                << std::defaultfloat << std::setprecision(6);
        }
        out << " T\n";
    }
}

void reportFieldManager(std::ostream &out, G4FieldManager &manager) {
    out << "delta intersection " << manager.GetDeltaIntersection() / CLHEP::mm << " mm, one step "
        << manager.GetDeltaOneStep() / CLHEP::mm << " mm, epsilon "
        << manager.GetMinimumEpsilonStep() << " to " << manager.GetMaximumEpsilonStep();
    if (manager.GetChordFinder() != nullptr) {
        out << ", stepper of order "
            << manager.GetChordFinder()->GetIntegrationDriver()->GetStepper()->IntegratorOrder();
    }
    out << '\n';
}

// The managers that serve the volumes, each with the number of logical volumes it was given to and
// the first of them by name.
void reportFieldManagers(std::ostream &out) {
    out << "setting field manager of the world: ";
    reportFieldManager(out,
                       *G4TransportationManager::GetTransportationManager()->GetFieldManager());
    std::map<G4FieldManager *, std::tuple<std::string, int>> managers;
    for (const G4LogicalVolume *volume : *G4LogicalVolumeStore::GetInstance()) {
        G4FieldManager *manager = volume->GetFieldManager();
        if (manager == nullptr) {
            continue;
        }
        auto [it, inserted] = managers.try_emplace(manager, volume->GetName(), 0);
        auto &[first, count] = it->second;
        first = std::min(first, std::string(volume->GetName()));
        ++count;
    }
    // Sorted by the volume: the addresses differ from run to run.
    std::multimap<std::string, std::tuple<int, G4FieldManager *>> sorted;
    for (const auto &[manager, volumes] : managers) {
        sorted.emplace(std::get<0>(volumes), std::tuple(std::get<1>(volumes), manager));
    }
    for (const auto &[name, entry] : sorted) {
        out << "setting field manager of " << std::get<0>(entry) << " volumes from " << name
            << ": ";
        reportFieldManager(out, *std::get<1>(entry));
    }
}

// The logical volumes that each sensitive detector was given to.
void reportSensitiveDetectors(std::ostream &out) {
    std::map<std::string, int> volumes;
    for (const G4LogicalVolume *volume : *G4LogicalVolumeStore::GetInstance()) {
        if (const G4VSensitiveDetector *detector = volume->GetSensitiveDetector()) {
            ++volumes[detector->GetName()];
        }
    }
    for (const auto &[name, count] : volumes) {
        out << "setting sensitive detector " << name << ": " << count << " volumes\n";
    }
}

// What the Athena components hold in their properties, named as in the Athena configuration.
void reportProperties(std::ostream &out) {
    for (const auto &[property, value] : athena::propertyValues()) {
        out << "property " << property << ' ' << value << '\n';
    }
}

} // namespace

void reportSettings(std::ostream &out, const std::vector<G4UserSteppingAction *> &steps) {
    reportCuts(out);
    reportElectromagnetic(out);
    reportNeutronLimit(out);
    reportStackingAction(out);
    reportSteppingActions(out, steps);
    reportField(out);
    reportFieldManagers(out);
    reportSensitiveDetectors(out);
    reportProperties(out);
}

} // namespace lorentzet::simulation
