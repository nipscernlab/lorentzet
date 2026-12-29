// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the service that names the geometry
// database. The reference reads the LAr tables from the database (no SQLite geometry reader), and
// lorentzet serves the rows it exported from it (RDBAccessSvc/IRDBAccessSvc.h).
#ifndef LORENTZET_COMPAT_IGEODBTAGSVC_H
#define LORENTZET_COMPAT_IGEODBTAGSVC_H

#include <string>

class IGeoDbTagSvc {
  public:
    static IGeoDbTagSvc *instance() {
        static IGeoDbTagSvc service;
        return &service;
    }
    std::string getParamSvcName() const {
        return "RDBAccessSvc";
    }
    const void *getSqliteReader() const {
        return nullptr;
    }
};

#endif
