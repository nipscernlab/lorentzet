// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The Geant4 world of the reference simulation, built as Athena 25.0.62 builds it for Run 4.
//
// Athena does not convert the GeoModel world as a whole. G4AtlasDetectorConstructionTool builds the
// Atlas envelope, the MUONQ02, ITK and CALO envelopes inside it, and each detector inside its
// envelope from the tree tops of its GeoModel manager (G4GeometryToolConfig.py, GeoDetectorTool,
// Geo2G4Builder). While a detector is built, every new Geant4 logical volume gets its name as a
// prefix (LVNotifier of G4AtlasServices), so that the regions and the sensitive detectors find
// their volumes by names such as LArMgr::LAr::EMB::STAC; the physical volumes keep the names the
// builder gives them, as PVNotifier is not active. This file reproduces that structure.
#ifndef LORENTZET_GEOMETRY_ATLASWORLD_H
#define LORENTZET_GEOMETRY_ATLASWORLD_H

#include "GeoModelKernel/GeoVPhysVol.h"

class G4VPhysicalVolume;

namespace lorentzet::geometry {

// Builds the world from the aligned GeoModel world of the geometry database, whose children are the
// tree tops of the detectors, each under the name tag of its detector. Geant4 owns the volumes.
// Throws std::runtime_error if a tree top that the reference builds is missing.
G4VPhysicalVolume *buildAtlasWorld(const PVConstLink &geoWorld);

} // namespace lorentzet::geometry

#endif
