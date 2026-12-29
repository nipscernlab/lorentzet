// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the cell identifiers of the EM calorimeter,
// as scripts/export_lar_tables.sh exported them from LArEM_ID (lorentzet/athena/LArTables.h). A
// set of fields that is not a cell throws LArID_Exception.
#ifndef LORENTZET_COMPAT_LAREM_ID_H
#define LORENTZET_COMPAT_LAREM_ID_H

#include "CaloIdentifier/LArID_Exception.h"
#include "Identifier/Identifier.h"

class LArEM_ID {
  public:
    Identifier channel_id(int barrel_ec, int sampling, int region, int eta, int phi) const;
};

#endif
