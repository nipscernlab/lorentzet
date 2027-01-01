// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/EventRandom.h"

#include <string>

#include "AthenaBaseComps/AthService.h"
#include "AtlasCLHEP_RandomGenerators/dSFMTEngine.h"
#include "GaudiKernel/ThreadLocalContext.h"
#include "Randomize.hh"

namespace lorentzet::simulation {
namespace {

constexpr const char *streamName = "Geant4"; // RandomStreamName of G4TransportTool

} // namespace

EventRandom::EventRandom(std::uint32_t offset)
    : m_wrapper([] { return new CLHEP::dSFMTEngine(); }, // NOLINT(cppcoreguidelines-owning-memory)
                1),
      m_offset(offset) {
    athena::recordValue("ISF_FullGeant4Tool.RandomStreamName", std::string(streamName));
}

void EventRandom::beginEvent() {
    const EventContext &context = Gaudi::Hive::currentContext();
    m_wrapper.setSeedLegacy(streamName, context, m_offset, ATHRNG::RNGWrapper::MC21Seeding);
    G4Random::setTheEngine(m_wrapper.getEngine(context));
}

} // namespace lorentzet::simulation
