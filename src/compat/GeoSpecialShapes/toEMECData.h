// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the EMEC parameters that toEMECData reads
// from the geometry database are those that scripts/export_emec_data.sh exported with it
// (lorentzet/athena/EmecDataStore.h).
#ifndef LORENTZET_COMPAT_TOEMECDATA_H
#define LORENTZET_COMPAT_TOEMECDATA_H

#include "GeoSpecialShapes/EMECData.h"
#include "lorentzet/athena/EmecDataStore.h"

class IRDBAccessSvc;
class DecodeVersionKey;

inline EMECData toEMECData(IRDBAccessSvc * /*access*/, const DecodeVersionKey & /*key*/) {
    return lorentzet::athena::emecData();
}

#endif
