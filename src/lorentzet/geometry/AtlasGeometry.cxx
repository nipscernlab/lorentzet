#include "lorentzet/geometry/AtlasGeometry.h"

#include <filesystem>
#include <stdexcept>

#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4ThreeVector.hh"
#include "GeoModelDBManager/GMDBManager.h"
#include "GeoModelRead/ReadGeoModel.h"

#include "ExtParameterisedVolumeBuilder.h"
#include "Geo2G4AssemblyFactory.h"
// The factory keeps its assemblies in unique_ptr, so their class must be complete here.
#include "Geo2G4AssemblyVolume.h"
#include "lorentzet/athena/EmecDataStore.h"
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

G4VPhysicalVolume *AtlasGeometry::buildWorld() const {
    // Athena keeps the assembly factory in its Geo2G4Svc for the whole job. Destroying it frees one
    // Geant4 placement twice (Geo2G4AssemblyVolume destructor, seen as a double free at the end of
    // lorentzet-geometry), so the factory is never destroyed and the end of the process releases
    // it, as for the volumes that Geant4 owns.
    static auto *const assemblyFactory = new Geo2G4AssemblyFactory();
    // Geo2G4Builder of Athena builds each detector with this builder, under this name.
    ExtParameterisedVolumeBuilder builder("Extended_Parameterised_Volume_Builder", assemblyFactory);
    G4LogicalVolume *world = builder.Build(m_world);
    return new G4PVPlacement(nullptr, G4ThreeVector(), world, world->GetName(), nullptr, false, 0);
}

} // namespace lorentzet::geometry
