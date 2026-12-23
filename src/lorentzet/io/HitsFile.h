// The hits file of lorentzet (issue #7): the LAr and Tile hits of each event in the persistent
// classes of the ATLAS HITS files (LArHitContainer_p2, TileHitVector_p1), filled by the Athena
// converters, in the tree CollectionTree, one entry per event, with one branch per collection named
// as in the ATLAS files (LArHitContainer_p2_LArHitEMB). The branches are split into one sub-branch
// per member, so that uproot reads them without ROOT; ROOT reads them by the same names
// (docs/reproduce.md, D27 to D30).
#ifndef LORENTZET_IO_HITSFILE_H
#define LORENTZET_IO_HITSFILE_H

#include <array>
#include <cstddef>
#include <memory>
#include <string>

#include "GaudiKernel/MsgStream.h"
#include "LArSimEvent/LArHitContainer.h"
#include "LArSimEventTPCnv/LArHitContainerCnv_p2.h"
#include "LArSimEventTPCnv/LArHitContainer_p2.h"
#include "TileSimEvent/TileHitVector.h"
#include "TileSimEventTPCnv/TileHitVectorCnv_p1.h"
#include "TileSimEventTPCnv/TileHitVector_p1.h"

class TFile;
class TTree;

namespace lorentzet::io {

// The LAr collections, in the order of their branches in the HITS file of the reference.
inline constexpr std::array<const char *, 4> larCollections = {"LArHitEMB", "LArHitEMEC",
                                                               "LArHitFCAL", "LArHitHEC"};
inline constexpr const char *tileCollection = "TileHitVec";
inline constexpr const char *treeName = "CollectionTree";

// Writes the hits file. The LAr tables (athena::loadLArTables) must be loaded first: the LAr
// converter numbers the cells with CaloCell_ID.
class HitsFileWriter {
  public:
    explicit HitsFileWriter(const std::string &path);
    ~HitsFileWriter();
    HitsFileWriter(const HitsFileWriter &) = delete;
    HitsFileWriter &operator=(const HitsFileWriter &) = delete;
    HitsFileWriter(HitsFileWriter &&) = delete;
    HitsFileWriter &operator=(HitsFileWriter &&) = delete;

    // Writes one event; the LAr containers come in the order of larCollections.
    void write(const std::array<const LArHitContainer *, 4> &lar, const TileHitVector &tile);

    // Writes the tree and closes the file; the destructor does it if it was not done.
    void close();

  private:
    std::unique_ptr<TFile> m_file;
    TTree *m_tree = nullptr;
    std::array<std::unique_ptr<LArHitContainer_p2>, 4> m_lar;
    std::array<LArHitContainer_p2 *, 4> m_larAddresses{};
    std::unique_ptr<TileHitVector_p1> m_tile;
    TileHitVector_p1 *m_tileAddress = nullptr;
    LArHitContainerCnv_p2 m_larCnv;
    TileHitVectorCnv_p1 m_tileCnv;
    MsgStream m_log;
};

// Reads a hits file back into the transient hits with the Athena converters. The LAr tables must
// be loaded first, as for the writer.
class HitsFileReader {
  public:
    explicit HitsFileReader(const std::string &path);
    ~HitsFileReader();
    HitsFileReader(const HitsFileReader &) = delete;
    HitsFileReader &operator=(const HitsFileReader &) = delete;
    HitsFileReader(HitsFileReader &&) = delete;
    HitsFileReader &operator=(HitsFileReader &&) = delete;

    std::size_t events() const;

    // Reads one event into the containers, in the order of larCollections.
    void read(std::size_t event, std::array<LArHitContainer, 4> &lar, TileHitVector &tile);

  private:
    std::unique_ptr<TFile> m_file;
    TTree *m_tree = nullptr;
    std::array<LArHitContainer_p2 *, 4> m_lar{};
    TileHitVector_p1 *m_tile = nullptr;
    LArHitContainerCnv_p2 m_larCnv;
    TileHitVectorCnv_p1 m_tileCnv;
    MsgStream m_log;
};

} // namespace lorentzet::io

#endif
