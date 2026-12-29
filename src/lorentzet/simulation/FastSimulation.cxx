// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/FastSimulation.h"

#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "G4Navigator.hh"
#include "G4TransportationManager.hh"
#include "G4VPhysicsConstructor.hh"
#include "GeoPrimitives/CLHEPtoEigenConverter.h"
#include "LArReadoutGeometry/FCALDetectorManager.h"

#include "DeadMaterialShowerTool.h"
#include "FastSimulationConstructorTool.h"
#include "LArFastShowerTool.h"
#include "LArG4ShowerLibSvc.h"
#include "SimpleFastKillerTool.h"

#include "lorentzet/geometry/FcalModules.h"

namespace lorentzet::simulation {

namespace {

// The properties that the Athena configuration of the reference gives a component.
using Configuration = std::function<void()>;

// Makes a tool with its properties, as the job options of Athena would set them.
template <typename T>
std::unique_ptr<T> makeTool(const std::string &name, const Configuration &configuration) {
    athena::clearConfiguration();
    configuration();
    auto tool = std::make_unique<T>(name, name, nullptr);
    athena::invokeUpdateHandlers();
    athena::clearConfiguration();
    return tool;
}

// The shower libraries of LArG4ShowerLibSvcCfg (LArG4FastSimulation/LArG4FastSimulationConfig.py).
std::vector<std::string> showerLibraries() {
    return {"LArG4ShowerLibData/MC23_v2/LArG4ShowerLib.FCAL1.11.root",
            "LArG4ShowerLibData/MC23_v2/LArG4ShowerLib.FCAL1.22.root",
            "LArG4ShowerLibData/MC23_v2/LArG4ShowerLib.FCAL1.2112.root",
            "LArG4ShowerLibData/MC23_v2/LArG4ShowerLib.FCAL2.11.root",
            "LArG4ShowerLibData/MC23_v2/LArG4ShowerLib.FCAL2.22.root",
            "LArG4ShowerLibData/MC23_v2/LArG4ShowerLib.FCAL2.2112.root"};
}

// The frozen showers of one FCAL module: FCALFastShowerCfg and FCAL2FastShowerCfg of
// LArG4FastSimulationConfig.py. The energies are numbers in the internal unit, MeV, as there; the
// hits go to LArHitFCAL, the collection of the FCAL sensitive detectors, as CollectionMergerCfg
// names it for both (ISF_Algorithms/CollectionMergerConfig.py).
struct FrozenShowers {
    std::string region;
    bool containLow;
    double absLowEta;
    bool containHigh;
    double absHighEta;
    int detectorTag;
    double electronMinimumEnergy;
};

Configuration frozenShowers(const FrozenShowers &showers) {
    return [showers] {
        athena::configure("RegionName", showers.region);
        athena::configure("EFlagToShowerLib", true);
        athena::configure("GFlagToShowerLib", true);
        athena::configure("NeutFlagToShowerLib", true);
        athena::configure("PionFlagToShowerLib", false);
        athena::configure("ContainLow", showers.containLow);
        athena::configure("AbsLowEta", showers.absLowEta);
        athena::configure("ContainHigh", showers.containHigh);
        athena::configure("AbsHighEta", showers.absHighEta);
        athena::configure("DetectorTag", showers.detectorTag);
        athena::configure("SensitiveDetector", std::string("FCALFastSimDedicatedSD"));
        athena::configure("OutputCollectionName", std::string("LArHitFCAL"));
        athena::configure("EMinEneShowerLib", showers.electronMinimumEnergy);
    };
}

} // namespace

FastSimulation::FastSimulation() : m_fcalManager(std::make_unique<FCALDetectorManager>()) {
    athena::clearConfiguration();
    athena::configure("FileNameList", showerLibraries());
    auto library = std::make_unique<LArG4ShowerLibSvc>("LArG4ShowerLibSvc", nullptr);
    athena::clearConfiguration();
    if (library->initialize().isFailure()) {
        throw std::runtime_error("LArG4ShowerLibSvc failed to initialise");
    }
    athena::declareService<ILArG4ShowerLibSvc>("LArG4ShowerLibSvc", library.get());
    m_showerLibrary = std::move(library);
}

FastSimulation::~FastSimulation() = default;

G4VPhysicsConstructor *FastSimulation::makePhysics() {
    // FastSimulationToolListCfg sets InitializeFastSimulation, since it configures fast simulation
    // tools.
    const auto tool = makeTool<FastSimulationConstructorTool>("FastSimulationConstructorTool", [] {
        athena::configure("InitializeFastSimulation", true);
    });
    return tool->GetPhysicsOption().release();
}

std::vector<std::string> FastSimulation::attach() {
    const G4VPhysicalVolume *world = G4TransportationManager::GetTransportationManager()
                                         ->GetNavigatorForTracking()
                                         ->GetWorldVolume();
    for (const auto &module : geometry::findFcalModules(*world)) {
        m_fcalManager->setFCAL(static_cast<FCALModule::Module>(module.module),
                               static_cast<FCALModule::Endcap>(module.endcap),
                               FCALModule(Amg::CLHEPTransformToEigen(module.transform), module.rMin,
                                          module.rMax, module.zHalfLength));
    }
    athena::declareService<FCALDetectorManager>("", m_fcalManager.get());

    // The tools in the order of FastSimulationToolListCfg.
    m_tools.push_back(makeTool<SimpleFastKillerTool>("SimpleFastKiller", [] {
        athena::configure("RegionName", std::string("BeampipeFwdCut"));
    }));
    m_tools.push_back(makeTool<LArFastShowerTool>("FCALFastShower",
                                                  frozenShowers({.region = "FCALPara",
                                                                 .containLow = false,
                                                                 .absLowEta = 4.0,
                                                                 .containHigh = false,
                                                                 .absHighEta = 4.6,
                                                                 .detectorTag = 300000,
                                                                 .electronMinimumEnergy = 3.0})));
    m_tools.push_back(makeTool<LArFastShowerTool>("FCAL2FastShower",
                                                  frozenShowers({.region = "FCAL2Para",
                                                                 .containLow = true,
                                                                 .absLowEta = 3.8,
                                                                 .containHigh = true,
                                                                 .absHighEta = 4.4,
                                                                 .detectorTag = 400000,
                                                                 .electronMinimumEnergy = 1.0})));
    m_tools.push_back(makeTool<DeadMaterialShowerTool>("DeadMaterialShower", [] {
        athena::configure("RegionName", std::string("DeadMaterial"));
    }));

    std::vector<std::string> names;
    for (const auto &tool : m_tools) {
        if (tool->initialize().isFailure() || tool->initializeFastSim().isFailure()) {
            throw std::runtime_error(tool->name() + " failed to initialise");
        }
        names.push_back(tool->name());
    }
    return names;
}

} // namespace lorentzet::simulation
