// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name: lorentzet simulates with one thread.
#ifndef LORENTZET_COMPAT_CONCURRENCYFLAGS_H
#define LORENTZET_COMPAT_CONCURRENCYFLAGS_H

#include <cstddef>

namespace Gaudi::Concurrency {
class ConcurrencyFlags {
  public:
    static std::size_t numThreads() {
        return 1;
    }
};
} // namespace Gaudi::Concurrency

#endif
