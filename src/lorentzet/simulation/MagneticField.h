// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The magnetic field of the reference: the field service that reads the ATLAS field map and the
// field managers that give it to Geant4, as the configuration of the reference makes them
// (StandardFieldSvcCfg and ATLAS_FieldMgrListCfg).
#ifndef LORENTZET_SIMULATION_MAGNETICFIELD_H
#define LORENTZET_SIMULATION_MAGNETICFIELD_H

#include <memory>

class StandardFieldSvc;

namespace lorentzet::simulation {

class MagneticField {
  public:
    // Reads the field map of the reference, before the geometry is built.
    MagneticField();
    ~MagneticField();
    MagneticField(const MagneticField &) = delete;
    MagneticField &operator=(const MagneticField &) = delete;

    // Gives the field managers of the reference to Geant4, once the geometry and the sensitive
    // detectors exist, as G4AtlasDetectorConstructionTool does in ConstructSDandField.
    void attach() const;

  private:
    // The field cache of each Geant4 field reads the map that this service holds.
    std::unique_ptr<StandardFieldSvc> m_service;
};

} // namespace lorentzet::simulation

#endif
