// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The position and size of the FCAL modules in the Geant4 world. The frozen showers of the
// reference read them from FCALDetectorManager of Athena (FCALFastSimDedicatedSD): the absolute
// transform of the absorber of each module and its tube. lorentzet reads them from the Geant4
// volumes, which it builds from the same GeoModel tree with the same LAr alignment
// (docs/reproduce.md, D54); scripts/test_geometry.sh compares them with the values of Athena
// (tests/reference/fcal_modules.txt).
#ifndef LORENTZET_GEOMETRY_FCALMODULES_H
#define LORENTZET_GEOMETRY_FCALMODULES_H

#include <vector>

#include "CLHEP/Geometry/Transform3D.h"

class G4VPhysicalVolume;

namespace lorentzet::geometry {

struct FcalModule {
    int module;                     // 1, 2 or 3
    int endcap;                     // 0 at negative z and 1 at positive z, as FCALModule::Endcap
    HepGeom::Transform3D transform; // from the frame of the module to the global frame
    double rMin;
    double rMax;
    double zHalfLength;
};

// The six modules, ordered by endcap and module; throws std::runtime_error unless each is found
// exactly once.
std::vector<FcalModule> findFcalModules(const G4VPhysicalVolume &world);

} // namespace lorentzet::geometry

#endif
