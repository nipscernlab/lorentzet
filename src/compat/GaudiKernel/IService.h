// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name. ITileCalculator derives from IService so that
// Athena can manage it as a service; lorentzet owns the calculator directly, so the base is empty.
#ifndef LORENTZET_COMPAT_ISERVICE_H
#define LORENTZET_COMPAT_ISERVICE_H

// The Gaudi header brings <memory> with it, and ITileCalculator relies on that.
#include <memory>

class IService {
  public:
    virtual ~IService() = default;
};

#define DeclareInterfaceID(name, major, minor) static_assert(true, "")

#endif
