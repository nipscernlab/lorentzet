// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. In Athena a HepMcParticleLink finds its
// particle through the event store; the simulation input of lorentzet only records in it, as the
// input converter of Athena does, the unique identifier of the particle and the number of its
// generator event, and prints them.
#ifndef LORENTZET_COMPAT_HEPMCPARTICLELINK_H
#define LORENTZET_COMPAT_HEPMCPARTICLELINK_H

#include <cstdint>
#include <ostream>
// TrackHelper.cxx of MCTruth uses std::as_const through this header, as the Athena one includes it.
#include <utility>

class IProxyDict;

class HepMcParticleLink {
  public:
    using index_type = std::uint32_t;
    enum PositionFlag : std::uint8_t { IS_EVENTNUM = 0, IS_POSITION = 1 };
    enum UniqueIDFlag : std::uint8_t { IS_ID = 0, IS_BARCODE = 1 };

    HepMcParticleLink() = default;
    explicit HepMcParticleLink(int uniqueID, index_type eventIndex = 0,
                               PositionFlag positionFlag = IS_EVENTNUM,
                               UniqueIDFlag uniqueIDFlag = IS_ID)
        : m_uniqueID(uniqueID), m_eventIndex(eventIndex), m_positionFlag(positionFlag),
          m_uniqueIDFlag(uniqueIDFlag) {}
    // The event store of the link is not kept: lorentzet has none.
    HepMcParticleLink(int uniqueID, index_type eventIndex, PositionFlag positionFlag,
                      UniqueIDFlag uniqueIDFlag, IProxyDict * /*store*/)
        : HepMcParticleLink(uniqueID, eventIndex, positionFlag, uniqueIDFlag) {}

    int id() const {
        return m_uniqueID;
    }
    index_type eventIndex() const {
        return m_eventIndex;
    }

    bool operator==(const HepMcParticleLink &other) const {
        return m_uniqueID == other.m_uniqueID && m_eventIndex == other.m_eventIndex;
    }

  private:
    int m_uniqueID = 0;
    index_type m_eventIndex = 0;
    PositionFlag m_positionFlag = IS_EVENTNUM;
    UniqueIDFlag m_uniqueIDFlag = IS_ID;
};

inline std::ostream &operator<<(std::ostream &out, const HepMcParticleLink &link) {
    return out << "Event index " << link.eventIndex() << ", unique ID " << link.id();
}

#endif
