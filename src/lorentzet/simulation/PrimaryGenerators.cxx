// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/PrimaryGenerators.h"

#include <cmath>
#include <cstddef>
#include <stdexcept>

#include "G4Event.hh"
#include "G4ParticleGun.hh"
#include "G4ParticleTable.hh"
#include "GaudiKernel/ThreadLocalContext.h"
#include "MCTruth/AtlasG4EventUserInfo.h"

#include "lorentzet/input/BeamEffects.h"
#include "lorentzet/input/EvntInput.h"
#include "lorentzet/simulation/EventRandom.h"
#include "lorentzet/simulation/LArHitsCollector.h"
#include "lorentzet/simulation/SimulationTruth.h"
#include "lorentzet/simulation/TileHitsCollector.h"

namespace lorentzet::simulation {

ParticleGun::ParticleGun(const Particle &particle, std::shared_ptr<HitCollectionMap> collections,
                         LArHitsCollector &lar, TileHitsCollector &tile, EventRandom &random,
                         std::size_t skipped)
    : m_gun(std::make_unique<G4ParticleGun>(1)), m_collections(std::move(collections)), m_lar(lar),
      m_tile(tile), m_random(random), m_skipped(skipped) {
    G4ParticleDefinition *definition =
        G4ParticleTable::GetParticleTable()->FindParticle(particle.name);
    if (definition == nullptr) {
        throw std::invalid_argument("Geant4 has no particle " + particle.name);
    }
    m_gun->SetParticleDefinition(definition);
    m_gun->SetParticleEnergy(particle.energy);
    m_gun->SetParticlePosition(G4ThreeVector());
    const double theta = 2. * std::atan(std::exp(-particle.eta));
    m_gun->SetParticleMomentumDirection(G4ThreeVector(std::sin(theta) * std::cos(particle.phi),
                                                      std::sin(theta) * std::sin(particle.phi),
                                                      std::cos(theta)));
}

void ParticleGun::GeneratePrimaries(G4Event *event) {
    const std::size_t index = m_skipped + static_cast<std::size_t>(event->GetEventID());
    athena::setCurrentEvent(index, input::referenceRunNumber, index + 1);
    m_random.beginEvent();
    m_gun->GeneratePrimaryVertex(event);
    m_lar.beginEvent();
    m_tile.beginEvent();
    // The event owns its user information and deletes it with the event.
    event->SetUserInformation(new AtlasG4EventUserInfo(m_collections));
}

ParticleGun::~ParticleGun() = default;

void EvntPrimaries::GeneratePrimaries(G4Event *event) {
    m_lar.beginEvent();
    m_tile.beginEvent();
    // The event owns its user information and deletes it with the event.
    event->SetUserInformation(new AtlasG4EventUserInfo(m_collections));
    m_input.generate(m_skipped + static_cast<std::size_t>(event->GetEventID()), *event);
    m_random.beginEvent();
    m_truth.beginEvent(m_input.truth());
}

} // namespace lorentzet::simulation
