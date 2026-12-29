// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/MagneticField.h"

#include <stdexcept>
#include <string>
#include <vector>

#include "AthenaBaseComps/AthService.h"
#include "G4AtlasTools/DetectorFieldManagerTool.h"
#include "G4AtlasTools/GlobalFieldManagerTool.h"
#include "StandardFieldSvc.h"

namespace lorentzet::simulation {

namespace {

// The name of the field service in the reference job.
constexpr const char *serviceName = "StandardField";

// The stepper of the reference (Sim.G4Stepper).
constexpr const char *stepper = "AtlasRK4";

void check(const StatusCode &status, const std::string &what) {
    if (status.isFailure()) {
        throw std::runtime_error(what + " failed");
    }
}

// A field manager of a detector, with the values of G4FieldConfig.py.
struct DetectorFieldManager {
    std::string name;
    std::vector<std::string> logicalVolumes;
    std::vector<std::string> physicalVolumes;
    double deltaIntersection;
    double deltaOneStep;
    double maximumEpsilonStep;
    double minimumEpsilonStep;
    bool muonOnlyField;
};

// The field managers of the detectors of the reference, in the order of ATLAS_FieldMgrListCfg:
// BeamPipeFieldManagerToolCfg, ITkFieldManagerToolCfg, MuonsOnlyInCaloFieldManagerToolCfg (with
// Sim.MuonFieldOnlyInCalo) and MuonFieldManagerToolCfg.
const std::vector<DetectorFieldManager> &detectorFieldManagers() {
    static const std::vector<DetectorFieldManager> managers = {
        {"BeamPipeFieldManager",
         {"BeamPipe::BeamPipe"},
         {},
         0.00001,
         0.0001,
         0.001,
         0.00001,
         false},
        {"ITkFieldManager", {"ITK::ITK"}, {}, 0.00001, 0.0001, 0.001, 0.00001, false},
        {"MuonsOnlyInCaloFieldManager",
         {},
         {"LArBarrel"},
         0.00000002,
         0.000001,
         0.000001,
         0.0000009,
         true},
        {"MuonFieldManager",
         {"MUONQ02::MUONQ02"},
         {},
         0.00000002,
         0.000001,
         0.000001,
         0.0000009,
         false}};
    return managers;
}

} // namespace

MagneticField::MagneticField() {
    // StandardFieldSvcCfg keeps the defaults of the service: the map bfieldmap_7730_20400_14m.root,
    // found through DATAPATH, at the nominal currents of 7730 A and 20400 A.
    m_service = std::make_unique<StandardFieldSvc>(serviceName, nullptr);
    athena::clearConfiguration();
    check(m_service->initialize(), std::string(serviceName) + " initialisation");
    athena::declareService<IG4FieldSvc>(serviceName, m_service.get());
}

MagneticField::~MagneticField() = default;

void MagneticField::attach() const {
    // The global field manager: TightMuonsATLASFieldManagerToolCfg, with Sim.TightMuonStepping.
    athena::configure("IntegratorStepper", std::string(stepper));
    athena::configure("FieldSvc", std::string(serviceName));
    athena::configure("UseTightMuonStepping", true);
    GlobalFieldManagerTool global("GlobalFieldManagerTool", "TightMuonsATLASFieldManager", nullptr);
    athena::clearConfiguration();
    check(global.initialize(), "TightMuonsATLASFieldManager initialisation");
    check(global.initializeField(), "TightMuonsATLASFieldManager field");

    for (const auto &manager : detectorFieldManagers()) {
        athena::configure("IntegratorStepper", std::string(stepper));
        athena::configure("FieldSvc", std::string(serviceName));
        athena::configure("LogicalVolumes", manager.logicalVolumes);
        athena::configure("PhysicalVolumes", manager.physicalVolumes);
        athena::configure("DeltaIntersection", manager.deltaIntersection);
        athena::configure("DeltaOneStep", manager.deltaOneStep);
        athena::configure("MaximumEpsilonStep", manager.maximumEpsilonStep);
        athena::configure("MinimumEpsilonStep", manager.minimumEpsilonStep);
        athena::configure("MuonOnlyField", manager.muonOnlyField);
        DetectorFieldManagerTool tool("DetectorFieldManagerTool", manager.name, nullptr);
        athena::clearConfiguration();
        check(tool.initialize(), manager.name + " initialisation");
        check(tool.initializeField(), manager.name + " field");
    }
}

} // namespace lorentzet::simulation
