// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/io/EvntFile.h"

#include <array>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

#include "AtlasHepMC/GenEvent.h"
#include "AtlasHepMC/GenParticle.h"
#include "TFile.h"
#include "TruthUtils/MagicNumbers.h"
#include "TTree.h"
#include "TTreeFormula.h"

namespace lorentzet::io {
namespace {

constexpr const char *treeName = "CollectionTree";
// The members of xAOD::EventAuxInfo_v3 that the event information takes from the static store of
// the EventInfo, in the order of the fields of EventInfo. That store is written unsplit and Athena
// alone has its class, so ROOT reads the members through the streamer information of the file.
constexpr std::array<const char *, 5> staticFields = {"runNumber", "eventNumber", "lumiBlock",
                                                      "timeStamp", "eventTypeBitmask"};
constexpr const char *dynamicPrefix = "xAOD::EventAuxInfo_v3_EventInfoAuxDyn.";
// The event information of the EVNT files of AthGeneration 21.6, written unsplit as well. These
// are the members of EventInfo_p4 that EventInfoCnv_p4 of EventTPCnv copies into EventInfo and
// that EventInfoCnvTool of xAODEventInfoCnv then copies into xAOD::EventInfo; the order is that of
// the indices below.
constexpr const char *eventInfo_p4 = "EventInfo_p4_McEventInfo";
constexpr std::array<const char *, 9> fields_p4 = {"m_event_ID.m_run_number",
                                                   "m_event_ID.m_event_number",
                                                   "m_event_ID.m_lumiBlock",
                                                   "m_event_ID.m_time_stamp",
                                                   "m_event_type.m_bit_mask",
                                                   "m_event_type.m_mc_channel_number",
                                                   "m_event_type.m_mc_event_number",
                                                   "m_event_type.m_mc_event_weights",
                                                   "m_event_flags"};
enum Field_p4 : std::uint8_t {
    runNumber_p4,
    eventNumber_p4,
    lumiBlock_p4,
    timeStamp_p4,
    bitMask_p4,
    mcChannelNumber_p4,
    mcEventNumber_p4,
    mcEventWeights_p4,
    eventFlags_p4
};
// The bits of EventType (EventType.cxx) and of xAOD::EventInfo (EventInfo_v1.h) for simulation,
// test beam and calibration, and the lumi flags of the old EventInfo (EventInfo.h).
constexpr std::array<std::pair<std::size_t, std::uint32_t>, 3> typeBits = {
    {{0, 1U}, {1, 2U}, {2, 4U}}};
constexpr std::size_t lumiFlags = 9;
constexpr std::uint32_t actualBits = 0x0000FFFFU;
constexpr std::uint32_t averageBits = 0xFFFF0000U;
constexpr unsigned averageShift = 16;
constexpr float noLumiFlags = -999.99F;

// The values of one member of an unsplit object, through the streamer information of the file.
std::vector<double> values(TTreeFormula &formula) {
    const int count = formula.GetNdata();
    std::vector<double> result;
    result.reserve(static_cast<std::size_t>(count));
    for (int i = 0; i < count; ++i) {
        result.push_back(formula.EvalInstance(i));
    }
    return result;
}

std::uint64_t value64(TTreeFormula &formula) {
    formula.GetNdata();
    return static_cast<std::uint64_t>(formula.EvalInstance64(0));
}

} // namespace

TruthSummary summarise(const McEventCollection &genEvents) {
    TruthSummary summary;
    for (const HepMC::GenEvent *genEvent : genEvents) {
        summary.vertices += genEvent->vertices().size();
        for (const auto &particle : genEvent->particles()) {
            ++summary.particles;
            if (!HepMC::is_simulation_particle(particle)) {
                ++summary.generator;
            }
            if (particle->status() == 1) {
                ++summary.stable;
                summary.stableEnergy += particle->momentum().e();
            }
        }
    }
    return summary;
}

std::string describe(const TruthSummary &summary) {
    std::ostringstream text;
    text << summary.vertices << " vertices, " << summary.particles << " particles ("
         << summary.generator << " from the generator), " << summary.stable << " stable, energy "
         << std::fixed << std::setprecision(3) << summary.stableEnergy << " MeV";
    return text.str();
}

EvntFileReader::EvntFileReader(const std::string &path, const std::string &collection)
    : m_file(TFile::Open(path.c_str(), "READ")), m_log("EvntFileReader ") {
    if (!m_file || m_file->IsZombie()) {
        throw std::runtime_error("EVNT file: cannot open " + path);
    }
    m_tree = m_file->Get<TTree>(treeName);
    if (m_tree == nullptr) {
        throw std::runtime_error("EVNT file: " + path + " has no " + treeName);
    }
    const std::string branch5 = "McEventCollection_p5_" + collection;
    const std::string branch6 = "McEventCollection_p6_" + collection;
    m_genEvents_p5 = m_tree->GetBranch(branch5.c_str()) != nullptr;
    if (m_genEvents_p5) {
        m_tree->SetBranchAddress(branch5.c_str(), &m_genEvents5);
    } else if (m_tree->SetBranchAddress(branch6.c_str(), &m_genEvents6) < 0) {
        throw std::runtime_error("EVNT file: " + path + " has neither " + branch5 + " nor " +
                                 branch6);
    }
    m_eventInfo_p4 = m_tree->GetBranch(eventInfo_p4) != nullptr;
    if (m_eventInfo_p4) {
        bindEventInfo_p4();
    } else {
        bindEventInfoXaod(path);
    }
    // The converters allocate the transient events with new, so that McEventCollection owns them
    // (compat/AthAllocators/DataPool.h).
    m_cnv5.setPileup();
    m_cnv6.setPileup();
}

void EvntFileReader::bindEventInfo_p4() {
    for (const char *field : fields_p4) {
        auto formula = std::make_unique<TTreeFormula>(field, field, m_tree);
        if (formula->GetNdim() == 0) {
            throw std::runtime_error(std::string("EVNT file: no EventInfo_p4 member ") + field);
        }
        m_staticFields.push_back(std::move(formula));
    }
}

void EvntFileReader::bindEventInfoXaod(const std::string &path) {
    for (const char *field : staticFields) {
        auto formula = std::make_unique<TTreeFormula>(field, field, m_tree);
        if (formula->GetNdim() == 0) {
            throw std::runtime_error(std::string("EVNT file: no EventInfo member ") + field);
        }
        m_staticFields.push_back(std::move(formula));
    }
    const auto dynamic = [&](const char *member, void *address) {
        const std::string branch = std::string(dynamicPrefix) + member;
        if (m_tree->SetBranchAddress(branch.c_str(), address) < 0) {
            throw std::runtime_error("EVNT file: " + path + " has no branch " + branch);
        }
    };
    dynamic("mcChannelNumber", &m_mcChannelNumber);
    dynamic("mcEventNumber", &m_mcEventNumber);
    dynamic("mcEventWeights", static_cast<void *>(&m_mcEventWeights));
    dynamic("actualInteractionsPerCrossing", &m_actualMu);
    dynamic("averageInteractionsPerCrossing", &m_averageMu);
    // The beam spot is set by the simulation: a HITS file has it, an EVNT file does not.
    const auto beam = [&](const char *member, void *address) {
        const std::string branch = std::string(dynamicPrefix) + member;
        if (m_tree->GetBranch(branch.c_str()) != nullptr) {
            m_tree->SetBranchAddress(branch.c_str(), address);
        }
    };
    beam("beamPosX", &m_beam.posX);
    beam("beamPosY", &m_beam.posY);
    beam("beamPosZ", &m_beam.posZ);
    beam("beamPosSigmaX", &m_beam.sigmaX);
    beam("beamPosSigmaY", &m_beam.sigmaY);
    beam("beamPosSigmaZ", &m_beam.sigmaZ);
    beam("beamPosSigmaXY", &m_beam.sigmaXY);
    beam("beamTiltXZ", &m_beam.tiltXZ);
    beam("beamTiltYZ", &m_beam.tiltYZ);
    beam("beamStatus", &m_beam.status);
}

EvntFileReader::~EvntFileReader() {
    // ROOT made the persistent objects for the branch addresses; they belong to the reader.
    m_staticFields.clear();
    m_tree->ResetBranchAddresses();
    delete m_genEvents5;     // NOLINT(cppcoreguidelines-owning-memory)
    delete m_genEvents6;     // NOLINT(cppcoreguidelines-owning-memory)
    delete m_mcEventWeights; // NOLINT(cppcoreguidelines-owning-memory)
}

std::size_t EvntFileReader::events() const {
    return static_cast<std::size_t>(m_tree->GetEntries());
}

void EvntFileReader::read(std::size_t event, McEventCollection &genEvents, EventInfo &info) {
    const auto entry = static_cast<Long64_t>(event);
    if (m_tree->GetEntry(entry) <= 0) {
        throw std::runtime_error("EVNT file: cannot read event " + std::to_string(event));
    }
    genEvents.clear();
    if (m_genEvents_p5) {
        m_cnv5.persToTrans(m_genEvents5, &genEvents, m_log);
    } else {
        m_cnv6.persToTrans(m_genEvents6, &genEvents, m_log);
    }
    info = EventInfo();
    if (m_eventInfo_p4) {
        readEventInfo_p4(info);
    } else {
        readEventInfoXaod(info);
    }
}

// As EventInfoCnvTool::convert of xAODEventInfoCnv in Athena 25.0.62 fills xAOD::EventInfo from
// the EventInfo that EventInfoCnv_p4 reads: the identifiers of the event, the type bits of
// simulation, test beam and calibration, the generator fields only for simulation, and the pile-up
// from the lumi flags, which hold none in an EVNT file. The beam spot stays zero.
void EvntFileReader::readEventInfo_p4(EventInfo &info) {
    const auto field = [&](Field_p4 index) -> TTreeFormula & { return *m_staticFields.at(index); };
    info.runNumber = static_cast<std::uint32_t>(value64(field(runNumber_p4)));
    info.eventNumber = value64(field(eventNumber_p4));
    info.lumiBlock = static_cast<std::uint32_t>(value64(field(lumiBlock_p4)));
    info.timeStamp = static_cast<std::uint32_t>(value64(field(timeStamp_p4)));
    const std::vector<double> bits = values(field(bitMask_p4));
    for (const auto &[bit, flag] : typeBits) {
        if (bit < bits.size() && bits[bit] != 0) {
            info.eventTypeBitmask |= flag;
        }
    }
    if ((info.eventTypeBitmask & typeBits[0].second) != 0) {
        info.mcChannelNumber = static_cast<std::uint32_t>(value64(field(mcChannelNumber_p4)));
        info.mcEventNumber = value64(field(mcEventNumber_p4));
        for (const double weight : values(field(mcEventWeights_p4))) {
            info.mcEventWeights.push_back(static_cast<float>(weight));
        }
    }
    // EventInfoCnv_p4 keeps the default flags, one zero per subdetector, when the file has none.
    const std::vector<double> flags = values(field(eventFlags_p4));
    if (flags.empty()) {
        return;
    }
    if (flags.size() <= lumiFlags) {
        info.actualInteractionsPerCrossing = noLumiFlags;
        info.averageInteractionsPerCrossing = noLumiFlags;
        return;
    }
    const auto lumi = static_cast<std::uint32_t>(flags[lumiFlags]);
    info.actualInteractionsPerCrossing = static_cast<float>(lumi & actualBits) * 0.01F;
    info.averageInteractionsPerCrossing =
        static_cast<float>((lumi & averageBits) >> averageShift) * 0.01F;
}

void EvntFileReader::readEventInfoXaod(EventInfo &info) {
    const auto value = [&](std::size_t index) { return value64(*m_staticFields.at(index)); };
    info.runNumber = static_cast<std::uint32_t>(value(0));
    info.eventNumber = value(1);
    info.lumiBlock = static_cast<std::uint32_t>(value(2));
    info.timeStamp = static_cast<std::uint32_t>(value(3));
    info.eventTypeBitmask = static_cast<std::uint32_t>(value(4));
    info.mcChannelNumber = m_mcChannelNumber;
    info.mcEventNumber = m_mcEventNumber;
    info.mcEventWeights = m_mcEventWeights != nullptr ? *m_mcEventWeights : std::vector<float>{};
    info.actualInteractionsPerCrossing = m_actualMu;
    info.averageInteractionsPerCrossing = m_averageMu;
    info.beamPosX = m_beam.posX;
    info.beamPosY = m_beam.posY;
    info.beamPosZ = m_beam.posZ;
    info.beamPosSigmaX = m_beam.sigmaX;
    info.beamPosSigmaY = m_beam.sigmaY;
    info.beamPosSigmaZ = m_beam.sigmaZ;
    info.beamPosSigmaXY = m_beam.sigmaXY;
    info.beamTiltXZ = m_beam.tiltXZ;
    info.beamTiltYZ = m_beam.tiltYZ;
    info.beamStatus = m_beam.status;
}

} // namespace lorentzet::io
