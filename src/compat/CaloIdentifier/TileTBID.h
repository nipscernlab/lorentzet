// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. The Tile calculator takes from TileTBID the
// identifiers of the special E4' cells, those of a tower above 16. The geometry of the reference
// has none (inputs/tile_lookup.txt), so asking for one is an error.
#ifndef LORENTZET_COMPAT_TILETBID_H
#define LORENTZET_COMPAT_TILETBID_H

#include <stdexcept>

#include "Identifier/Identifier.h"

class TileTBID {
  public:
    static const TileTBID *instance() {
        static const TileTBID helper;
        return &helper;
    }
    Identifier channel_id(int /*type*/, int /*module*/, int /*channel*/) const {
        throw std::runtime_error("TileTBID: the reference has no E4' cell");
    }
};

#endif
