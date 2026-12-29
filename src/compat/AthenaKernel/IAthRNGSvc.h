// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name, with the service of AthRNGSvc.cxx (RngComps)
// in Athena 25.0.62: each client stream gets an RNGWrapper of dSFMT engines, the engine type that
// the simulation of the reference uses (EngineType dSFMT). A service handle to AthRNGSvc reaches it
// through instance().
#ifndef LORENTZET_COMPAT_IATHRNGSVC_H
#define LORENTZET_COMPAT_IATHRNGSVC_H

#include <map>
#include <memory>
#include <string>

#include "AthenaKernel/RNGWrapper.h"
#include "AtlasCLHEP_RandomGenerators/dSFMTEngine.h"
#include "GaudiKernel/INamedInterface.h"

class IAthRNGSvc {
  public:
    IAthRNGSvc() = default;
    virtual ~IAthRNGSvc() = default;
    IAthRNGSvc(const IAthRNGSvc &) = delete;
    IAthRNGSvc &operator=(const IAthRNGSvc &) = delete;
    IAthRNGSvc(IAthRNGSvc &&) = delete;
    IAthRNGSvc &operator=(IAthRNGSvc &&) = delete;

    // The stream of a client, made on first use; Athena keys it by the client name and the stream.
    template <typename Client>
    ATHRNG::RNGWrapper *getEngine(const Client *client, const std::string &streamName = "") {
        const std::string key = client->name() + "/" + streamName;
        auto &wrapper = m_wrappers[key];
        if (!wrapper) {
            wrapper =
                std::make_unique<ATHRNG::RNGWrapper>([] { return new CLHEP::dSFMTEngine(); },
                                                     1); // NOLINT(cppcoreguidelines-owning-memory)
        }
        return wrapper.get();
    }

    static const IAthRNGSvc *instance() {
        static IAthRNGSvc service;
        return &service;
    }

  private:
    std::map<std::string, std::unique_ptr<ATHRNG::RNGWrapper>> m_wrappers;
};

#endif
