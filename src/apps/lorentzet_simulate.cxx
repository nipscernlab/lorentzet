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
//                           [--eta ETA] [--phi PHI] [--events N] [--skip-events N] [--seed SEED]
//                           [--output FILE] [--looper-max-steps N]
//   defaults: inputs, no EVNT file, pi-, 50 GeV, eta 0.35, phi 0.1, 10 events (all the events of
//   an EVNT file), no event skipped, seed 0, no hits file, the step limit of the reference
//   (1000000), which only the test of the looper killer changes
// Geant4 is seeded for each event from its event and run numbers, as in the reference. With seed 0
// the random numbers are those of the reference; another seed gives the same events other ones.
// The output is written as FILE.part and gets its name only when the whole job succeeds.
// --skip-events leaves out the first events, so that an event is simulated on its own as in the
// whole file, or a file is split among jobs; the report counts the events of the job from 0.
// The physics list is FTFP_BERT_ATL with the physics options of the reference (the extra particles,
// their electromagnetic processes and the step limitation), its electromagnetic Geant4 commands,
// default production cut, neutron time cut and stacking action, in the magnetic field of the
// reference, with its fast simulation models.
#include <algorithm>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include "CLHEP/Units/SystemOfUnits.h"
#include "FixG4CreatorProcess.h"
#include "G4VModularPhysicsList.hh"
#include "G4RunManager.hh"
#include "G4UserStackingAction.hh"
#include "G4UserSteppingAction.hh"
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
#include "lorentzet/simulation/EventRandom.h"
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
    int skipEvents = 0;
    std::uint32_t seed = 0;
    std::string output;
    int looperMaxSteps = G4UA::LooperKiller::Config{}.MaxSteps;
};

// The number that the whole of `value` gives for `option`, from `low` to the largest of its type.
template <typename Number>
Number parseNumber(const std::string &option, const std::string &value,
                   Number low = std::numeric_limits<Number>::lowest()) {
    Number number{};
    const char *end = value.data() + value.size();
    const auto [last, error] = std::from_chars(value.data(), end, number);
    if (error != std::errc{} || last != end || !(number >= low) ||
        number > std::numeric_limits<Number>::max()) {
        throw std::invalid_argument("option " + option + " does not take " + value);
    }
    return number;
}

constexpr double smallestEnergy = std::numeric_limits<double>::min(); // GeV, above zero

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
            options.particle.energy = parseNumber(argument, value, smallestEnergy) * CLHEP::GeV;
        } else if (argument == "--eta") {
            options.particle.eta = parseNumber<double>(argument, value);
        } else if (argument == "--phi") {
            options.particle.phi = parseNumber<double>(argument, value);
        } else if (argument == "--events") {
            options.events = parseNumber(argument, value, 0);
        } else if (argument == "--skip-events") {
            options.skipEvents = parseNumber(argument, value, 0);
        } else if (argument == "--seed") {
            options.seed = parseNumber<std::uint32_t>(argument, value);
        } else if (argument == "--output") {
            options.output = value;
        } else if (argument == "--looper-max-steps") {
            options.looperMaxSteps = parseNumber(argument, value, 1);
        } else {
            throw std::invalid_argument("unknown option " + argument);
        }
    }
    return options;
}

// How many events the job simulates: those asked for, or all that are left of the EVNT file, or 10
// particles. Throws if the file does not have them.
int eventsToSimulate(const Options &options, const lorentzet::input::EvntInput *input) {
    if (input == nullptr) {
        return options.events < 0 ? 10 : options.events;
    }
    const auto available = static_cast<std::int64_t>(input->events());
    const std::int64_t left = available - options.skipEvents;
    const std::int64_t wanted =
        options.events < 0 ? std::max<std::int64_t>(left, 1) : options.events;
    if (wanted > left) {
        throw std::invalid_argument(options.evnt + " has " + std::to_string(available) +
                                    " events, too few for --skip-events and --events");
    }
    return static_cast<int>(wanted);
}

} // namespace

int main(int argc, char **argv) {
    try {
        const Options options = parse(std::vector<std::string>(argv + 1, argv + argc));
        // The file has another name until the job succeeds, so that a job that fails leaves no
        // partial file under the name of the output, nor destroys the one that was there.
        const std::string partial = options.output.empty() ? "" : options.output + ".part";
        lorentzet::io::checkOutput(options.output, options.evnt);
        lorentzet::io::checkOutput(partial, options.evnt);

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
        const int events = eventsToSimulate(options, input.get());
        std::unique_ptr<lorentzet::io::HitsFileWriter> file;
        if (!partial.empty()) {
            file = std::make_unique<lorentzet::io::HitsFileWriter>(partial, input != nullptr);
        }

        lorentzet::simulation::EventRandom random(options.seed);
        const auto skipped = static_cast<std::size_t>(options.skipEvents);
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
        const std::vector<G4UserSteppingAction *> steps = {looperKiller.release(),
                                                           creatorProcess.release()};
        if (input) {
            runManager->SetUserAction(new lorentzet::simulation::EvntPrimaries(
                *input, collections, lar, tile, *truth, random, skipped));
            runManager->SetUserAction(truth->makeEventAction({eventAction.get()}));
            runManager->SetUserAction(truth->makeTrackingAction());
            runManager->SetUserAction(truth->makeSteppingAction(steps));
        } else {
            runManager->SetUserAction(new lorentzet::simulation::ParticleGun(
                options.particle, collections, lar, tile, random, skipped));
            runManager->SetUserAction(eventAction.release());
            auto stepping = std::make_unique<G4UA::G4AtlasSteppingAction>();
            for (G4UserSteppingAction *step : steps) {
                stepping->addAction(step);
            }
            runManager->SetUserAction(stepping.release());
        }
        runManager->SetUserAction(lorentzet::simulation::makeReferenceStackingAction().release());
        lorentzet::simulation::sendElectromagneticCommands();
        runManager->Initialize();
        lorentzet::simulation::applyReferenceCuts(*physics);
        lorentzet::simulation::reportSettings(std::cout, steps);
        runManager->BeamOn(events);
        if (file) {
            file->close();
        }
        std::cout << "LooperKiller killed " << looper.getReport().killed_tracks << " tracks\n";
        if (eventEnd.abortedEvent() >= 0) {
            throw std::runtime_error(
                "event " + std::to_string(eventEnd.abortedEvent()) + " was aborted by " +
                (looper.getReport().killed_tracks > 0
                     ? "the looper killer, which stops the job of the reference"
                     : "Geant4 (messages above)"));
        }
        std::cout << "LAr fields without a cell in the identifier tables: "
                  << lorentzet::athena::larIdentifierMisses() << '\n'
                  << "Tile fields without a cell in the lookup: "
                  << lorentzet::athena::tileIdentifierMisses() << '\n';
        if (lorentzet::athena::larIdentifierMisses() + lorentzet::athena::tileIdentifierMisses() >
            0) {
            throw std::runtime_error("hits without a cell in the tables of " + options.inputs);
        }
        if (file) {
            std::filesystem::rename(partial, options.output);
        }
        // The run manager is not deleted: its destructor cleans the volume stores, which the
        // assemblies of the geometry still reference until the end of the process.
        return EXIT_SUCCESS;
    } catch (const std::exception &error) {
        std::cerr << "lorentzet-simulate: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
