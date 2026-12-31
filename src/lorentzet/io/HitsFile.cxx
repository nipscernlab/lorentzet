// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/io/HitsFile.h"

#include <filesystem>
#include <stdexcept>
#include <string>

#include "Compression.h"
#include "TFile.h"
#include "TTree.h"

namespace lorentzet::io {
namespace {

// The settings of the HITS file of the reference: LZMA at level 1 for the file and its branches,
// and the baskets written every 10 events.
constexpr int compression = (ROOT::RCompressionSetting::EAlgorithm::kLZMA * 100) + 1;
constexpr Long64_t autoFlush = 10;
// Each member of the persistent classes in its own sub-branch.
constexpr int splitLevel = 99;
constexpr int basketSize = 32000;

std::string larBranch(const char *collection) {
    return std::string("LArHitContainer_p2_") + collection;
}

std::string tileBranch() {
    return std::string("TileHitVector_p1_") + tileCollection;
}

std::string truthBranch() {
    return std::string("McEventCollection_p6_") + truthCollection;
}

// The branches of the event information, one per field, with ROOT leaf types.
template <typename Visitor> void eventInfoBranches(EventInfo &info, Visitor visit) {
    visit("runNumber", &info.runNumber, "i");
    visit("eventNumber", &info.eventNumber, "l");
    visit("lumiBlock", &info.lumiBlock, "i");
    visit("timeStamp", &info.timeStamp, "i");
    visit("eventTypeBitmask", &info.eventTypeBitmask, "i");
    visit("mcChannelNumber", &info.mcChannelNumber, "i");
    visit("mcEventNumber", &info.mcEventNumber, "l");
    visit("actualInteractionsPerCrossing", &info.actualInteractionsPerCrossing, "F");
    visit("averageInteractionsPerCrossing", &info.averageInteractionsPerCrossing, "F");
    visit("beamPosX", &info.beamPosX, "F");
    visit("beamPosY", &info.beamPosY, "F");
    visit("beamPosZ", &info.beamPosZ, "F");
    visit("beamPosSigmaX", &info.beamPosSigmaX, "F");
    visit("beamPosSigmaY", &info.beamPosSigmaY, "F");
    visit("beamPosSigmaZ", &info.beamPosSigmaZ, "F");
    visit("beamPosSigmaXY", &info.beamPosSigmaXY, "F");
    visit("beamTiltXZ", &info.beamTiltXZ, "F");
    visit("beamTiltYZ", &info.beamTiltYZ, "F");
    visit("beamStatus", &info.beamStatus, "i");
}

constexpr const char *eventInfoPrefix = "EventInfo_";

} // namespace

void checkOutput(const std::string &output, const std::string &input) {
    namespace fs = std::filesystem;
    if (output.empty() || !fs::exists(output)) {
        return;
    }
    if (!fs::is_regular_file(output)) {
        throw std::invalid_argument("the output " + output + " is not a file");
    }
    if (!input.empty() && fs::exists(input) && fs::equivalent(output, input)) {
        throw std::invalid_argument("the output " + output + " is the input");
    }
}

HitsFileWriter::HitsFileWriter(const std::string &path, bool withInput)
    : m_file(TFile::Open(path.c_str(), "RECREATE", "", compression)),
      m_tile(std::make_unique<TileHitVector_p1>()), m_withInput(withInput),
      m_log("HitsFileWriter ") {
    if (!m_file || m_file->IsZombie()) {
        throw std::runtime_error("hits file: cannot create " + path);
    }
    // The file owns the tree.
    m_tree = new TTree(treeName, treeName); // NOLINT(cppcoreguidelines-owning-memory)
    m_tree->SetAutoFlush(autoFlush);
    for (std::size_t i = 0; i < larCollections.size(); ++i) {
        m_lar.at(i) = std::make_unique<LArHitContainer_p2>();
        m_larAddresses.at(i) = m_lar.at(i).get();
        m_tree->Branch(larBranch(larCollections.at(i)).c_str(), &m_larAddresses.at(i), basketSize,
                       splitLevel);
    }
    m_tileAddress = m_tile.get();
    m_tree->Branch(tileBranch().c_str(), &m_tileAddress, basketSize, splitLevel);
    if (m_withInput) {
        m_truth = std::make_unique<McEventCollection_p6>();
        m_truthAddress = m_truth.get();
        m_tree->Branch(truthBranch().c_str(), &m_truthAddress, basketSize, splitLevel);
        eventInfoBranches(m_info, [&](const char *field, auto *address, const char *type) {
            const std::string name = std::string(eventInfoPrefix) + field;
            m_tree->Branch(name.c_str(), address, (name + "/" + type).c_str());
        });
        m_tree->Branch((std::string(eventInfoPrefix) + "mcEventWeights").c_str(),
                       &m_info.mcEventWeights);
    }
}

HitsFileWriter::~HitsFileWriter() {
    try {
        close();
    } catch (const std::exception &) { // NOLINT(bugprone-empty-catch): a destructor cannot throw
    }
}

void HitsFileWriter::write(const std::array<const LArHitContainer *, 4> &lar,
                           const TileHitVector &tile) {
    if (m_tree == nullptr) {
        throw std::runtime_error("hits file: write after close");
    }
    for (std::size_t i = 0; i < lar.size(); ++i) {
        if (lar.at(i)->Name() != larCollections.at(i)) {
            throw std::runtime_error("hits file: LAr collection " + lar.at(i)->Name() +
                                     " in the place of " + larCollections.at(i));
        }
        *m_lar.at(i) = LArHitContainer_p2();
        m_larCnv.transToPers(lar.at(i), m_lar.at(i).get(), m_log);
    }
    *m_tile = TileHitVector_p1();
    m_tileCnv.transToPers(&tile, m_tile.get(), m_log);
    if (m_withInput) {
        throw std::runtime_error("hits file: an event without its truth record");
    }
    if (m_tree->Fill() < 0) {
        throw std::runtime_error("hits file: an event could not be written");
    }
}

void HitsFileWriter::write(const std::array<const LArHitContainer *, 4> &lar,
                           const TileHitVector &tile, const McEventCollection &truth,
                           const EventInfo &info) {
    if (!m_withInput) {
        throw std::runtime_error("hits file: the file has no truth record");
    }
    m_withInput = false;
    try {
        *m_truth = McEventCollection_p6();
        m_truthCnv.transToPers(&truth, m_truth.get(), m_log);
        m_info = info;
        write(lar, tile);
    } catch (...) {
        m_withInput = true;
        throw;
    }
    m_withInput = true;
}

void HitsFileWriter::close() {
    if (m_tree == nullptr) {
        return;
    }
    // ROOT reports a failed write, on a full disk for instance, only through these values.
    m_file->cd();
    const bool written = m_tree->Write() > 0;
    m_tree = nullptr;
    m_file->Close();
    if (!written || m_file->TestBit(TFile::kWriteError)) {
        throw std::runtime_error("hits file: the file could not be written completely");
    }
}

HitsFileReader::HitsFileReader(const std::string &path)
    : m_file(TFile::Open(path.c_str(), "READ")), m_log("HitsFileReader ") {
    if (!m_file || m_file->IsZombie()) {
        throw std::runtime_error("hits file: cannot open " + path);
    }
    m_tree = m_file->Get<TTree>(treeName);
    if (m_tree == nullptr) {
        throw std::runtime_error("hits file: " + path + " has no " + treeName);
    }
    for (std::size_t i = 0; i < larCollections.size(); ++i) {
        if (m_tree->SetBranchAddress(larBranch(larCollections.at(i)).c_str(), &m_lar.at(i)) < 0) {
            throw std::runtime_error("hits file: " + path + " has no branch " +
                                     larBranch(larCollections.at(i)));
        }
    }
    if (m_tree->SetBranchAddress(tileBranch().c_str(), &m_tile) < 0) {
        throw std::runtime_error("hits file: " + path + " has no branch " + tileBranch());
    }
    if (m_tree->GetBranch(truthBranch().c_str()) != nullptr) {
        m_tree->SetBranchAddress(truthBranch().c_str(), &m_truth);
        eventInfoBranches(m_info, [&](const char *field, auto *address, const char * /*type*/) {
            // The address without its type: ROOT would refuse std::uint64_t (unsigned long) for a
            // ULong64_t leaf (unsigned long long), which has the same layout.
            m_tree->SetBranchAddress((std::string(eventInfoPrefix) + field).c_str(),
                                     static_cast<void *>(address));
        });
        m_tree->SetBranchAddress((std::string(eventInfoPrefix) + "mcEventWeights").c_str(),
                                 &m_weights);
        m_truthCnv.setPileup();
    }
}

HitsFileReader::~HitsFileReader() {
    // ROOT made the persistent objects for the branch addresses; they belong to the reader.
    m_tree->ResetBranchAddresses();
    for (LArHitContainer_p2 *object : m_lar) {
        delete object; // NOLINT(cppcoreguidelines-owning-memory)
    }
    delete m_tile;    // NOLINT(cppcoreguidelines-owning-memory)
    delete m_truth;   // NOLINT(cppcoreguidelines-owning-memory)
    delete m_weights; // NOLINT(cppcoreguidelines-owning-memory)
}

std::size_t HitsFileReader::events() const {
    return static_cast<std::size_t>(m_tree->GetEntries());
}

void HitsFileReader::read(std::size_t event, std::array<LArHitContainer, 4> &lar,
                          TileHitVector &tile) {
    if (m_tree->GetEntry(static_cast<Long64_t>(event)) <= 0) {
        throw std::runtime_error("hits file: cannot read event " + std::to_string(event));
    }
    for (std::size_t i = 0; i < lar.size(); ++i) {
        m_larCnv.persToTrans(m_lar.at(i), &lar.at(i), m_log);
    }
    m_tileCnv.persToTrans(m_tile, &tile, m_log);
}

void HitsFileReader::readInput(McEventCollection &truth, EventInfo &info) {
    if (m_truth == nullptr) {
        throw std::runtime_error("hits file: the file has no truth record");
    }
    truth.clear();
    m_truthCnv.persToTrans(m_truth, &truth, m_log);
    info = m_info;
    info.mcEventWeights = m_weights != nullptr ? *m_weights : std::vector<float>{};
}

} // namespace lorentzet::io
