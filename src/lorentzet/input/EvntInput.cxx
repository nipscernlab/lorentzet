// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/input/EvntInput.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "DetDescrDBEnvelopeSvc.h"
#include "ExtraParticlesPhysicsTool.h"
#include "G4EMProcessesPhysicsTool.h"
#include "G4Event.hh"
#include "G4StepLimitationTool.h"
#include "G4VPhysicsConstructor.hh"
#include "BeamSpotConditionsData/BeamSpotData.h"
#include "GaudiKernel/SmartIF.h"
#include "GaudiKernel/ThreadLocalContext.h"
#include "GenParticleGenericFilter.h"
#include "GenParticleInteractingFilter.h"
#include "GenParticlePositionFilter.h"
#include "GenParticleSimAcceptList.h"
#include "GenParticleSimQuasiStableFilter.h"
#include "GeoIDSvc.h"
#include "ISFEnvelopeDefSvc.h"
#include "InputConverter.h"
#include "TruthPreselectionTool.h"
#include "ZeroLifetimePositioner.h"

namespace lorentzet::input {
namespace {

void check(StatusCode status, const std::string &what) {
    if (status.isFailure()) {
        throw std::runtime_error("EVNT input: " + what + " failed");
    }
}

// The event information that the simulation of the reference writes to the HITS file: the event
// numbers, the channel and the weights of the EVNT file, with the run, luminosity block and time
// stamp of its event context, and the beam spot of its conditions.
constexpr std::uint32_t referenceLumiBlock = 1;
constexpr std::uint32_t referenceTimeStamp = 1;

// The fallback envelopes of inputs/envelopes.txt: the DB node, r and z of each region.
struct Envelope {
    std::string node;
    std::vector<double> r;
    std::vector<double> z;
};

std::map<std::string, Envelope> readEnvelopes(const std::string &path, bool &enableFallback) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("EVNT input: cannot read " + path +
                                 " (scripts/export_simulation_input.sh)");
    }
    std::map<std::string, Envelope> envelopes;
    std::string line;
    std::string region;
    while (std::getline(in, line)) {
        std::istringstream words(line);
        std::string first;
        words >> first;
        if (first == "EnableFallback") {
            int value = 0;
            words >> value;
            enableFallback = value != 0;
        } else if (first == "r" || first == "z") {
            auto &values = first == "r" ? envelopes.at(region).r : envelopes.at(region).z;
            double value = 0;
            while (words >> value) {
                values.push_back(value);
            }
        } else if (!first.empty()) {
            region = first;
            words >> envelopes[region].node;
        }
    }
    return envelopes;
}

// The extra particles of inputs/extra_particles.txt, in the form of the property
// ExtraParticlesConfig: name to mass, width, charge, PDG code and lifetime.
std::map<std::string, std::vector<double>> readExtraParticles(const std::string &path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("EVNT input: cannot read " + path +
                                 " (scripts/export_simulation_input.sh)");
    }
    std::map<std::string, std::vector<double>> particles;
    std::string name;
    double mass = 0;
    double width = 0;
    double charge = 0;
    double pdg = 0;
    double lifetime = 0;
    while (in >> name >> mass >> width >> charge >> pdg >> lifetime) {
        particles[name] = {mass, width, charge, pdg, lifetime};
    }
    return particles;
}

template <typename T>
std::unique_ptr<T> makeTool(const std::string &type, const std::string &name) {
    auto tool = std::make_unique<T>(type, name, nullptr);
    athena::clearConfiguration();
    check(tool->initialize(), name + " initialisation");
    return tool;
}

template <typename T> std::unique_ptr<T> makeService(const std::string &name) {
    auto service = std::make_unique<T>(name, nullptr);
    athena::clearConfiguration();
    check(service->initialize(), name + " initialisation");
    return service;
}

} // namespace

G4VPhysicsConstructor *makeExtraParticlesPhysics(const std::string &inputs) {
    athena::configure("ExtraParticlesConfig", readExtraParticles(inputs + "/extra_particles.txt"));
    const auto tool = makeTool<ExtraParticlesPhysicsTool>("ExtraParticlesPhysicsTool",
                                                          "ExtraParticlesPhysicsTool");
    return tool->GetPhysicsOption().release();
}

G4VPhysicsConstructor *makeExtraProcessesPhysics() {
    athena::configure("ParticleList", std::vector<int>{5132});
    const auto tool =
        makeTool<G4EMProcessesPhysicsTool>("G4EMProcessesPhysicsTool", "G4EMProcessesPhysicsTool");
    return tool->GetPhysicsOption().release();
}

G4VPhysicsConstructor *makeStepLimitationPhysics() {
    const auto tool =
        makeTool<G4StepLimitationTool>("G4StepLimitationTool", "G4StepLimitationTool");
    return tool->GetPhysicsOption().release();
}

EvntInput::EvntInput(const std::string &evntFile, const std::string &inputs) : m_reader(evntFile) {
    setReferenceBeamSpot();

    // The envelopes of the regions (AtlasGeometry_EnvelopeDefSvc, ISF_ISFEnvelopeDefSvc and
    // ISF_GeoIDSvc of the reference).
    bool enableFallback = false;
    const auto envelopes = readEnvelopes(inputs + "/envelopes.txt", enableFallback);
    athena::configure("EnableFallback", enableFallback);
    const std::vector<std::pair<std::string, std::string>> regions = {
        {"BeamPipe", "DBBeamPipeNode"},
        {"InDet", "DBInDetNode"},
        {"Calo", "DBCaloNode"},
        {"Muon", "DBMSNode"},
        {"Cavern", "DBCavernNode"}};
    for (const auto &[region, nodeProperty] : regions) {
        const Envelope &envelope = envelopes.at(region);
        athena::configure(nodeProperty, envelope.node);
        athena::configure("Fallback" + region + "R", envelope.r);
        athena::configure("Fallback" + region + "Z", envelope.z);
    }
    m_atlasEnvelopes = makeService<DetDescrDBEnvelopeSvc>("AtlasGeometry_EnvelopeDefSvc");
    athena::declareService<IEnvelopeDefSvc>("AtlasGeometry_EnvelopeDefSvc", m_atlasEnvelopes.get());
    m_isfEnvelopes = makeService<ISF::ISFEnvelopeDefSvc>("ISF_ISFEnvelopeDefSvc");
    athena::declareService<IEnvelopeDefSvc>("ISF_ISFEnvelopeDefSvc", m_isfEnvelopes.get());
    m_geoID = makeService<ISF::GeoIDSvc>("ISF_GeoIDSvc");
    athena::declareService<ISF::IGeoIDSvc>("ISF_GeoIDSvc", m_geoID.get());

    // The filters of the generator particles, with the properties of the reference job.
    athena::configure(
        "AcceptLists",
        std::vector<std::string>{
            "G4particle_acceptlist.txt",
            // An absolute path, which PathResolver takes as it is; Athena finds this
            // list in the run directory, which DATAPATH holds.
            std::filesystem::absolute(inputs + "/G4particle_acceptlist_ExtraParticles.txt")
                .string()});
    athena::configure("UseShadowEvent", true);
    m_acceptList = makeTool<ISF::GenParticleSimAcceptList>(
        "ISF::GenParticleSimAcceptList", "ISF_ParticleSimAcceptList_ExtraParticles");
    athena::configure("CheckRegion", std::vector<int>{1, 2, 3, 4, 5});
    m_positionFilter = makeTool<ISF::GenParticlePositionFilter>(
        "ISF::GenParticlePositionFilter", "ISF_ParticlePositionFilterDynamic");
    athena::configure("MinEta", -6.0);
    athena::configure("MaxEta", 6.0);
    athena::configure("MaxApplicableRadius", 30.0);
    m_etaPhiFilter = makeTool<ISF::GenParticleGenericFilter>("ISF::GenParticleGenericFilter",
                                                             "ISF_EtaPhiFilter");
    m_interactingFilter = makeTool<ISF::GenParticleInteractingFilter>(
        "ISF::GenParticleInteractingFilter", "ISF_GenParticleInteractingFilter");
    const std::vector<ISF::IGenParticleFilter *> filters = {
        m_acceptList.get(), m_positionFilter.get(), m_etaPhiFilter.get(),
        m_interactingFilter.get()};

    // The quasi-stable particles: the filter that finds them, the patch and the preselection of the
    // truth record.
    m_quasiStableFilter = makeTool<ISF::GenParticleSimQuasiStableFilter>(
        "ISF::GenParticleSimQuasiStableFilter", "ISF_GenParticleSimQuasiStableFilter");
    athena::configure("ApplyPatch", true);
    athena::configure("RemovePatch", true);
    m_quasiStablePatcher =
        makeService<Simulation::ZeroLifetimePositioner>("ZeroLifetimePositioner");
    athena::configure("GenParticleFilters", filters);
    athena::configure("QuasiStableParticleFilter",
                      static_cast<ISF::IGenParticleFilter *>(m_quasiStableFilter.get()));
    m_truthPreselection =
        makeTool<ISF::TruthPreselectionTool>("ISF::TruthPreselectionTool", "TruthPreselectionTool");

    // The input converter.
    athena::configure("GenParticleFilters", filters);
    athena::configure("QuasiStableParticlesIncluded", true);
    athena::configure("UseShadowEvent", true);
    athena::configure("UseGeneratedParticleMass", false);
    m_converter = makeService<ISF::InputConverter>("ISF_InputConverter");
}

EvntInput::~EvntInput() = default;

std::size_t EvntInput::events() const {
    return m_reader.events();
}

void EvntInput::generate(std::size_t index, G4Event &event) {
    m_reader.read(index, m_genEvents, m_eventInfo);
    // EventInfoCnv::massageEventInfo of EventAthenaPool, which reads the old EventInfo in a job
    // that modifies the event identifiers, as the simulation does: a channel number of zero becomes
    // the run number of the file, and the generator event number the event number.
    // EventInfoCnvTool then copies both into xAOD::EventInfo for simulated events.
    constexpr std::uint32_t isSimulation = 1;
    if (m_reader.oldEventInfo() && m_eventInfo.mcChannelNumber == 0 &&
        (m_eventInfo.eventTypeBitmask & isSimulation) != 0) {
        m_eventInfo.mcChannelNumber = m_eventInfo.runNumber;
        m_eventInfo.mcEventNumber = m_eventInfo.eventNumber;
    }
    m_eventInfo.runNumber = referenceRunNumber;
    m_eventInfo.lumiBlock = referenceLumiBlock;
    m_eventInfo.timeStamp = referenceTimeStamp;
    const InDet::BeamSpotData &beamSpot = athena::beamSpotStore();
    m_eventInfo.beamPosX = static_cast<float>(beamSpot.beamPos().x());
    m_eventInfo.beamPosY = static_cast<float>(beamSpot.beamPos().y());
    m_eventInfo.beamPosZ = static_cast<float>(beamSpot.beamPos().z());
    m_eventInfo.beamPosSigmaX = beamSpot.beamSigma(0);
    m_eventInfo.beamPosSigmaY = beamSpot.beamSigma(1);
    m_eventInfo.beamPosSigmaZ = beamSpot.beamSigma(2);
    m_eventInfo.beamTiltXZ = beamSpot.beamTilt(0);
    m_eventInfo.beamTiltYZ = beamSpot.beamTilt(1);
    athena::setCurrentEvent(index, referenceRunNumber, m_eventInfo.eventNumber);

    // SimKernelMT::execute with UseShadowEvent: the beam effects, the shadow copy with the patch of
    // the quasi-stable particles, and the preselected truth record.
    m_beamEffects.apply(m_genEvents);
    m_shadow = std::make_unique<McEventCollection>(m_genEvents);
    m_truth = std::make_unique<McEventCollection>();
    for (HepMC::GenEvent *genEvent : *m_shadow) {
        check(m_quasiStablePatcher->applyWorkaround(*genEvent), "ZeroLifetimePositioner");
        m_truth->push_back(m_truthPreselection->filterGenEvent(*genEvent).release());
    }
    check(m_converter->convertHepMCToG4Event(*m_truth, event, *m_shadow), "InputConverter");
}

void EvntInput::finish() {
    for (HepMC::GenEvent *genEvent : *m_truth) {
        check(m_quasiStablePatcher->removeWorkaround(*genEvent), "ZeroLifetimePositioner");
    }
}

} // namespace lorentzet::input
