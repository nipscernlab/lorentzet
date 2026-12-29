// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name: an interface with the name of its component.
#ifndef LORENTZET_COMPAT_INAMEDINTERFACE_H
#define LORENTZET_COMPAT_INAMEDINTERFACE_H

#include <string>

#include "GaudiKernel/IInterface.h"

class INamedInterface : virtual public IInterface {
  public:
    virtual const std::string &name() const = 0;
};

#endif
