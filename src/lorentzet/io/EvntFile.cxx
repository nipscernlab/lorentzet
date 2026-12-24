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
    const std::string genEventsBranch = "McEventCollection_p6_" + collection;
    if (m_tree->SetBranchAddress(genEventsBranch.c_str(), &m_genEvents) < 0) {
        throw std::runtime_error("EVNT file: " + path + " has no branch " + genEventsBranch);
    }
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
    // The converter allocates the transient events with new, so that McEventCollection owns them
    // (compat/AthAllocators/DataPool.h).
    m_cnv.setPileup();
}

EvntFileReader::~EvntFileReader() {
    // ROOT made the persistent objects for the branch addresses; they belong to the reader.
    m_staticFields.clear();
    m_tree->ResetBranchAddresses();
    delete m_genEvents;      // NOLINT(cppcoreguidelines-owning-memory)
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
    m_cnv.persToTrans(m_genEvents, &genEvents, m_log);

    const auto value = [&](std::size_t index) {
        TTreeFormula &formula = *m_staticFields.at(index);
        formula.GetNdata();
        return formula.EvalInstance64(0);
    };
    info.runNumber = static_cast<std::uint32_t>(value(0));
    info.eventNumber = static_cast<std::uint64_t>(value(1));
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
