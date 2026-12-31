// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the base of the Athena tools, which outside
// Athena are plain objects made by lorentzet, with their properties configured as for the services
// (AthenaBaseComps/AthService.h). The name is the full name of the tool in the Athena job, which
// seeds its random numbers.
#ifndef LORENTZET_COMPAT_ATHALGTOOL_H
#define LORENTZET_COMPAT_ATHALGTOOL_H

#include <string>

#include "AthenaBaseComps/AthService.h"
#include "GaudiKernel/IAlgTool.h"
#include "StoreGate/StoreGateSvc.h"

class AthAlgTool : public AthMessaging, virtual public IAlgTool {
  public:
    AthAlgTool(const std::string & /*type*/, const std::string &name, const IInterface * /*parent*/)
        : AthMessaging(name), m_name(name) {}
    virtual StatusCode initialize() {
        return StatusCode::SUCCESS;
    }
    virtual StatusCode finalize() {
        return StatusCode::SUCCESS;
    }
    const std::string &name() const override {
        return m_name;
    }
    // The detector store (StoreGate/StoreGateSvc.h).
    static StoreGateSvc *detStore() {
        return StoreGateSvc::instance();
    }
    template <typename T>
    void declareProperty(const std::string &property, T &member, const std::string & /*doc*/ = "") {
        lorentzet::athena::declareConfigured(property, member);
        lorentzet::athena::recordProperty(this, property, member);
    }

  private:
    std::string m_name;
};

#endif
