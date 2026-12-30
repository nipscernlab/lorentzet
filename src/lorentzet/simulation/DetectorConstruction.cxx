// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/DetectorConstruction.h"

#include <cstddef>
#include <iostream>
#include <string>

#include "lorentzet/geometry/AtlasGeometry.h"
#include "lorentzet/simulation/FastSimulation.h"
#include "lorentzet/simulation/LArHitsCollector.h"
#include "lorentzet/simulation/MagneticField.h"
#include "lorentzet/simulation/TileHitsCollector.h"

namespace lorentzet::simulation {

G4VPhysicalVolume *DetectorConstruction::Construct() {
    return m_geometry.buildWorld();
}

void DetectorConstruction::ConstructSDandField() {
    const auto volumes = m_lar.attach();
    for (std::size_t i = 0; i < volumes.size(); ++i) {
        std::cout << LArHitsCollector::collectionNames.at(i) << " sensitive detectors attached to "
                  << volumes.at(i) << " logical volumes\n";
    }
    std::cout << "Tile sensitive detector attached to " << m_tile.attach() << " logical volumes\n";
    // G4AtlasDetectorConstructionTool makes the fast simulation models after the sensitive
    // detectors and before the field managers.
    for (const std::string &model : m_fastSimulation.attach()) {
        std::cout << "Fast simulation model " << model << " made\n";
    }
    m_field.attach();
}

} // namespace lorentzet::simulation
