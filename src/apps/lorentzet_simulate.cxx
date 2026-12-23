// lorentzet-simulate: simulates single particles in the world of the reference and reports the Tile
// hits of each event.
//
// Usage: lorentzet-simulate [--inputs DIR] [--particle NAME] [--energy GEV] [--eta ETA]
//                           [--phi PHI] [--events N] [--seed SEED]
//   defaults: inputs, pi-, 50 GeV, eta 0.35, phi 0.1, 10 events, seed 1
// The particle starts at the origin. The physics list is FTFP_BERT_ATL, as in the reference; the
// physics options, the magnetic field and the fast simulation models of the reference are not yet
// part of lorentzet.
#include <cmath>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "CLHEP/Random/Random.h"
#include "CLHEP/Units/SystemOfUnits.h"
#include "G4Event.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "G4PhysListFactory.hh"
#include "G4RunManager.hh"
#include "G4UserEventAction.hh"
#include "G4VUserDetectorConstruction.hh"
#include "G4VUserPrimaryGeneratorAction.hh"
#include "TileSimEvent/TileHit.h"

#include "lorentzet/athena/TileLookupLoader.h"
#include "lorentzet/geometry/AtlasGeometry.h"
#include "lorentzet/simulation/TileHitsCollector.h"

namespace {

struct Options {
    std::string inputs = "inputs";
    std::string particle = "pi-";
    double energy = 50. * CLHEP::GeV;
    double eta = 0.35;
    double phi = 0.1;
    int events = 10;
    long seed = 1;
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
        } else {
            throw std::invalid_argument("unknown option " + argument);
        }
    }
    return options;
}

class DetectorConstruction : public G4VUserDetectorConstruction {
  public:
    DetectorConstruction(lorentzet::geometry::AtlasGeometry &geometry,
                         lorentzet::simulation::TileHitsCollector &tile)
        : m_geometry(geometry), m_tile(tile) {}

    G4VPhysicalVolume *Construct() override {
        return m_geometry.buildWorld();
    }

    void ConstructSDandField() override {
        std::cout << "Tile sensitive detector attached to " << m_tile.attach()
                  << " logical volumes\n";
    }

  private:
    lorentzet::geometry::AtlasGeometry &m_geometry;
    lorentzet::simulation::TileHitsCollector &m_tile;
};

class ParticleGun : public G4VUserPrimaryGeneratorAction {
  public:
    explicit ParticleGun(const Options &options) : m_gun(std::make_unique<G4ParticleGun>(1)) {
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
    }

  private:
    std::unique_ptr<G4ParticleGun> m_gun;
};

class EventAction : public G4UserEventAction {
  public:
    explicit EventAction(lorentzet::simulation::TileHitsCollector &tile) : m_tile(tile) {}

    void BeginOfEventAction(const G4Event * /*event*/) override {
        m_tile.beginEvent();
    }

    void EndOfEventAction(const G4Event *event) override {
        const TileHitVector &hits = m_tile.endEvent();
        double energy = 0;
        for (const TileHit &hit : hits) {
            for (int i = 0; i < hit.size(); ++i) {
                energy += hit.energy(i);
            }
        }
        std::cout << "event " << event->GetEventID() << ": " << hits.size() << " Tile hits, energy "
                  << energy / CLHEP::MeV << " MeV\n";
    }

  private:
    lorentzet::simulation::TileHitsCollector &m_tile;
};

} // namespace

int main(int argc, char **argv) {
    try {
        const Options options = parse(std::vector<std::string>(argv + 1, argv + argc));
        CLHEP::HepRandom::setTheSeed(options.seed);

        lorentzet::geometry::AtlasGeometry geometry(
            lorentzet::geometry::GeometryInputs::inDirectory(options.inputs));
        lorentzet::athena::loadTileLookup(options.inputs + "/tile_lookup.txt");
        lorentzet::simulation::TileHitsCollector tile;

        auto *runManager = new G4RunManager();
        runManager->SetUserInitialization(new DetectorConstruction(geometry, tile));
        G4PhysListFactory factory;
        runManager->SetUserInitialization(factory.GetReferencePhysList("FTFP_BERT_ATL"));
        runManager->SetUserAction(new ParticleGun(options));
        runManager->SetUserAction(new EventAction(tile));
        runManager->Initialize();
        runManager->BeamOn(options.events);
        // The run manager is not deleted: its destructor cleans the volume stores, which the
        // assemblies of the geometry still reference until the end of the process.
        return EXIT_SUCCESS;
    } catch (const std::exception &error) {
        std::cerr << "lorentzet-simulate: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
