// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the geometry database. lorentzet serves the
// rows of the tables that the LAr calculators read, as scripts/export_lar_tables.sh exported them
// from the reference with the keys those calculators use.
#ifndef LORENTZET_COMPAT_IRDBACCESSSVC_H
#define LORENTZET_COMPAT_IRDBACCESSSVC_H

#include <string>

#include "RDBAccessSvc/IRDBRecordset.h"

class IRDBAccessSvc {
  public:
    static IRDBAccessSvc *instance() {
        static IRDBAccessSvc service;
        return &service;
    }
    // The rows of the table. The tag and node are those of the export, so they do not select
    // anything here; a table that was not exported is empty, as an unknown table is in Athena.
    IRDBRecordset_ptr getRecordsetPtr(const std::string &table, const std::string &tag,
                                      const std::string &node = "") const;
};

#endif
