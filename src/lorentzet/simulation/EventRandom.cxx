// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/EventRandom.h"

#include "AtlasCLHEP_RandomGenerators/dSFMTEngine.h"
#include "GaudiKernel/ThreadLocalContext.h"
#include "Randomize.hh"

namespace lorentzet::simulation {

EventRandom::EventRandom(std::uint32_t offset)
    : m_wrapper([] { return new CLHEP::dSFMTEngine(); }, // NOLINT(cppcoreguidelines-owning-memory)
                1),
      m_offset(offset) {}

void EventRandom::beginEvent() {
    const EventContext &context = Gaudi::Hive::currentContext();
    m_wrapper.setSeedLegacy("Geant4", context, m_offset, ATHRNG::RNGWrapper::MC21Seeding);
    G4Random::setTheEngine(m_wrapper.getEngine(context));
}

} // namespace lorentzet::simulation
