// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// Adapted from Athena 25.0.62, Copyright CERN for the benefit of the ATLAS collaboration
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the Geant4 event information through which
// the Athena sensitive detectors reach the hit collections of the event and the truth user actions
// of the ISF follow the generator particle of the current track.
#ifndef LORENTZET_COMPAT_ATLASG4EVENTUSERINFO_H
#define LORENTZET_COMPAT_ATLASG4EVENTUSERINFO_H

#include <memory>
#include <utility>

#include "G4VUserEventInformation.hh"
#include "AtlasHepMC/GenEvent_fwd.h"
#include "AtlasHepMC/GenParticle.h"
#include "GaudiKernel/ThreadLocalContext.h"
#include "HitManagement/HitCollectionMap.h"

class AtlasG4EventUserInfo : public G4VUserEventInformation {
  public:
    explicit AtlasG4EventUserInfo(std::shared_ptr<HitCollectionMap> collections)
        : m_collections(std::move(collections)) {}
    // The input converter of Athena makes one when the event has none; lorentzet sets one with the
    // hit collections before the conversion.
    explicit AtlasG4EventUserInfo(const EventContext & /*ctx*/) {}
    void SetLastProcessedTrackID(int trackID) {
        m_lastProcessedTrackID = trackID;
    }
    void SetLastProcessedStep(int step) {
        m_lastProcessedStep = step;
    }
    void SetHepMCEvent(HepMC::GenEvent *event) {
        m_event = event;
    }
    HepMC::GenEvent *GetHepMCEvent() const {
        return m_event;
    }
    // The generator particle of the current primary and of the current track, which the truth user
    // actions of the ISF update as the track interacts.
    HepMC::ConstGenParticlePtr GetCurrentPrimaryGenParticle() const {
        return m_currentPrimaryGenParticle;
    }
    void SetCurrentPrimaryGenParticle(HepMC::ConstGenParticlePtr particle) {
        m_currentPrimaryGenParticle = std::move(particle);
    }
    HepMC::GenParticlePtr GetCurrentGenParticle() {
        return m_currentGenParticle;
    }
    HepMC::ConstGenParticlePtr GetCurrentGenParticle() const {
        return m_currentGenParticle;
    }
    void SetCurrentGenParticle(HepMC::GenParticlePtr particle) {
        m_currentGenParticle = std::move(particle);
    }
    std::shared_ptr<HitCollectionMap> GetHitCollectionMap() const {
        return m_collections;
    }
    void Print() const override {}

  private:
    std::shared_ptr<HitCollectionMap> m_collections;
    int m_lastProcessedTrackID = 0;
    int m_lastProcessedStep = 0;
    HepMC::GenEvent *m_event = nullptr;
    HepMC::ConstGenParticlePtr m_currentPrimaryGenParticle;
    HepMC::GenParticlePtr m_currentGenParticle;
};

#endif
