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
#include "FixG4CreatorProcess.h"
#include "G4VModularPhysicsList.hh"
#include "G4RunManager.hh"
#include "G4UserStackingAction.hh"
#include "G4AtlasSteppingAction.h"
#include "HitManagement/HitCollectionMap.h"
#include "LooperKiller.h"

#include "lorentzet/athena/LArTables.h"
#include "lorentzet/athena/TileLookupLoader.h"
#include "lorentzet/geometry/AtlasGeometry.h"
#include "lorentzet/input/EvntInput.h"
#include "lorentzet/io/HitsFile.h"
#include "lorentzet/simulation/DetectorConstruction.h"
#include "lorentzet/simulation/EventAction.h"
#include "lorentzet/simulation/FastSimulation.h"
#include "lorentzet/simulation/LArHitsCollector.h"
#include "lorentzet/simulation/MagneticField.h"
#include "lorentzet/simulation/PrimaryGenerators.h"
#include "lorentzet/simulation/ReferencePhysics.h"
#include "lorentzet/simulation/SettingsReport.h"
#include "lorentzet/simulation/SimulationTruth.h"
#include "lorentzet/simulation/TileHitsCollector.h"

namespace {

struct Options {
    std::string inputs = "inputs";
    std::string evnt;
    lorentzet::simulation::Particle particle = {
        .name = "pi-", .energy = 50. * CLHEP::GeV, .eta = 0.35, .phi = 0.1};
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
            options.particle.name = value;
        } else if (argument == "--energy") {
            options.particle.energy = std::stod(value) * CLHEP::GeV;
        } else if (argument == "--eta") {
            options.particle.eta = std::stod(value);
        } else if (argument == "--phi") {
            options.particle.phi = std::stod(value);
        } else if (argument == "--events") {
            options.events = std::stoi(value);
            if (options.events < 0) {
                throw std::invalid_argument("--events cannot be negative");
            }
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

} // namespace

int main(int argc, char **argv) {
    try {
        const Options options = parse(std::vector<std::string>(argv + 1, argv + argc));
        lorentzet::io::checkOutput(options.output, options.evnt);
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
        runManager->SetUserInitialization(new lorentzet::simulation::DetectorConstruction(
            geometry, lar, tile, fastSimulation, field));
        G4VModularPhysicsList *physics =
            lorentzet::simulation::makeReferencePhysicsList(options.inputs);
        runManager->SetUserInitialization(physics);
        // Geant4 accepts user actions only once the physics list is set.
        if (input) {
            truth = std::make_unique<lorentzet::simulation::SimulationTruth>();
        }
        // With an EVNT input the user actions of the simulation truth come first, as in the user
        // action service of the reference, and the event action writes the event after them.
        auto eventAction = std::make_unique<lorentzet::simulation::EventAction>(
            lar, tile, file.get(), input.get());
        const lorentzet::simulation::EventAction &eventEnd = *eventAction;
        // The looper killer of the reference, with the defaults of LooperKillerToolCfg, after the
        // stepping action of the track processor.
        G4UA::LooperKiller::Config looperConfig;
        looperConfig.MaxSteps = options.looperMaxSteps;
        auto looperKiller = std::make_unique<G4UA::LooperKiller>(looperConfig);
        const G4UA::LooperKiller &looper = *looperKiller;
        // enableG4Optimizations of the reference (SimulationConfig/G4Optimizations.py) adds this
        // action after the default ones: G4GammaGeneralProcess stands for the photon processes, and
        // the action gives the secondaries back the process that made them.
        auto creatorProcess = std::make_unique<G4UA::FixG4CreatorProcess>();
        if (input) {
            runManager->SetUserAction(
                new lorentzet::simulation::EvntPrimaries(*input, collections, lar, tile, *truth));
            runManager->SetUserAction(truth->makeEventAction({eventAction.get()}));
            runManager->SetUserAction(truth->makeTrackingAction());
            runManager->SetUserAction(
                truth->makeSteppingAction({looperKiller.release(), creatorProcess.release()}));
        } else {
            runManager->SetUserAction(
                new lorentzet::simulation::ParticleGun(options.particle, collections, lar, tile));
            runManager->SetUserAction(eventAction.release());
            auto stepping = std::make_unique<G4UA::G4AtlasSteppingAction>();
            stepping->addAction(looperKiller.release());
            stepping->addAction(creatorProcess.release());
            runManager->SetUserAction(stepping.release());
        }
        runManager->SetUserAction(lorentzet::simulation::makeReferenceStackingAction().release());
        lorentzet::simulation::sendElectromagneticCommands();
        runManager->Initialize();
        lorentzet::simulation::applyReferenceCuts(*physics);
        lorentzet::simulation::reportSettings(std::cout);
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
                  << lorentzet::athena::larIdentifierMisses() << '\n'
                  << "Tile fields without a cell in the lookup: "
                  << lorentzet::athena::tileIdentifierMisses() << '\n';
        if (lorentzet::athena::larIdentifierMisses() + lorentzet::athena::tileIdentifierMisses() >
            0) {
            throw std::runtime_error("hits without a cell in the tables of " + options.inputs);
        }
        // The run manager is not deleted: its destructor cleans the volume stores, which the
        // assemblies of the geometry still reference until the end of the process.
        return EXIT_SUCCESS;
    } catch (const std::exception &error) {
        std::cerr << "lorentzet-simulate: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
