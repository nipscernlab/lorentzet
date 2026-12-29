// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the LAr identifier helpers that the LAr
// sensitive detector takes from the detector store.
#ifndef LORENTZET_COMPAT_CALOIDMANAGER_H
#define LORENTZET_COMPAT_CALOIDMANAGER_H

#include "CaloIdentifier/LArEM_ID.h"
#include "CaloIdentifier/LArFCAL_ID.h"
#include "CaloIdentifier/LArHEC_ID.h"

class CaloIdManager {
  public:
    static const CaloIdManager *instance() {
        static const CaloIdManager manager;
        return &manager;
    }
    const LArEM_ID *getEM_ID() const {
        return &m_em;
    }
    const LArHEC_ID *getHEC_ID() const {
        return &m_hec;
    }
    const LArFCAL_ID *getFCAL_ID() const {
        return &m_fcal;
    }

  private:
    LArEM_ID m_em;
    LArHEC_ID m_hec;
    LArFCAL_ID m_fcal;
};

#endif
