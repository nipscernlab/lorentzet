// Replacement for the Athena header of the same name: the detector store, from which the
// calculators retrieve their identifier helpers, detector managers and maps. It returns the object
// that lorentzet declared for that type (lorentzet::athena::declareService with an empty name), or
// the lorentzet replacement of that type; a type that lorentzet does not provide, such as the LAr
// high voltage managers that the reference does not use, is not found.
#ifndef LORENTZET_COMPAT_STOREGATESVC_H
#define LORENTZET_COMPAT_STOREGATESVC_H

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
};

#endif
