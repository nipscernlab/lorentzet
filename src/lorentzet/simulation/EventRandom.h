// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The random numbers of Geant4, seeded for each event as the reference seeds them, so that an event
// does not depend on the ones before it.
#ifndef LORENTZET_SIMULATION_EVENTRANDOM_H
#define LORENTZET_SIMULATION_EVENTRANDOM_H

#include <cstdint>

#include "AthenaKernel/RNGWrapper.h"

namespace lorentzet::simulation {

// G4TransportTool::setupEvent of ISF_Geant4Tools in Athena 25.0.62 gives Geant4 a dSFMT engine and
// seeds it before each event from the name of its stream ("Geant4") and the event and run numbers.
// The offset enters the seed as that of RNGWrapper::setSeedLegacy: 0 gives the numbers of the
// reference, any other value another sequence for the same events.
class EventRandom {
  public:
    explicit EventRandom(std::uint32_t offset);

    // Seeds the engine for the event of the current context and hands it to Geant4.
    void beginEvent();

  private:
    ATHRNG::RNGWrapper m_wrapper;
    std::uint32_t m_offset;
};

} // namespace lorentzet::simulation

#endif
