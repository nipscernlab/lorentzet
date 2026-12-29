// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name: the service locator returns the services
// that lorentzet makes (GaudiKernel/SmartIF.h).
#ifndef LORENTZET_COMPAT_ISVCLOCATOR_H
#define LORENTZET_COMPAT_ISVCLOCATOR_H

#include <string>

#include "GaudiKernel/SmartIF.h"

class ISvcLocator {
  public:
    lorentzet::athena::ServiceName service(const std::string &name) const {
        return {name};
    }
    // The service of that name and interface, as lorentzet declared it, or null.
    template <typename T> T *service(const std::string &name) const {
        return lorentzet::athena::findService<T>(name);
    }
};

// The service locator of the process, which Gaudi declares with ISvcLocator.
namespace Gaudi {
inline ISvcLocator *svcLocator() {
    static ISvcLocator locator;
    return &locator;
}
} // namespace Gaudi

#endif
