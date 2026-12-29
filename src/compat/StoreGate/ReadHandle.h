// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. The Athena interfaces of the simulation input
// include it for the event store handles of their algorithms; lorentzet passes the events directly.
// The looper killer of the reference reads the EventInfo with a handle only when it is set to flag
// an error in the event (SetError), which the reference does not do; lorentzet has no event store,
// so a handle is never valid.
#ifndef LORENTZET_COMPAT_READHANDLE_H
#define LORENTZET_COMPAT_READHANDLE_H

#include <string>

namespace SG {
template <typename T> class ReadHandle {
  public:
    explicit ReadHandle(const std::string & /*key*/) {}
    static bool isValid() {
        return false;
    }
    const T *operator->() const {
        return nullptr;
    }
};
} // namespace SG

#endif
