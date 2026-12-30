// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The detector construction of Geant4: the world of the reference with its sensitive detectors,
// fast simulation models and magnetic field.
#ifndef LORENTZET_SIMULATION_DETECTORCONSTRUCTION_H
#define LORENTZET_SIMULATION_DETECTORCONSTRUCTION_H

#include "G4VUserDetectorConstruction.hh"

class G4VPhysicalVolume;

namespace lorentzet::geometry {
class AtlasGeometry;
} // namespace lorentzet::geometry

namespace lorentzet::simulation {

class FastSimulation;
class LArHitsCollector;
class MagneticField;
class TileHitsCollector;

class DetectorConstruction : public G4VUserDetectorConstruction {
  public:
    DetectorConstruction(geometry::AtlasGeometry &geometry, LArHitsCollector &lar,
                         TileHitsCollector &tile, FastSimulation &fastSimulation,
                         const MagneticField &field)
        : m_geometry(geometry), m_lar(lar), m_tile(tile), m_fastSimulation(fastSimulation),
          m_field(field) {}

    G4VPhysicalVolume *Construct() override;

    void ConstructSDandField() override;

  private:
    geometry::AtlasGeometry &m_geometry;
    LArHitsCollector &m_lar;
    TileHitsCollector &m_tile;
    FastSimulation &m_fastSimulation;
    const MagneticField &m_field;
};

} // namespace lorentzet::simulation

#endif
