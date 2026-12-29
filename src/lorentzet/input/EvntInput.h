// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The input of the simulation from an EVNT file (issue #8), as the ISF kernel of Athena 25.0.62
// prepares it in the job of tag s4676 (SimKernelMT, simulator FullG4MT_QS, UseShadowEvent):
//
// 1. the generator events of the EVNT file get the beam effects (BeamEffects);
// 2. a copy of them, the shadow event, gets the patch of the quasi-stable particles
//    (ZeroLifetimePositioner), and the truth record is that copy without the daughters of the
//    quasi-stable particles that Geant4 will decay (TruthPreselectionTool);
// 3. the input converter (ISF InputConverter) turns the particles of the truth record that pass its
//    filters into the primary particles of Geant4, with the decays of the quasi-stable particles
//    taken from the shadow event;
// 4. after Geant4, the patch is removed from the truth record, which goes to the hits file.
//
// The tools and services come from Athena (third_party/athena) with the properties of the reference
// job. In the ISF kernel every particle of the reference goes to Geant4 (the FullGeant4 selector in
// every region but the cavern), so the converter hands them all to Geant4 at once, in their order.
#ifndef LORENTZET_INPUT_EVNTINPUT_H
#define LORENTZET_INPUT_EVNTINPUT_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "GeneratorObjects/McEventCollection.h"
#include "lorentzet/input/BeamEffects.h"
#include "lorentzet/io/EvntFile.h"

class G4Event;
class G4VPhysicsConstructor;
class DetDescrDBEnvelopeSvc;
class ExtraParticlesPhysicsTool;

namespace ISF {
class GeoIDSvc;
class GenParticleGenericFilter;
class GenParticleInteractingFilter;
class GenParticlePositionFilter;
class GenParticleSimAcceptList;
class GenParticleSimQuasiStableFilter;
class InputConverter;
class ISFEnvelopeDefSvc;
class TruthPreselectionTool;
} // namespace ISF

namespace Simulation {
class ZeroLifetimePositioner;
} // namespace Simulation

namespace lorentzet::input {

// The physics constructor that adds the extra particles of the reference to Geant4 (Athena
// ExtraParticlesPhysicsTool), read from inputs/extra_particles.txt (export_simulation_input.sh).
// The caller registers it in the physics list, which takes ownership of it.
G4VPhysicsConstructor *makeExtraParticlesPhysics(const std::string &inputs);

// The physics constructor that adds multiple scattering and ionisation to the extra particles of
// the reference (Athena G4EMProcessesPhysicsTool), with the particle list of
// G4EMProcessesPhysicsToolCfg (G4ExtraProcesses/G4ExtraProcessesConfig.py). The caller registers it
// in the physics list, which takes ownership of it.
G4VPhysicsConstructor *makeExtraProcessesPhysics();

// The physics constructor that adds the step limiter to every particle (Athena
// G4StepLimitationTool). The caller registers it in the physics list, which takes ownership of it.
G4VPhysicsConstructor *makeStepLimitationPhysics();

class EvntInput {
  public:
    // Reads the EVNT file; the inputs directory holds the files of export_simulation_input.sh.
    // The LAr tables must be loaded (athena::loadLArTables) before: the envelope service reads the
    // geometry database through them.
    EvntInput(const std::string &evntFile, const std::string &inputs);
    ~EvntInput();
    EvntInput(const EvntInput &) = delete;
    EvntInput &operator=(const EvntInput &) = delete;
    EvntInput(EvntInput &&) = delete;
    EvntInput &operator=(EvntInput &&) = delete;

    std::size_t events() const;

    // Reads event `index` of the EVNT file and fills the primary vertices of the Geant4 event. The
    // event must already have its AtlasG4EventUserInfo.
    void generate(std::size_t index, G4Event &event);

    // Removes the patch of the quasi-stable particles from the truth record of the event, after
    // Geant4 has processed it.
    void finish();

    // The truth record and the event information of the event, for the hits file.
    const McEventCollection &truth() const {
        return *m_truth;
    }
    const io::EventInfo &eventInfo() const {
        return m_eventInfo;
    }

  private:
    io::EvntFileReader m_reader;
    BeamEffects m_beamEffects;
    std::unique_ptr<DetDescrDBEnvelopeSvc> m_atlasEnvelopes;
    std::unique_ptr<ISF::ISFEnvelopeDefSvc> m_isfEnvelopes;
    std::unique_ptr<ISF::GeoIDSvc> m_geoID;
    std::unique_ptr<ISF::GenParticleSimAcceptList> m_acceptList;
    std::unique_ptr<ISF::GenParticlePositionFilter> m_positionFilter;
    std::unique_ptr<ISF::GenParticleGenericFilter> m_etaPhiFilter;
    std::unique_ptr<ISF::GenParticleInteractingFilter> m_interactingFilter;
    std::unique_ptr<ISF::GenParticleSimQuasiStableFilter> m_quasiStableFilter;
    std::unique_ptr<Simulation::ZeroLifetimePositioner> m_quasiStablePatcher;
    std::unique_ptr<ISF::TruthPreselectionTool> m_truthPreselection;
    std::unique_ptr<ISF::InputConverter> m_converter;
    McEventCollection m_genEvents;
    std::unique_ptr<McEventCollection> m_shadow;
    std::unique_ptr<McEventCollection> m_truth;
    io::EventInfo m_eventInfo;
};

} // namespace lorentzet::input

#endif
