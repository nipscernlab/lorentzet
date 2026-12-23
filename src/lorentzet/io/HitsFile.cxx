#include "lorentzet/io/HitsFile.h"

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

} // namespace

HitsFileWriter::HitsFileWriter(const std::string &path)
    : m_file(TFile::Open(path.c_str(), "RECREATE", "", compression)),
      m_tile(std::make_unique<TileHitVector_p1>()), m_log("HitsFileWriter ") {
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
    m_tree->Fill();
}

void HitsFileWriter::close() {
    if (m_tree == nullptr) {
        return;
    }
    m_file->cd();
    m_tree->Write();
    m_tree = nullptr;
    m_file->Close();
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
}

HitsFileReader::~HitsFileReader() {
    // ROOT made the persistent objects for the branch addresses; they belong to the reader.
    m_tree->ResetBranchAddresses();
    for (LArHitContainer_p2 *object : m_lar) {
        delete object; // NOLINT(cppcoreguidelines-owning-memory)
    }
    delete m_tile; // NOLINT(cppcoreguidelines-owning-memory)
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

} // namespace lorentzet::io
