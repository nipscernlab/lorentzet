// Replacement for the Athena header of the same name: the Geant4 event information through which
// the Athena sensitive detectors reach the hit collections of the event.
#ifndef LORENTZET_COMPAT_ATLASG4EVENTUSERINFO_H
#define LORENTZET_COMPAT_ATLASG4EVENTUSERINFO_H

#include <memory>
#include <utility>

#include "G4VUserEventInformation.hh"
#include "AtlasHepMC/GenEvent_fwd.h"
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
    std::shared_ptr<HitCollectionMap> GetHitCollectionMap() const {
        return m_collections;
    }
    void Print() const override {}

  private:
    std::shared_ptr<HitCollectionMap> m_collections;
    int m_lastProcessedTrackID = 0;
    int m_lastProcessedStep = 0;
    HepMC::GenEvent *m_event = nullptr;
};

#endif
