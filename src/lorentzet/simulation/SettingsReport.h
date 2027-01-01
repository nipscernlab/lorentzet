// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The settings that Geant4 holds once the simulation is initialised, read back from Geant4 itself.
#ifndef LORENTZET_SIMULATION_SETTINGSREPORT_H
#define LORENTZET_SIMULATION_SETTINGSREPORT_H

#include <iosfwd>
#include <vector>

class G4UserSteppingAction;

namespace lorentzet::simulation {

// Writes one line per setting, each starting with "setting ": the production cuts of each region,
// the electromagnetic options, the neutron time limit, the stacking action, the stepping actions
// `steps` that follow those of the truth, the magnetic field at a few points and the parameters of
// each field manager with the volumes it serves. Call it after G4RunManager::Initialize() and
// applyReferenceCuts(). It draws no random number.
void reportSettings(std::ostream &out, const std::vector<G4UserSteppingAction *> &steps);

} // namespace lorentzet::simulation

#endif
