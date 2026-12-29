// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. TileHit uses the cabling only in functions
// that map a hit to readout channels and trigger towers, which the simulation does not call;
// outside Athena those functions throw.
#ifndef LORENTZET_COMPAT_TILECABLINGSERVICE_H
#define LORENTZET_COMPAT_TILECABLINGSERVICE_H

#include <stdexcept>

#include "CaloIdentifier/TileID.h"
#include "Identifier/HWIdentifier.h"
#include "Identifier/Identifier.h"

class TileCablingService {
  public:
    static const TileCablingService *getInstance() {
        static const TileCablingService service;
        return &service;
    }
    HWIdentifier s2h_channel_id(const Identifier & /*id*/) const {
        throw std::logic_error("TileCablingService is not available outside Athena");
    }
    Identifier pmt2tt_id(const Identifier & /*id*/) const {
        throw std::logic_error("TileCablingService is not available outside Athena");
    }
    Identifier pmt2mt_id(const Identifier & /*id*/) const {
        throw std::logic_error("TileCablingService is not available outside Athena");
    }
    int frag(const Identifier & /*id*/) const {
        throw std::logic_error("TileCablingService is not available outside Athena");
    }
    const TileID *getTileID() const {
        return TileID::instance();
    }
};

#endif
