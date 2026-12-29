// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. The LAr calculators retrieve it only for the
// high voltage of the conditions database, which the reference does not use, so the detector
// store does not find it (LArHV/HighVoltageStubs.h).
#ifndef LORENTZET_COMPAT_LARDETECTORMANAGER_H
#define LORENTZET_COMPAT_LARDETECTORMANAGER_H

#include "LArReadoutGeometry/FCALDetectorManager.h"
#include "LArReadoutGeometry/HECDetectorManager.h"

class LArDetectorManager {
  public:
    const HECDetectorManager *getHecManager() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const FCALDetectorManager *getFcalManager() const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

#endif
