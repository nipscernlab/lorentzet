// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The LAr tables of the reference (issue #6), as scripts/export_lar_tables.sh writes them: the cell
// identifiers of LArEM_ID, LArHEC_ID and LArFCAL_ID (lar_cells.txt), and the LAr detector
// parameters, the HEC longitudinal blocks, the FCAL tube map and the rows of the geometry database
// that the LAr calculators read (lar_geometry.txt). Loading them provides the lorentzet
// replacements of those Athena services: the LAr identifier helpers, LArGeo::VDetectorParameters,
// the HECDetectorManager and the FCAL_ChannelMap of the detector store, the CaloCell_ID hash of the
// LAr cells, IRDBAccessSvc and DecodeVersionKey for the LAr.
#ifndef LORENTZET_ATHENA_LARTABLES_H
#define LORENTZET_ATHENA_LARTABLES_H

#include <cstdint>
#include <string>

namespace lorentzet::athena {

void loadLArTables(const std::string &cellsPath, const std::string &geometryPath);

// How many times a LAr identifier helper was asked for fields that make no cell of the table. The
// helpers of the reference run without checks (the export records do_checks = 0), so a count above
// zero is a difference from the reference to look at.
std::uint64_t larIdentifierMisses();

} // namespace lorentzet::athena

#endif
