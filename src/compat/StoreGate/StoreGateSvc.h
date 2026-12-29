// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the detector store, from which the
// calculators retrieve their identifier helpers, detector managers and maps. It returns the object
// that lorentzet declared for that type and key (lorentzet::athena::declareService, with an empty
// name when the caller gives no key), or the lorentzet replacement of that type; a type that
// lorentzet does not provide, such as the LAr high voltage managers that the reference does not
// use, is not found.
#ifndef LORENTZET_COMPAT_STOREGATESVC_H
#define LORENTZET_COMPAT_STOREGATESVC_H

#include <string>

#include "AthenaBaseComps/AthService.h"

class StoreGateSvc {
  public:
    static StoreGateSvc *instance() {
        static StoreGateSvc store;
        return &store;
    }

    template <typename T> StatusCode retrieve(const T *&object) const {
        object = lorentzet::athena::findService<T>("");
        return object != nullptr ? StatusCode::SUCCESS : StatusCode::FAILURE;
    }
    template <typename T> StatusCode retrieve(T *&object) const {
        object = lorentzet::athena::findService<T>("");
        return object != nullptr ? StatusCode::SUCCESS : StatusCode::FAILURE;
    }
    // The object recorded under a key, as the hits converters retrieve CaloCell_ID.
    template <typename T> StatusCode retrieve(const T *&object, const std::string &key) const {
        object = lorentzet::athena::findService<T>(key);
        return object != nullptr ? StatusCode::SUCCESS : StatusCode::FAILURE;
    }
};

#endif
