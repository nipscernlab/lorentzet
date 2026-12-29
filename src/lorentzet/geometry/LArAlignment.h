// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The LAr alignment of the reference simulation, applied to the GeoModel tree.
//
// Athena records each alignable transform of the LAr under a key (EMB_POS, LARCRYO_B, ...) when it
// builds the geometry, then LArAlignHelper::applyAlignments() sets, for every key, the delta read
// from /LAR/Align, or clears it when the folder has no entry for the key. A GeoModel database
// keeps no keys and no deltas (GeoModelIO writes the default transform only), so lorentzet finds
// each alignable transform by the volume it places and applies the delta exported by
// scripts/export_lar_alignment.sh, with the same rule.
#ifndef LORENTZET_GEOMETRY_LARALIGNMENT_H
#define LORENTZET_GEOMETRY_LARALIGNMENT_H

#include <map>
#include <string>

#include "GeoModelKernel/GeoDefinitions.h"
#include "GeoModelKernel/GeoVPhysVol.h"

namespace lorentzet::geometry {

// The delta of each key of /LAR/Align, as the exported table gives it.
using AlignmentTable = std::map<std::string, GeoTrf::Transform3D>;

// Reads inputs/lar_alignment.txt; throws std::runtime_error on a missing or malformed file.
AlignmentTable readLArAlignment(const std::string &path);

// Sets the delta of every LAr alignable transform under world from the table, or clears it when the
// table has no entry for its key. Returns, for each key found in the tree, the number of transforms
// it was applied to. Throws std::runtime_error if one transform would receive two different keys.
std::map<std::string, int> applyLArAlignment(const PVConstLink &world, const AlignmentTable &table);

} // namespace lorentzet::geometry

#endif
