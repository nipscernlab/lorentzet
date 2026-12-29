// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The beam effects that the simulation of the reference applies to the generator events before
// Geant4, as BeamEffectsAlg of Athena 25.0.62 does in the job of tag s4676: a signal process vertex
// where the event has none, then the tools GenEventValidityChecker and GenEventVertexPositioner,
// the latter with VertexBeamCondPositioner, which shifts every vertex by a random displacement
// drawn from the beam spot and smears the time. The tools come from Athena (third_party/athena),
// with the names and properties of the reference job, so that their random numbers are seeded as
// there: by the tool name and the run and event numbers of the event context.
#ifndef LORENTZET_INPUT_BEAMEFFECTS_H
#define LORENTZET_INPUT_BEAMEFFECTS_H

#include <memory>

#include "GeneratorObjects/McEventCollection.h"

namespace Simulation {
class GenEventValidityChecker;
class GenEventVertexPositioner;
class VertexBeamCondPositioner;
} // namespace Simulation

namespace lorentzet::input {

// The run number of the simulation of the reference, the run of its conditions, which the event
// context carries (and the HITS file records) in place of the run number of the EVNT file.
inline constexpr unsigned int referenceRunNumber = 350000;

// Sets the beam spot of the conditions of the reference (docs/reproduce.md).
void setReferenceBeamSpot();

class BeamEffects {
  public:
    // The beam spot must be set (athena::setBeamSpot) before the events are processed.
    BeamEffects();
    ~BeamEffects();
    BeamEffects(const BeamEffects &) = delete;
    BeamEffects &operator=(const BeamEffects &) = delete;
    BeamEffects(BeamEffects &&) = delete;
    BeamEffects &operator=(BeamEffects &&) = delete;

    // Applies the beam effects to the generator events of one event, in the event context that
    // lorentzet set for it (athena::setCurrentEvent).
    void apply(McEventCollection &genEvents) const;

  private:
    std::unique_ptr<Simulation::VertexBeamCondPositioner> m_beamCondPositioner;
    std::unique_ptr<Simulation::GenEventValidityChecker> m_validityChecker;
    std::unique_ptr<Simulation::GenEventVertexPositioner> m_vertexPositioner;
};

} // namespace lorentzet::input

#endif
