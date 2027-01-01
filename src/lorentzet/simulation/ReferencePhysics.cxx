// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/ReferencePhysics.h"

#include <array>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

#include "AthenaBaseComps/AthService.h"
#include "AthenaStackingAction.h"
#include "CLHEP/Units/SystemOfUnits.h"
#include "ExtraParticlesPhysicsTool.h"
#include "G4EMProcessesPhysicsTool.h"
#include "G4PhysListFactory.hh"
#include "G4StepLimitationTool.h"
#include "G4UImanager.hh"
#include "G4VModularPhysicsList.hh"
#include "G4VPhysicsConstructor.hh"

#include "lorentzet/athena/InputTable.h"
#include "lorentzet/simulation/FastSimulation.h"

namespace lorentzet::simulation {
namespace {

// The electromagnetic Geant4 commands of the reference, which G4AtlasAlg sends before the run
// manager is initialised: Sim.G4Commands of SimConfigFlags.py with the additions of
// enableG4Optimizations (SimulationConfig/G4Optimizations.py), which Campaigns/PhaseII.py calls.
// Woodcock tracking in the EMEC region is a command of the Geant4 of the release, patched by ATLAS.
// The first command of the reference, /run/verbose 2, only sets the output and is left out.
constexpr std::array emCommands = {
    "/process/em/applyCuts true",
    "/process/em/UseGeneralProcess true",
    "/process/em/useWoodcockTracking EMEC",
};

// The default production cut of the reference: PhysicsListSvcCfg
// (G4AtlasServices/G4AtlasServicesConfig.py) sets GeneralCut to 1, in the internal unit of length,
// and PhysicsListSvc::SetPhysicsOptions passes it to SetDefaultCutValue once the physics is built.
// The regions with cuts of their own keep them.
constexpr double defaultCut = 1.0 * CLHEP::mm;

// The neutron time cut of the reference: Sim.NeutronTimeCut of SimConfigFlags.py, which
// PhysicsListSvc::SetPhysicsOptions sends once the physics is built. The reference sets no neutron
// energy cut (Sim.NeutronEnergyCut -1).
constexpr const char *neutronTimeCut = "/physics_engine/neutron/timeLimit 150 ns";

// The stacking action of the reference, configured as AthenaStackingActionToolCfg
// (G4UserActions/G4UserActionsConfig.py) does it for an ATLAS geometry in an ISF job: neutrinos are
// killed, and the thresholds and weights of the Russian roulette are those that
// enableNeutronRussianRoulette and enablePhotonRussianRoulette
// (SimulationConfig/G4Optimizations.py) set for the campaign. The photon energy cut keeps the
// default of AthenaStackingActionTool, off.
constexpr G4UA::AthenaStackingAction::Config stackingConfig = {
    .killAllNeutrinos = true,
    .photonEnergyCut = -1.0,
    .applyNRR = true,
    .russianRouletteNeutronThreshold = 2.0 * CLHEP::MeV,
    .russianRouletteNeutronWeight = 10.0,
    .applyPRR = true,
    .russianRoulettePhotonThreshold = 0.5 * CLHEP::MeV,
    .russianRoulettePhotonWeight = 10.0,
    .isISFJob = true,
};

void applyCommand(const std::string &command) {
    const int status = G4UImanager::GetUIpointer()->ApplyCommand(command);
    if (status != 0) {
        throw std::runtime_error("Geant4 command failed with status " + std::to_string(status) +
                                 ": " + command);
    }
}

// The extra particles of inputs/extra_particles.txt, in the form of the property
// ExtraParticlesConfig: name to mass, width, charge, PDG code and lifetime.
std::map<std::string, std::vector<double>> readExtraParticles(const std::string &path) {
    std::istringstream in = athena::openInputTable(path, "scripts/export_simulation_input.sh");
    std::map<std::string, std::vector<double>> particles;
    std::string name;
    double mass = 0;
    double width = 0;
    double charge = 0;
    double pdg = 0;
    double lifetime = 0;
    std::string line;
    while (std::getline(in, line)) {
        if (line.starts_with('#')) {
            continue;
        }
        std::istringstream fields(line);
        if (!(fields >> name >> mass >> width >> charge >> pdg >> lifetime)) {
            throw std::runtime_error("physics: malformed line in " + path);
        }
        particles[name] = {mass, width, charge, pdg, lifetime};
    }
    if (particles.empty()) {
        throw std::runtime_error("physics: no particle in " + path);
    }
    return particles;
}

template <typename T>
std::unique_ptr<T> makeTool(const std::string &type, const std::string &name) {
    auto tool = std::make_unique<T>(type, name, nullptr);
    athena::clearConfiguration();
    if (tool->initialize().isFailure()) {
        throw std::runtime_error("physics: " + name + " initialisation failed");
    }
    return tool;
}

// The physics constructor that adds the extra particles of the reference to Geant4 (Athena
// ExtraParticlesPhysicsTool), read from inputs/extra_particles.txt (export_simulation_input.sh).
G4VPhysicsConstructor *makeExtraParticlesPhysics(const std::string &inputs) {
    athena::configure("ExtraParticlesConfig", readExtraParticles(inputs + "/extra_particles.txt"));
    const auto tool = makeTool<ExtraParticlesPhysicsTool>("ExtraParticlesPhysicsTool",
                                                          "ExtraParticlesPhysicsTool");
    return tool->GetPhysicsOption().release();
}

// The physics constructor that adds multiple scattering and ionisation to the extra particles of
// the reference (Athena G4EMProcessesPhysicsTool), with the particle list of
// G4EMProcessesPhysicsToolCfg (G4ExtraProcesses/G4ExtraProcessesConfig.py).
G4VPhysicsConstructor *makeExtraProcessesPhysics() {
    athena::configure("ParticleList", std::vector<int>{5132});
    const auto tool =
        makeTool<G4EMProcessesPhysicsTool>("G4EMProcessesPhysicsTool", "G4EMProcessesPhysicsTool");
    return tool->GetPhysicsOption().release();
}

// The physics constructor that adds the step limiter to every particle (Athena
// G4StepLimitationTool).
G4VPhysicsConstructor *makeStepLimitationPhysics() {
    const auto tool =
        makeTool<G4StepLimitationTool>("G4StepLimitationTool", "G4StepLimitationTool");
    return tool->GetPhysicsOption().release();
}

} // namespace

G4VModularPhysicsList *makeReferencePhysicsList(const std::string &inputs) {
    G4PhysListFactory factory;
    G4VModularPhysicsList *physics = factory.GetReferencePhysList("FTFP_BERT_ATL");
    // In the order in which PhysicsListSvc registers them: the extra particles, their
    // electromagnetic processes and the step limitation, then the fast simulation process. The
    // physics list owns their constructors.
    physics->RegisterPhysics(makeExtraParticlesPhysics(inputs));
    physics->RegisterPhysics(makeExtraProcessesPhysics());
    physics->RegisterPhysics(makeStepLimitationPhysics());
    physics->RegisterPhysics(FastSimulation::makePhysics());
    return physics;
}

void sendElectromagneticCommands() {
    for (const char *command : emCommands) {
        applyCommand(command);
    }
}

void applyReferenceCuts(G4VModularPhysicsList &physics) {
    physics.SetDefaultCutValue(defaultCut);
    applyCommand(neutronTimeCut);
}

std::unique_ptr<G4UserStackingAction> makeReferenceStackingAction() {
    const auto record = [](const std::string &property, const auto &value) {
        athena::recordValue("G4UA::AthenaStackingActionTool." + property, value);
    };
    record("KillAllNeutrinos", stackingConfig.killAllNeutrinos);
    record("PhotonEnergyCut", stackingConfig.photonEnergyCut);
    record("ApplyNRR", stackingConfig.applyNRR);
    record("NRRThreshold", stackingConfig.russianRouletteNeutronThreshold);
    record("NRRWeight", stackingConfig.russianRouletteNeutronWeight);
    record("ApplyPRR", stackingConfig.applyPRR);
    record("PRRThreshold", stackingConfig.russianRoulettePhotonThreshold);
    record("PRRWeight", stackingConfig.russianRoulettePhotonWeight);
    record("IsISFJob", stackingConfig.isISFJob);
    return std::make_unique<G4UA::AthenaStackingAction>(stackingConfig);
}

} // namespace lorentzet::simulation
