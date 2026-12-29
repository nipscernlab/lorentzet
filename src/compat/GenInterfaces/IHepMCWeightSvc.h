// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. In Athena the service keeps the names of the
// generator weights in the metadata of the file, once per file, and the converters of the generator
// events read and write them through it. lorentzet writes no file metadata, so the service keeps
// the names in memory: those that a converter sets are those that the next conversion reads. A
// service handle to HepMCWeightSvc reaches it through instance().
#ifndef LORENTZET_COMPAT_IHEPMCWEIGHTSVC_H
#define LORENTZET_COMPAT_IHEPMCWEIGHTSVC_H

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "AthenaBaseComps/AthService.h"
#include "GaudiKernel/ThreadLocalContext.h"

class IHepMCWeightSvc {
  public:
    using WeightMap = std::map<std::string, std::size_t>;

    IHepMCWeightSvc() = default;
    virtual ~IHepMCWeightSvc() = default;
    IHepMCWeightSvc(const IHepMCWeightSvc &) = delete;
    IHepMCWeightSvc &operator=(const IHepMCWeightSvc &) = delete;
    IHepMCWeightSvc(IHepMCWeightSvc &&) = delete;
    IHepMCWeightSvc &operator=(IHepMCWeightSvc &&) = delete;

    virtual StatusCode setWeightNames(const WeightMap &weightNames,
                                      const EventContext &ctx = Gaudi::Hive::currentContext()) = 0;
    virtual WeightMap weightNames(const EventContext &ctx = Gaudi::Hive::currentContext()) = 0;
    virtual std::vector<std::string>
    weightNameVec(const EventContext &ctx = Gaudi::Hive::currentContext()) = 0;

    static const IHepMCWeightSvc *instance();
};

// The in-memory service.
class HepMCWeightNames : public IHepMCWeightSvc {
  public:
    StatusCode
    setWeightNames(const WeightMap &weightNames,
                   const EventContext & /*ctx*/ = Gaudi::Hive::currentContext()) override {
        m_names = weightNames;
        return StatusCode::SUCCESS;
    }
    WeightMap weightNames(const EventContext & /*ctx*/ = Gaudi::Hive::currentContext()) override {
        return m_names;
    }
    std::vector<std::string>
    weightNameVec(const EventContext & /*ctx*/ = Gaudi::Hive::currentContext()) override {
        std::vector<std::string> names(m_names.size());
        for (const auto &[name, index] : m_names) {
            if (index < names.size()) {
                names[index] = name;
            }
        }
        return names;
    }

  private:
    WeightMap m_names;
};

inline const IHepMCWeightSvc *IHepMCWeightSvc::instance() {
    static HepMCWeightNames service;
    return &service;
}

#endif
