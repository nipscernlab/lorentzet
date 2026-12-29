// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/geometry/AtlasGeometry.h"

#include <filesystem>
#include <stdexcept>

#include "GeoModelDBManager/GMDBManager.h"
#include "GeoModelRead/ReadGeoModel.h"

#include "lorentzet/athena/EmecDataStore.h"
#include "lorentzet/geometry/AtlasRegions.h"
#include "lorentzet/geometry/AtlasWorld.h"
#include "lorentzet/geometry/LArAlignment.h"

namespace lorentzet::geometry {

GeometryInputs GeometryInputs::inDirectory(const std::string &directory) {
    const std::filesystem::path base(directory);
    return {
        (base / "geometry-ATLAS-P2-RUN4-05-00-00-sim.db").string(),
        (base / "lar_alignment.txt").string(),
        (base / "emec_data.txt").string(),
    };
}

AtlasGeometry::AtlasGeometry(const GeometryInputs &inputs) {
    if (!std::filesystem::exists(inputs.database)) {
        throw std::runtime_error("geometry database " + inputs.database +
                                 " not found (run scripts/dump_geometry.sh)");
    }
    athena::loadEmecData(inputs.emecData);
    m_database = std::make_shared<GMDBManager>(inputs.database);
    if (!m_database->checkIsDBOpen()) {
        throw std::runtime_error("cannot open the geometry database " + inputs.database);
    }
    GeoModelIO::ReadGeoModel reader(m_database);
    m_world = reader.buildGeoModel();
    if (!m_world) {
        throw std::runtime_error("the geometry database " + inputs.database + " has no world");
    }
    m_alignedKeys = applyLArAlignment(m_world, readLArAlignment(inputs.larAlignment));
}

G4VPhysicalVolume *AtlasGeometry::buildWorld() {
    G4VPhysicalVolume *world = buildAtlasWorld(m_world);
    m_regionVolumes = createRegions();
    setVoxelDensities();
    return world;
}

} // namespace lorentzet::geometry
