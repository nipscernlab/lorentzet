// The EVNT files of the ATLAS event generation (issue #8): the generator events, in the persistent
// class McEventCollection_p6 that the Athena converter turns into HepMC3 events, and the event
// information of xAOD::EventInfo, read without Athena. The EVNT file holds one entry of the tree
// CollectionTree per event.
#ifndef LORENTZET_IO_EVNTFILE_H
#define LORENTZET_IO_EVNTFILE_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "GaudiKernel/MsgStream.h"
#include "GeneratorObjects/McEventCollection.h"
#include "GeneratorObjectsTPCnv/McEventCollectionCnv_p6.h"
#include "GeneratorObjectsTPCnv/McEventCollection_p6.h"

class TFile;
class TTree;
class TTreeFormula;

namespace lorentzet::io {

// The fields of xAOD::EventInfo that the simulation reads from the EVNT file and writes to the
// HITS file.
struct EventInfo {
    std::uint32_t runNumber = 0;
    std::uint64_t eventNumber = 0;
    std::uint32_t lumiBlock = 0;
    std::uint32_t timeStamp = 0;
    std::uint32_t eventTypeBitmask = 0;
    std::uint32_t mcChannelNumber = 0;
    std::uint64_t mcEventNumber = 0;
    std::vector<float> mcEventWeights;
    float actualInteractionsPerCrossing = 0;
    float averageInteractionsPerCrossing = 0;
};

class EvntFileReader {
  public:
    // Reads the generator events of the collection with that name: GEN_EVENT in an EVNT file,
    // TruthEvent in a HITS file.
    explicit EvntFileReader(const std::string &path, const std::string &collection = "GEN_EVENT");
    ~EvntFileReader();
    EvntFileReader(const EvntFileReader &) = delete;
    EvntFileReader &operator=(const EvntFileReader &) = delete;
    EvntFileReader(EvntFileReader &&) = delete;
    EvntFileReader &operator=(EvntFileReader &&) = delete;

    std::size_t events() const;

    // Reads one event: the generator events into genEvents, which is cleared first, and the event
    // information into info.
    void read(std::size_t event, McEventCollection &genEvents, EventInfo &info);

    // The persistent generator events of the event read last, as the file holds them.
    const McEventCollection_p6 &persistent() const {
        return *m_genEvents;
    }

  private:
    std::unique_ptr<TFile> m_file;
    TTree *m_tree = nullptr;
    McEventCollection_p6 *m_genEvents = nullptr;
    std::vector<std::unique_ptr<TTreeFormula>> m_staticFields;
    std::uint32_t m_mcChannelNumber = 0;
    std::uint64_t m_mcEventNumber = 0;
    std::vector<float> *m_mcEventWeights = nullptr;
    float m_actualMu = 0;
    float m_averageMu = 0;
    McEventCollectionCnv_p6 m_cnv;
    MsgStream m_log;
};

} // namespace lorentzet::io

#endif
