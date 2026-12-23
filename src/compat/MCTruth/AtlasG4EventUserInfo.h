// Replacement for the Athena header of the same name: the Geant4 event information through which
// the Athena sensitive detectors reach the hit collections of the event.
#ifndef LORENTZET_COMPAT_ATLASG4EVENTUSERINFO_H
#define LORENTZET_COMPAT_ATLASG4EVENTUSERINFO_H

#include <memory>
#include <utility>

#include "G4VUserEventInformation.hh"
#include "HitManagement/HitCollectionMap.h"

class AtlasG4EventUserInfo : public G4VUserEventInformation {
  public:
    explicit AtlasG4EventUserInfo(std::shared_ptr<HitCollectionMap> collections)
        : m_collections(std::move(collections)) {}
    std::shared_ptr<HitCollectionMap> GetHitCollectionMap() const {
        return m_collections;
    }
    void Print() const override {}

  private:
    std::shared_ptr<HitCollectionMap> m_collections;
};

#endif
