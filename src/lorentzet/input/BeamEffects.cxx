// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/input/BeamEffects.h"

#include <stdexcept>
#include <string>
#include <vector>

#include "AtlasHepMC/GenEvent.h"
#include "AtlasHepMC/GenVertex.h"
#include "GaudiKernel/ThreadLocalContext.h"
#include "GenEventValidityChecker.h"
#include "GenEventVertexPositioner.h"
#include "VertexBeamCondPositioner.h"

namespace lorentzet::input {
namespace {

// The names of the tools in the job of the reference, which seed their random numbers.
constexpr const char *validityCheckerName = "BeamEffectsAlg.GenEventValidityChecker";
constexpr const char *vertexPositionerName = "BeamEffectsAlg.GenEventVertexPositioner";
constexpr const char *beamCondPositionerName =
    "BeamEffectsAlg.GenEventVertexPositioner.VertexBeamCondPositioner";

// BeamEffectsAlg::patchSignalProcessVertex of Athena 25.0.62 for an ISF job (ISFRun true in the
// reference): an event with no signal process vertex gets a new one at the origin.
void patchSignalProcessVertex(HepMC::GenEvent &event) {
    if (!HepMC::signal_process_vertex(&event)) {
        HepMC::FourVector signalPosition(0.0, 0.0, 0.0, 0.0);
        HepMC::GenVertexPtr signalVertex = HepMC::newGenVertexPtr(signalPosition);
        HepMC::set_signal_process_vertex(&event, signalVertex);
    }
}

void check(StatusCode status, const std::string &what) {
    if (status.isFailure()) {
        throw std::runtime_error("beam effects: " + what + " failed");
    }
}

} // namespace

void setReferenceBeamSpot() {
    // /Indet/Beampos of OFLCOND-MC21-SDR-RUN4-05 for run 350000, as BeamSpotCondAlg reports it in
    // the log of the reference: position (0, 0, 0), widths (0.012, 0.012, 50) mm, no tilt.
    athena::setBeamSpot(
        InDet::BeamSpotData(Amg::Vector3D(0, 0, 0), {0.012F, 0.012F, 50.0F}, {0.0F, 0.0F}));
}

BeamEffects::BeamEffects() {
    // The properties of VertexBeamCondPositioner in the reference job: time smearing with a width
    // of 0.175 ns (Sim.VertexTimeWidth), on the random stream VERTEX.
    athena::configure("SimpleTimeSmearing", true);
    athena::configure("TimeWidth", 0.175F);
    athena::configure("RandomStream", std::string("VERTEX"));
    m_beamCondPositioner = std::make_unique<Simulation::VertexBeamCondPositioner>(
        "Simulation::VertexBeamCondPositioner", beamCondPositionerName, nullptr);
    athena::clearConfiguration();
    check(m_beamCondPositioner->initialize(), "VertexBeamCondPositioner initialisation");

    m_validityChecker = std::make_unique<Simulation::GenEventValidityChecker>(
        "Simulation::GenEventValidityChecker", validityCheckerName, nullptr);
    check(m_validityChecker->initialize(), "GenEventValidityChecker initialisation");

    athena::configure("VertexShifters", std::vector<Simulation::ILorentzVectorGenerator *>{
                                            m_beamCondPositioner.get()});
    m_vertexPositioner = std::make_unique<Simulation::GenEventVertexPositioner>(
        "Simulation::GenEventVertexPositioner", vertexPositionerName, nullptr);
    athena::clearConfiguration();
    check(m_vertexPositioner->initialize(), "GenEventVertexPositioner initialisation");
}

BeamEffects::~BeamEffects() = default;

void BeamEffects::apply(McEventCollection &genEvents) const {
    const EventContext &ctx = Gaudi::Hive::currentContext();
    for (HepMC::GenEvent *event : genEvents) {
        patchSignalProcessVertex(*event);
        // The manipulators in the order of the reference job.
        check(m_validityChecker->manipulate(*event, ctx), "GenEventValidityChecker");
        check(m_vertexPositioner->manipulate(*event, ctx), "GenEventVertexPositioner");
    }
}

} // namespace lorentzet::input
