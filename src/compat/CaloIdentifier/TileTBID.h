// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. TileTBID numbers the test beam scintillators;
// the Tile calculator uses it only in test beam mode, which the reference does not use.
#ifndef LORENTZET_COMPAT_TILETBID_H
#define LORENTZET_COMPAT_TILETBID_H

#include "Identifier/Identifier.h"

class TileTBID {
  public:
    static const TileTBID *instance() {
        static const TileTBID helper;
        return &helper;
    }
    Identifier channel_id(int /*type*/, int /*module*/, int /*channel*/) const {
        return {};
    }
};

#endif
