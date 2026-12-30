// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The primary particles of each event, from a particle gun or from an EVNT file. Both open the hit
// collections of the event.
#ifndef LORENTZET_SIMULATION_PRIMARYGENERATORS_H
#define LORENTZET_SIMULATION_PRIMARYGENERATORS_H

#include <memory>
#include <string>
#include <utility>

#include "G4VUserPrimaryGeneratorAction.hh"
#include "HitManagement/HitCollectionMap.h"

class G4Event;
class G4ParticleGun;

namespace lorentzet::input {
class EvntInput;
} // namespace lorentzet::input

namespace lorentzet::simulation {

class LArHitsCollector;
class SimulationTruth;
class TileHitsCollector;

// The particle of the gun, which starts at the origin; the energy is the kinetic one.
struct Particle {
    std::string name;
    double energy;
    double eta;
    double phi;
};

// Makes the primary particle and opens the hit collections of the event before Geant4 processes
// it, as Athena does before it hands the event to Geant4: the sensitive detectors find their
// collections through the event information when Geant4 initialises them for the event.
class ParticleGun : public G4VUserPrimaryGeneratorAction {
  public:
    ParticleGun(const Particle &particle, std::shared_ptr<HitCollectionMap> collections,
                LArHitsCollector &lar, TileHitsCollector &tile);

    void GeneratePrimaries(G4Event *event) override;

    ~ParticleGun() override;

  private:
    std::unique_ptr<G4ParticleGun> m_gun;
    std::shared_ptr<HitCollectionMap> m_collections;
    LArHitsCollector &m_lar;
    TileHitsCollector &m_tile;
};

// Takes the primary particles of each event from the EVNT file and opens the hit collections, as
// ParticleGun does; the event information must exist before the input converter fills the event.
// The barcodes of the simulation truth start after those of the truth record of the event.
class EvntPrimaries : public G4VUserPrimaryGeneratorAction {
  public:
    EvntPrimaries(input::EvntInput &input, std::shared_ptr<HitCollectionMap> collections,
                  LArHitsCollector &lar, TileHitsCollector &tile, SimulationTruth &truth)
        : m_input(input), m_collections(std::move(collections)), m_lar(lar), m_tile(tile),
          m_truth(truth) {}

    void GeneratePrimaries(G4Event *event) override;

  private:
    input::EvntInput &m_input;
    std::shared_ptr<HitCollectionMap> m_collections;
    LArHitsCollector &m_lar;
    TileHitsCollector &m_tile;
    SimulationTruth &m_truth;
};

} // namespace lorentzet::simulation

#endif
