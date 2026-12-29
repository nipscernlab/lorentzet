// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name: the context of the event being simulated,
// which lorentzet sets before each event.
#ifndef LORENTZET_COMPAT_THREADLOCALCONTEXT_H
#define LORENTZET_COMPAT_THREADLOCALCONTEXT_H

#include <cstdint>

#include "GaudiKernel/EventContext.h"

namespace lorentzet::athena {
inline EventContext &currentContextStore() {
    static EventContext context;
    return context;
}

// Sets the context of the next event: its index in the job and its run and event numbers.
inline void setCurrentEvent(EventContext::ContextEvt_t index, std::uint32_t run,
                            std::uint64_t event) {
    currentContextStore() = EventContext(index, EventIDBase(run, event));
}
} // namespace lorentzet::athena

namespace Gaudi::Hive {
inline const EventContext &currentContext() {
    return lorentzet::athena::currentContextStore();
}
} // namespace Gaudi::Hive

#endif
