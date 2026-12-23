// Replacement for the Athena header of the same name: the detector store, from which the Tile
// calculator retrieves its identifier helpers; each helper type gives its lorentzet replacement
// through T::instance().
#ifndef LORENTZET_COMPAT_STOREGATESVC_H
#define LORENTZET_COMPAT_STOREGATESVC_H

#include "AthenaBaseComps/AthService.h"

class StoreGateSvc {
  public:
    static StoreGateSvc *instance() {
        static StoreGateSvc store;
        return &store;
    }

    template <typename T> StatusCode retrieve(const T *&helper) const {
        helper = T::instance();
        return helper != nullptr ? StatusCode::SUCCESS : StatusCode::FAILURE;
    }
};

#endif
