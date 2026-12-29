// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. A conditions handle of Athena reads the
// conditions object of the current event from the conditions store; lorentzet has one value per
// job for each conditions type, which SG::CondData<T>::get returns.
#ifndef LORENTZET_COMPAT_READCONDHANDLE_H
#define LORENTZET_COMPAT_READCONDHANDLE_H

#include <string>

#include "AthenaBaseComps/AthService.h"
#include "GaudiKernel/EventContext.h"

namespace SG {
template <typename T> struct CondData;

template <typename T> class ReadCondHandleKey {
  public:
    template <typename Owner>
    ReadCondHandleKey(Owner * /*owner*/, const std::string & /*property*/,
                      const std::string & /*key*/, const std::string & /*doc*/ = "") {}
    StatusCode initialize() const {
        return StatusCode::SUCCESS;
    }
};

template <typename T> class ReadCondHandle {
  public:
    ReadCondHandle(const ReadCondHandleKey<T> & /*key*/, const EventContext & /*ctx*/) {}
    const T *operator->() const {
        return &CondData<T>::get();
    }
    const T &operator*() const {
        return CondData<T>::get();
    }
};
} // namespace SG

#endif
