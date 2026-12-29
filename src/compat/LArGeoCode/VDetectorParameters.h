// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the LAr detector parameters, which Athena
// fills from the geometry database (LArGeo::RAL) and the EMB calculators read. lorentzet serves
// the values that scripts/export_lar_tables.sh read from that instance in the reference.
#ifndef LORENTZET_COMPAT_VDETECTORPARAMETERS_H
#define LORENTZET_COMPAT_VDETECTORPARAMETERS_H

#include <climits>
#include <string_view>

namespace LArGeo {

class VDetectorParameters {
  public:
    static const VDetectorParameters *GetInstance();
    // The value of a parameter; one that was not exported is an error.
    double GetValue(std::string_view name, int i0 = INT_MIN, int i1 = INT_MIN, int i2 = INT_MIN,
                    int i3 = INT_MIN, int i4 = INT_MIN) const;
};

} // namespace LArGeo

#endif
