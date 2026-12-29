// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the PMT identifiers of TileID, as
// scripts/export_tile_lookup.sh exported them from Athena for every Tile PMT.
#ifndef LORENTZET_COMPAT_TILEID_H
#define LORENTZET_COMPAT_TILEID_H

#include <string>

#include "Identifier/Identifier.h"

class TileID {
  public:
    static const TileID *instance();

    // The identifier of TileID::pmt_id for these fields, or an invalid identifier when Athena has
    // no such PMT.
    Identifier pmt_id(int section, int side, int module, int tower, int sample, int pmt) const;

    std::string to_string(const Identifier &id, int level = 0) const;
};

#endif
