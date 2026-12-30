// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The end of each event: reports its hits, writes them to the hits file and stops the run when the
// looper killer aborts the event.
#ifndef LORENTZET_SIMULATION_EVENTACTION_H
#define LORENTZET_SIMULATION_EVENTACTION_H

#include "G4UserEventAction.hh"

class G4Event;

namespace lorentzet::input {
class EvntInput;
} // namespace lorentzet::input

namespace lorentzet::io {
class HitsFileWriter;
} // namespace lorentzet::io

namespace lorentzet::simulation {

class LArHitsCollector;
class TileHitsCollector;

// The hits file and the EVNT input may be null.
class EventAction : public G4UserEventAction {
  public:
    EventAction(LArHitsCollector &lar, TileHitsCollector &tile, io::HitsFileWriter *file,
                input::EvntInput *input)
        : m_lar(lar), m_tile(tile), m_file(file), m_input(input) {}

    void EndOfEventAction(const G4Event *event) override;

    // The identifier of the aborted event, or -1.
    int abortedEvent() const {
        return m_abortedEvent;
    }

  private:
    LArHitsCollector &m_lar;
    TileHitsCollector &m_tile;
    io::HitsFileWriter *m_file;
    input::EvntInput *m_input;
    int m_abortedEvent = -1;
};

} // namespace lorentzet::simulation

#endif
