// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. The Tile lookup builder names its sections
// with the TileSections of TileDddbManager; lorentzet loads the lookup from the table that
// scripts/export_tile_lookup.sh writes, so only the section keys are needed.
#ifndef LORENTZET_COMPAT_TILEDDDBMANAGER_H
#define LORENTZET_COMPAT_TILEDDDBMANAGER_H

class TileDddbManager {
  public:
    // The same plain enumeration as in Athena, whose values the lookup keys on.
    enum TileSections { // NOLINT(performance-enum-size)
        TILE_BARREL = 1,
        TILE_EBARREL = 2,
        TILE_PLUG1 = 3,
        TILE_PLUG2 = 4,
        TILE_PLUG3 = 5,
        TILE_PLUG4 = 6
    };
};

#endif
