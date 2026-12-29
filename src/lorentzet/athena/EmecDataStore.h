// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The EMECData of the reference geometry, for the Athena code in third_party/athena.
//
// Athena fills EMECData with toEMECData() from the ATLAS geometry database when it builds the EMEC
// wheels (Geo2G4SolidFactory). lorentzet reads the same values from the table that
// scripts/export_emec_data.sh writes with that function, so the wheels are built from identical
// parameters without a database connection.
#ifndef LORENTZET_ATHENA_EMECDATASTORE_H
#define LORENTZET_ATHENA_EMECDATASTORE_H

#include <string>

#include "GeoSpecialShapes/EMECData.h"

namespace lorentzet::athena {

// Reads the table; throws std::runtime_error if the file is missing, a line is malformed or a
// field is unknown.
void loadEmecData(const std::string &path);

// The loaded data; throws std::runtime_error if loadEmecData() has not succeeded.
const EMECData &emecData();

} // namespace lorentzet::athena

#endif
