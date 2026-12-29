// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// lorentzet-simulate: simulates the events of an ATLAS EVNT file (--evnt), as the simulation of the
// reference reads them (lorentzet/input/EvntInput.h), or single particles from the origin, in the
// world of the reference, and reports the calorimeter hits of each event (LAr and Tile); with
// --output it also writes them to a hits file in the classes of the ATLAS HITS files
// (lorentzet/io/HitsFile.h), with the truth record and the event information of an EVNT input. The
// truth record holds the interactions that the simulation truth of the reference records
// (lorentzet/simulation/SimulationTruth.h). A track that reaches the step limit of the looper
// killer of the reference is killed and its event aborted, which stops the run with an error, as
// the job of the reference stops.
//
// Usage: lorentzet-simulate [--inputs DIR] [--evnt FILE] [--particle NAME] [--energy GEV]
//                           [--eta ETA] [--phi PHI] [--events N] [--seed SEED] [--output FILE]
//                           [--looper-max-steps N]
//   defaults: inputs, no EVNT file, pi-, 50 GeV, eta 0.35, phi 0.1, 10 events (all the events of
//   an EVNT file), seed 1, no hits file, the step limit of the reference (1000000), which only
//   the test of the looper killer changes
// The physics list is FTFP_BERT_ATL with the physics options of the reference (the extra particles,
// their electromagnetic processes and the step limitation), its electromagnetic Geant4 commands,
// default production cut, neutron time cut and stacking action, in the magnetic field of the
// reference, with its fast simulation models.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "CLHEP/Random/Random.h"
#include "CLHEP/Units/SystemOfUnits.h"
#include "G4Event.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4PhysListFactory.hh"
#include "AthenaStackingAction.h"
#include "G4VModularPhysicsList.hh"
#include "G4RunManager.hh"
#include "G4UImanager.hh"
#include "G4UserEventAction.hh"
#include "G4VUserDetectorConstruction.hh"
#include "G4VUserPrimaryGeneratorAction.hh"
#include "LArSimEvent/LArHit.h"
#include "LooperKiller.h"
#include "MCTruth/AtlasG4EventUserInfo.h"
#include "TileSimEvent/TileHit.h"

#include "lorentzet/athena/LArTables.h"
#include "lorentzet/athena/TileLookupLoader.h"
#include "lorentzet/geometry/AtlasGeometry.h"
#include "lorentzet/input/EvntInput.h"
#include "lorentzet/io/HitsFile.h"
#include "lorentzet/simulation/FastSimulation.h"
#include "lorentzet/simulation/LArHitsCollector.h"
#include "lorentzet/simulation/MagneticField.h"
#include "lorentzet/simulation/SimulationTruth.h"
#include "lorentzet/simulation/TileHitsCollector.h"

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

struct Options {
    std::string inputs = "inputs";
    std::string evnt;
    std::string particle = "pi-";
    double energy = 50. * CLHEP::GeV;
    double eta = 0.35;
    double phi = 0.1;
    int events = -1;
    long seed = 1;
    std::string output;
    int looperMaxSteps = G4UA::LooperKiller::Config{}.MaxSteps;
};

Options parse(const std::vector<std::string> &arguments) {
    Options options;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const std::string &argument = arguments[i];
        if (i + 1 >= arguments.size()) {
            throw std::invalid_argument("option " + argument + " needs a value");
        }
        const std::string &value = arguments[++i];
        if (argument == "--inputs") {
            options.inputs = value;
        } else if (argument == "--evnt") {
            options.evnt = value;
        } else if (argument == "--particle") {
            options.particle = value;
        } else if (argument == "--energy") {
            options.energy = std::stod(value) * CLHEP::GeV;
        } else if (argument == "--eta") {
            options.eta = std::stod(value);
        } else if (argument == "--phi") {
            options.phi = std::stod(value);
        } else if (argument == "--events") {
            options.events = std::stoi(value);
        } else if (argument == "--seed") {
            options.seed = std::stol(value);
        } else if (argument == "--output") {
            options.output = value;
        } else if (argument == "--looper-max-steps") {
            options.looperMaxSteps = std::stoi(value);
        } else {
            throw std::invalid_argument("unknown option " + argument);
        }
    }
    return options;
}

class DetectorConstruction : public G4VUserDetectorConstruction {
  public:
    DetectorConstruction(lorentzet::geometry::AtlasGeometry &geometry,
                         lorentzet::simulation::LArHitsCollector &lar,
                         lorentzet::simulation::TileHitsCollector &tile,
                         lorentzet::simulation::FastSimulation &fastSimulation,
                         const lorentzet::simulation::MagneticField &field)
        : m_geometry(geometry), m_lar(lar), m_tile(tile), m_fastSimulation(fastSimulation),
          m_field(field) {}

    G4VPhysicalVolume *Construct() override {
        return m_geometry.buildWorld();
    }

    void ConstructSDandField() override {
        const auto volumes = m_lar.attach();
        for (std::size_t i = 0; i < volumes.size(); ++i) {
            std::cout << lorentzet::simulation::LArHitsCollector::collectionNames.at(i)
                      << " sensitive detectors attached to " << volumes.at(i)
                      << " logical volumes\n";
        }
        std::cout << "Tile sensitive detector attached to " << m_tile.attach()
                  << " logical volumes\n";
        // G4AtlasDetectorConstructionTool makes the fast simulation models after the sensitive
        // detectors and before the field managers.
        for (const std::string &model : m_fastSimulation.attach()) {
            std::cout << "Fast simulation model " << model << " made\n";
        }
        m_field.attach();
    }

  private:
    lorentzet::geometry::AtlasGeometry &m_geometry;
    lorentzet::simulation::LArHitsCollector &m_lar;
    lorentzet::simulation::TileHitsCollector &m_tile;
    lorentzet::simulation::FastSimulation &m_fastSimulation;
    const lorentzet::simulation::MagneticField &m_field;
};

// Makes the primary particle and opens the hit collections of the event before Geant4 processes
// it, as Athena does before it hands the event to Geant4: the sensitive detectors find their
// collections through the event information when Geant4 initialises them for the event.
class ParticleGun : public G4VUserPrimaryGeneratorAction {
  public:
    ParticleGun(const Options &options, std::shared_ptr<HitCollectionMap> collections,
                lorentzet::simulation::LArHitsCollector &lar,
                lorentzet::simulation::TileHitsCollector &tile)
        : m_gun(std::make_unique<G4ParticleGun>(1)), m_collections(std::move(collections)),
          m_lar(lar), m_tile(tile) {
        m_gun->SetParticleDefinition(
            G4ParticleTable::GetParticleTable()->FindParticle(options.particle));
        m_gun->SetParticleEnergy(options.energy);
        m_gun->SetParticlePosition(G4ThreeVector());
        const double theta = 2. * std::atan(std::exp(-options.eta));
        m_gun->SetParticleMomentumDirection(G4ThreeVector(std::sin(theta) * std::cos(options.phi),
                                                          std::sin(theta) * std::sin(options.phi),
                                                          std::cos(theta)));
    }

    void GeneratePrimaries(G4Event *event) override {
        m_gun->GeneratePrimaryVertex(event);
        m_lar.beginEvent();
        m_tile.beginEvent();
        // The event owns its user information and deletes it with the event.
        event->SetUserInformation(new AtlasG4EventUserInfo(m_collections));
    }

  private:
    std::unique_ptr<G4ParticleGun> m_gun;
    std::shared_ptr<HitCollectionMap> m_collections;
    lorentzet::simulation::LArHitsCollector &m_lar;
    lorentzet::simulation::TileHitsCollector &m_tile;
};

// Takes the primary particles of each event from the EVNT file and opens the hit collections, as
// ParticleGun does; the event information must exist before the input converter fills the event.
// The barcodes of the simulation truth start after those of the truth record of the event.
class EvntPrimaries : public G4VUserPrimaryGeneratorAction {
  public:
    EvntPrimaries(lorentzet::input::EvntInput &input, std::shared_ptr<HitCollectionMap> collections,
                  lorentzet::simulation::LArHitsCollector &lar,
                  lorentzet::simulation::TileHitsCollector &tile,
                  lorentzet::simulation::SimulationTruth &truth)
        : m_input(input), m_collections(std::move(collections)), m_lar(lar), m_tile(tile),
          m_truth(truth) {}

    void GeneratePrimaries(G4Event *event) override {
        m_lar.beginEvent();
        m_tile.beginEvent();
        // The event owns its user information and deletes it with the event.
        event->SetUserInformation(new AtlasG4EventUserInfo(m_collections));
        m_input.generate(static_cast<std::size_t>(event->GetEventID()), *event);
        m_truth.beginEvent(m_input.truth());
    }

  private:
    lorentzet::input::EvntInput &m_input;
    std::shared_ptr<HitCollectionMap> m_collections;
    lorentzet::simulation::LArHitsCollector &m_lar;
    lorentzet::simulation::TileHitsCollector &m_tile;
    lorentzet::simulation::SimulationTruth &m_truth;
};

class EventAction : public G4UserEventAction {
  public:
    EventAction(lorentzet::simulation::LArHitsCollector &lar,
                lorentzet::simulation::TileHitsCollector &tile, lorentzet::io::HitsFileWriter *file,
                lorentzet::input::EvntInput *input)
        : m_lar(lar), m_tile(tile), m_file(file), m_input(input) {}

    void EndOfEventAction(const G4Event *event) override {
        // An event that the looper killer aborts makes the reference job fail, since the transport
        // tool of the ISF then returns a failure; lorentzet ends the run there and fails too.
        if (event->IsAborted()) {
            m_abortedEvent = event->GetEventID();
            m_lar.endEvent();
            m_tile.endEvent();
            if (m_input != nullptr) {
                m_input->finish();
            }
            G4RunManager::GetRunManager()->AbortRun(true);
            return;
        }
        const auto containers = m_lar.endEvent();
        for (std::size_t i = 0; i < containers.size(); ++i) {
            double larEnergy = 0;
            for (const LArHit *hit : *containers.at(i)) {
                larEnergy += hit->energy();
            }
            std::cout << "event " << event->GetEventID() << ": " << containers.at(i)->size() << ' '
                      << lorentzet::simulation::LArHitsCollector::collectionNames.at(i)
                      << " hits, energy " << larEnergy / CLHEP::MeV << " MeV\n";
        }
        const TileHitVector &hits = m_tile.endEvent();
        double energy = 0;
        for (const TileHit &hit : hits) {
            for (int i = 0; i < hit.size(); ++i) {
                energy += hit.energy(i);
            }
        }
        std::cout << "event " << event->GetEventID() << ": " << hits.size() << " Tile hits, energy "
                  << energy / CLHEP::MeV << " MeV\n";
        if (m_input != nullptr) {
            m_input->finish();
        }
        if (m_file != nullptr && m_input != nullptr) {
            m_file->write(containers, hits, m_input->truth(), m_input->eventInfo());
        } else if (m_file != nullptr) {
            m_file->write(containers, hits);
        }
    }

    // The identifier of the aborted event, or -1.
    int abortedEvent() const {
        return m_abortedEvent;
    }

  private:
    lorentzet::simulation::LArHitsCollector &m_lar;
    lorentzet::simulation::TileHitsCollector &m_tile;
    lorentzet::io::HitsFileWriter *m_file;
    lorentzet::input::EvntInput *m_input;
    int m_abortedEvent = -1;
};

} // namespace

int main(int argc, char **argv) {
    try {
        const Options options = parse(std::vector<std::string>(argv + 1, argv + argc));
        CLHEP::HepRandom::setTheSeed(options.seed);

        lorentzet::geometry::AtlasGeometry geometry(
            lorentzet::geometry::GeometryInputs::inDirectory(options.inputs));
        lorentzet::athena::loadLArTables(options.inputs + "/lar_cells.txt",
                                         options.inputs + "/lar_geometry.txt");
        lorentzet::athena::loadTileLookup(options.inputs + "/tile_lookup.txt");
        auto collections = std::make_shared<HitCollectionMap>();
        lorentzet::simulation::LArHitsCollector lar(collections);
        lorentzet::simulation::TileHitsCollector tile(collections);
        std::unique_ptr<lorentzet::input::EvntInput> input;
        std::unique_ptr<lorentzet::simulation::SimulationTruth> truth;
        if (!options.evnt.empty()) {
            input = std::make_unique<lorentzet::input::EvntInput>(options.evnt, options.inputs);
        }
        std::unique_ptr<lorentzet::io::HitsFileWriter> file;
        if (!options.output.empty()) {
            file =
                std::make_unique<lorentzet::io::HitsFileWriter>(options.output, input != nullptr);
        }
        int events = options.events;
        if (events < 0) {
            events = input ? static_cast<int>(input->events()) : 10;
        }

        const lorentzet::simulation::MagneticField field;
        lorentzet::simulation::FastSimulation fastSimulation;
        auto *runManager = new G4RunManager();
        runManager->SetUserInitialization(
            new DetectorConstruction(geometry, lar, tile, fastSimulation, field));
        G4PhysListFactory factory;
        G4VModularPhysicsList *physics = factory.GetReferencePhysList("FTFP_BERT_ATL");
        // The physics options of the reference, in the order in which PhysicsListSvc registers
        // them: the extra particles, their electromagnetic processes and the step limitation, then
        // the fast simulation process. The physics list owns their constructors.
        physics->RegisterPhysics(lorentzet::input::makeExtraParticlesPhysics(options.inputs));
        physics->RegisterPhysics(lorentzet::input::makeExtraProcessesPhysics());
        physics->RegisterPhysics(lorentzet::input::makeStepLimitationPhysics());
        physics->RegisterPhysics(lorentzet::simulation::FastSimulation::makePhysics());
        runManager->SetUserInitialization(physics);
        // Geant4 accepts user actions only once the physics list is set.
        if (input) {
            truth = std::make_unique<lorentzet::simulation::SimulationTruth>();
        }
        // With an EVNT input the user actions of the simulation truth come first, as in the user
        // action service of the reference, and the event action writes the event after them.
        auto eventAction = std::make_unique<EventAction>(lar, tile, file.get(), input.get());
        const EventAction &eventEnd = *eventAction;
        // The looper killer of the reference, with the defaults of LooperKillerToolCfg, after the
        // stepping action of the track processor.
        G4UA::LooperKiller::Config looperConfig;
        looperConfig.MaxSteps = options.looperMaxSteps;
        auto looperKiller = std::make_unique<G4UA::LooperKiller>(looperConfig);
        const G4UA::LooperKiller &looper = *looperKiller;
        if (input) {
            runManager->SetUserAction(new EvntPrimaries(*input, collections, lar, tile, *truth));
            runManager->SetUserAction(truth->makeEventAction({eventAction.get()}));
            runManager->SetUserAction(truth->makeTrackingAction());
            runManager->SetUserAction(truth->makeSteppingAction({looperKiller.release()}));
        } else {
            runManager->SetUserAction(new ParticleGun(options, collections, lar, tile));
            runManager->SetUserAction(eventAction.release());
            runManager->SetUserAction(looperKiller.release());
        }
        runManager->SetUserAction(new G4UA::AthenaStackingAction(stackingConfig));
        for (const char *command : emCommands) {
            applyCommand(command);
        }
        runManager->Initialize();
        physics->SetDefaultCutValue(defaultCut);
        applyCommand(neutronTimeCut);
        runManager->BeamOn(events);
        if (file) {
            file->close();
        }
        std::cout << "LooperKiller killed " << looper.getReport().killed_tracks << " tracks\n";
        if (eventEnd.abortedEvent() >= 0) {
            throw std::runtime_error("event " + std::to_string(eventEnd.abortedEvent()) +
                                     " was aborted by the looper killer, which stops the job of "
                                     "the reference");
        }
        std::cout << "LAr fields without a cell in the identifier tables: "
                  << lorentzet::athena::larIdentifierMisses() << '\n';
        // The run manager is not deleted: its destructor cleans the volume stores, which the
        // assemblies of the geometry still reference until the end of the process.
        return EXIT_SUCCESS;
    } catch (const std::exception &error) {
        std::cerr << "lorentzet-simulate: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
