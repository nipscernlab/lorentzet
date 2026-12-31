// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The ATLAS geometry of the reference simulation, built in Geant4 as Athena builds it.
//
// The GeoModel tree comes from the database that scripts/dump_geometry.sh writes; the LAr alignment
// and the EMEC wheel parameters come from the tables of scripts/export_lar_alignment.sh and
// scripts/export_emec_data.sh. The world is built as the Athena simulation builds it
// (AtlasWorld.h), with ExtParameterisedVolumeBuilder of Geo2G4, in third_party/athena.
#ifndef LORENTZET_GEOMETRY_ATLASGEOMETRY_H
#define LORENTZET_GEOMETRY_ATLASGEOMETRY_H

#include <map>
#include <memory>
#include <string>

#include "GeoModelKernel/GeoVPhysVol.h"

#include "lorentzet/geometry/LArAlignment.h"

class G4VPhysicalVolume;
class GMDBManager;

namespace lorentzet::geometry {

// The three files that scripts/dump_geometry.sh, scripts/export_lar_alignment.sh and
// scripts/export_emec_data.sh write in inputs/.
struct GeometryInputs {
    std::string database;
    std::string larAlignment;
    std::string emecData;

    static GeometryInputs inDirectory(const std::string &directory);
};

class AtlasGeometry {
  public:
    // Reads the inputs and applies the LAr alignment; throws std::runtime_error on failure.
    explicit AtlasGeometry(const GeometryInputs &inputs);

    // Builds the Geant4 world of the reference from the GeoModel tree, then its physics regions and
    // voxel densities, in the order of G4AtlasDetectorConstruction. Geant4 owns the volumes.
    G4VPhysicalVolume *buildWorld();

    // For each physics region, the number of logical volumes assigned to it by buildWorld().
    const std::map<std::string, int> &regionVolumes() const {
        return m_regionVolumes;
    }

    // What each LAr alignment key received (LArAlignment.h).
    const std::map<std::string, AlignedKey> &alignedKeys() const {
        return m_alignedKeys;
    }

  private:
    std::shared_ptr<GMDBManager> m_database;
    PVConstLink m_world;
    std::map<std::string, AlignedKey> m_alignedKeys;
    std::map<std::string, int> m_regionVolumes;
};

} // namespace lorentzet::geometry

#endif
