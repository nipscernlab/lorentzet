// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the hash of the calorimeter cells that the
// LAr hits files store, for the LAr cells of the tables of scripts/export_lar_tables.sh
// (lorentzet/athena/LArTables.h). As in Athena, an identifier that is not a cell of the tables has
// an invalid hash and a hash beyond the cells an invalid identifier.
#ifndef LORENTZET_COMPAT_CALOCELL_ID_H
#define LORENTZET_COMPAT_CALOCELL_ID_H

#include "Identifier/Identifier.h"
#include "Identifier/IdentifierHash.h"

class CaloCell_ID {
  public:
    IdentifierHash calo_cell_hash(Identifier cellId) const;
    Identifier cell_id(IdentifierHash caloHash) const;
};

#endif
