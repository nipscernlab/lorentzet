// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The hits file of lorentzet (issue #7): the LAr and Tile hits of each event in the persistent
// classes of the ATLAS HITS files (LArHitContainer_p2, TileHitVector_p1), filled by the Athena
// converters, in the tree CollectionTree, one entry per event, with one branch per collection named
// as in the ATLAS files (LArHitContainer_p2_LArHitEMB). The branches are split into one sub-branch
// per member, so that uproot reads them without ROOT; ROOT reads them by the same names
// (docs/reproduce.md, D27 to D30). When the simulation reads an EVNT file, each entry also holds
// the truth record, in McEventCollection_p6 as in the ATLAS files
// (McEventCollection_p6_TruthEvent), and the event information, one branch per field of
// xAOD::EventInfo (EventInfo_runNumber).
#ifndef LORENTZET_IO_HITSFILE_H
#define LORENTZET_IO_HITSFILE_H

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "GaudiKernel/MsgStream.h"
#include "LArSimEvent/LArHitContainer.h"
#include "LArSimEventTPCnv/LArHitContainerCnv_p2.h"
#include "LArSimEventTPCnv/LArHitContainer_p2.h"
#include "TileSimEvent/TileHitVector.h"
#include "TileSimEventTPCnv/TileHitVectorCnv_p1.h"
#include "TileSimEventTPCnv/TileHitVector_p1.h"
#include "GeneratorObjects/McEventCollection.h"
#include "GeneratorObjectsTPCnv/McEventCollectionCnv_p6.h"
#include "GeneratorObjectsTPCnv/McEventCollection_p6.h"
#include "lorentzet/io/EvntFile.h"

class TFile;
class TTree;

namespace lorentzet::io {

// The LAr collections, in the order of their branches in the HITS file of the reference.
inline constexpr std::array<const char *, 4> larCollections = {"LArHitEMB", "LArHitEMEC",
                                                               "LArHitFCAL", "LArHitHEC"};
inline constexpr const char *tileCollection = "TileHitVec";
inline constexpr const char *treeName = "CollectionTree";
inline constexpr const char *truthCollection = "TruthEvent";

// Throws if writing to `output`, which replaces what is there, would destroy the file `input` or
// something that is not a file. Either may be empty, for none.
void checkOutput(const std::string &output, const std::string &input);

// Writes the hits file. The LAr tables (athena::loadLArTables) must be loaded first: the LAr
// converter numbers the cells with CaloCell_ID.
class HitsFileWriter {
  public:
    // With withInput, the file holds the truth record and the event information of each event.
    explicit HitsFileWriter(const std::string &path, bool withInput = false);
    ~HitsFileWriter();
    HitsFileWriter(const HitsFileWriter &) = delete;
    HitsFileWriter &operator=(const HitsFileWriter &) = delete;
    HitsFileWriter(HitsFileWriter &&) = delete;
    HitsFileWriter &operator=(HitsFileWriter &&) = delete;

    // Writes one event; the LAr containers come in the order of larCollections.
    void write(const std::array<const LArHitContainer *, 4> &lar, const TileHitVector &tile);

    // Writes one event with its truth record and event information (a writer made withInput).
    void write(const std::array<const LArHitContainer *, 4> &lar, const TileHitVector &tile,
               const McEventCollection &truth, const EventInfo &info);

    // Writes the tree and closes the file; the destructor does it if it was not done.
    void close();

  private:
    std::unique_ptr<TFile> m_file;
    TTree *m_tree = nullptr;
    std::array<std::unique_ptr<LArHitContainer_p2>, 4> m_lar;
    std::array<LArHitContainer_p2 *, 4> m_larAddresses{};
    std::unique_ptr<TileHitVector_p1> m_tile;
    TileHitVector_p1 *m_tileAddress = nullptr;
    bool m_withInput;
    std::unique_ptr<McEventCollection_p6> m_truth;
    McEventCollection_p6 *m_truthAddress = nullptr;
    EventInfo m_info;
    LArHitContainerCnv_p2 m_larCnv;
    TileHitVectorCnv_p1 m_tileCnv;
    McEventCollectionCnv_p6 m_truthCnv;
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

    // Whether the file holds the truth record and the event information.
    bool hasInput() const {
        return m_truth != nullptr;
    }

    // The truth record and event information of the event read last (a file that hasInput).
    void readInput(McEventCollection &truth, EventInfo &info);

  private:
    std::unique_ptr<TFile> m_file;
    TTree *m_tree = nullptr;
    std::array<LArHitContainer_p2 *, 4> m_lar{};
    TileHitVector_p1 *m_tile = nullptr;
    McEventCollection_p6 *m_truth = nullptr;
    EventInfo m_info;
    std::vector<float> *m_weights = nullptr;
    LArHitContainerCnv_p2 m_larCnv;
    TileHitVectorCnv_p1 m_tileCnv;
    McEventCollectionCnv_p6 m_truthCnv;
    MsgStream m_log;
};

} // namespace lorentzet::io

#endif
