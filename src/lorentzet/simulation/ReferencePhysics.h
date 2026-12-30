// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The physics of the reference simulation: the physics list FTFP_BERT_ATL with the physics options,
// the electromagnetic Geant4 commands, the default production cut, the neutron time cut and the
// stacking action of the job of tag s4676.
#ifndef LORENTZET_SIMULATION_REFERENCEPHYSICS_H
#define LORENTZET_SIMULATION_REFERENCEPHYSICS_H

#include <memory>
#include <string>

class G4UserStackingAction;
class G4VModularPhysicsList;

namespace lorentzet::simulation {

// Makes the physics list with the physics options of the reference; the inputs directory holds
// extra_particles.txt (scripts/export_simulation_input.sh). The run manager takes ownership of it.
G4VModularPhysicsList *makeReferencePhysicsList(const std::string &inputs);

// Sends the electromagnetic commands, before the run manager is initialised.
void sendElectromagneticCommands();

// Sets the default production cut and the neutron time cut, once the physics is built.
void applyReferenceCuts(G4VModularPhysicsList &physics);

// Makes the stacking action of the reference.
std::unique_ptr<G4UserStackingAction> makeReferenceStackingAction();

} // namespace lorentzet::simulation

#endif
