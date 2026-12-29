// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name. lorentzet runs one event at a time in one
// slot; the context of the event carries its run and event numbers, which seed the random numbers
// of the Athena tools as in Athena (AthenaKernel/RNGWrapper.h). lorentzet sets them before each
// event with lorentzet::athena::setCurrentEvent.
#ifndef LORENTZET_COMPAT_EVENTCONTEXT_H
#define LORENTZET_COMPAT_EVENTCONTEXT_H

#include <cstddef>
#include <cstdint>
#include <limits>

class EventIDBase {
  public:
    using number_type = std::uint32_t;
    using event_number_t = std::uint64_t;

    EventIDBase() = default;
    EventIDBase(number_type run, event_number_t event) : m_run(run), m_event(event) {}
    number_type run_number() const {
        return m_run;
    }
    event_number_t event_number() const {
        return m_event;
    }

  private:
    number_type m_run = 0;
    event_number_t m_event = 0;
};

class EventContext {
  public:
    using ContextID_t = std::size_t;
    using ContextEvt_t = std::size_t;
    static constexpr ContextEvt_t INVALID_CONTEXT_EVT = std::numeric_limits<ContextEvt_t>::max();

    EventContext() = default;
    EventContext(ContextEvt_t evt, const EventIDBase &eventID) : m_evt(evt), m_eventID(eventID) {}
    ContextID_t slot() const {
        return 0;
    }
    ContextEvt_t evt() const {
        return m_evt;
    }
    const EventIDBase &eventID() const {
        return m_eventID;
    }

  private:
    ContextEvt_t m_evt = INVALID_CONTEXT_EVT;
    EventIDBase m_eventID;
};

#endif
