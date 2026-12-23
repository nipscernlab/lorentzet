// Replacement for the Athena header of the same name: the Geant4 event information through which
// the Athena sensitive detectors reach the hit collections of the event.
#ifndef LORENTZET_COMPAT_ATLASG4EVENTUSERINFO_H
#define LORENTZET_COMPAT_ATLASG4EVENTUSERINFO_H

#include "G4VUserEventInformation.hh"
#include "HitManagement/HitCollectionMap.h"

class AtlasG4EventUserInfo : public G4VUserEventInformation {
  public:
    explicit AtlasG4EventUserInfo(HitCollectionMap *collections) : m_collections(collections) {}
    HitCollectionMap *GetHitCollectionMap() const {
        return m_collections;
    }
    void Print() const override {}

  private:
    HitCollectionMap *m_collections;
};

#endif
