// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name: the base of the interfaces of components.
#ifndef LORENTZET_COMPAT_IINTERFACE_H
#define LORENTZET_COMPAT_IINTERFACE_H

#include "GaudiKernel/IService.h"
#include "GaudiKernel/StatusCode.h"

class IInterface {
  public:
    IInterface() = default;
    virtual ~IInterface() = default;
    IInterface(const IInterface &) = default;
    IInterface &operator=(const IInterface &) = default;
    IInterface(IInterface &&) = default;
    IInterface &operator=(IInterface &&) = default;
};

#endif
