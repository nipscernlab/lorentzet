// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/LArHitsCollector.h"

#include <cstddef>
#include <functional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "CLHEP/Units/SystemOfUnits.h"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4SDManager.hh"
#include "AthenaBaseComps/AthService.h"
#include "CaloIdentifier/CaloIdManager.h"
#include "GaudiKernel/MsgStream.h"
#include "GeoSpecialShapes/LArWheelCalculatorEnums.h"
#include "LArG4Code/ILArCalculatorSvc.h"
#include "LArG4Code/LArG4SimpleSD.h"
#include "LArG4Code/LArHitContainerBuilder.h"
#include "LArG4Code/VolumeUtils.h"
#include "LArG4EC/PresamplerGeometry.h"
#include "EnergyCalculator.h"
#include "HECGeometry.h"
#include "LArBarrelCalculator.h"
#include "LArBarrelGeometry.h"
#include "LArBarrelPresamplerCalculator.h"
#include "LArBarrelPresamplerGeometry.h"
#include "LArEndcapPresamplerCalculator.h"
#include "LArFCALCalculatorBase.h"
#include "LArHECWheelCalculator.h"

namespace lorentzet::simulation {
namespace {

// The properties that the Athena configuration of the reference gives a component.
using Configuration = std::function<void()>;

// Makes a component with its properties, as the job options of Athena would set them, and calls
// the update handlers of the properties that were set.
template <typename T>
std::unique_ptr<T> make(const std::string &name, const Configuration &configuration = {}) {
    athena::clearConfiguration();
    if (configuration) {
        configuration();
    }
    auto component = std::make_unique<T>(name, nullptr);
    athena::invokeUpdateHandlers();
    athena::clearConfiguration();
    return component;
}

// The time bins of the hits, TimeBinType and TimeBinWidth of SimpleSDTool.
constexpr const char *timeBinType = "Default";
constexpr double timeBinWidth = 2.5 * CLHEP::ns;

// EnergyCalculatorCfg of LArG4ECConfig, for one wheel of one side.
Configuration energyCalculator(LArG4::LArWheelCalculator_t wheel, int zSide) {
    return [wheel, zSide] {
        athena::configure("SupportCalculator", std::string("EMECSupportCalibrationCalculator"));
        athena::configure("OOTcut", 300. * CLHEP::ns);
        athena::configure("WheelType", static_cast<unsigned int>(wheel));
        if (zSide != 0) {
            athena::configure("zSide", zSide);
        }
    };
}

// FCALCalculatorBaseCfg of LArG4FCALConfig, for one module.
Configuration fcalCalculator(int sampling) {
    return [sampling] {
        athena::configure("OOTcut", 2.5 * CLHEP::ns);
        athena::configure("Birksk", 0.0486);
        athena::configure("FCALSampling", sampling);
    };
}

Configuration geometryCalculator(const std::string &geometry) {
    return [geometry] { athena::configure("GeometryCalculator", geometry); };
}

} // namespace

LArHitsCollector::LArHitsCollector(std::shared_ptr<HitCollectionMap> collections)
    : m_collections(std::move(collections)) {
    // The geometry services first, so that the calculators find them when they initialise.
    add(make<LArG4::Barrel::Geometry>("LArBarrelGeometry"), "LArBarrelGeometry");
    add(make<LArG4::BarrelPresampler::Geometry>("LArBarrelPresamplerGeometry"),
        "LArBarrelPresamplerGeometry");
    add(make<LArG4::EC::PresamplerGeometry>("EMECPresamplerGeometry"), "EMECPresamplerGeometry");
    add(make<LArG4::HEC::HECGeometry>("HECGeometry"), "HECGeometry");

    // LArG4BarrelConfig: EMBCalculatorCfg and EMBPresamplerCalculatorCfg.
    add(make<LArBarrelCalculator>("EMBCalculator", geometryCalculator("LArBarrelGeometry")),
        "EMBCalculator");
    add(make<LArBarrelPresamplerCalculator>("EMBPresamplerCalculator",
                                            geometryCalculator("LArBarrelPresamplerGeometry")),
        "EMBPresamplerCalculator");
    // LArG4ECConfig: the wheel calculators and EMECPresamplerCalculatorCfg. The positive back
    // outer barrette keeps the default zSide, which its configuration does not set.
    using LArG4::EC::EnergyCalculator;
    add(make<EnergyCalculator>("EMECPosInnerWheelCalculator",
                               energyCalculator(LArG4::InnerAbsorberWheel, 1)),
        "EMECPosInnerWheelCalculator");
    add(make<EnergyCalculator>("EMECNegInnerWheelCalculator",
                               energyCalculator(LArG4::InnerAbsorberWheel, -1)),
        "EMECNegInnerWheelCalculator");
    add(make<EnergyCalculator>("EMECPosOuterWheelCalculator",
                               energyCalculator(LArG4::OuterAbsorberWheel, 1)),
        "EMECPosOuterWheelCalculator");
    add(make<EnergyCalculator>("EMECNegOuterWheelCalculator",
                               energyCalculator(LArG4::OuterAbsorberWheel, -1)),
        "EMECNegOuterWheelCalculator");
    add(make<EnergyCalculator>("EMECPosBackOuterBarretteCalculator",
                               energyCalculator(LArG4::BackOuterBarretteWheel, 0)),
        "EMECPosBackOuterBarretteCalculator");
    add(make<EnergyCalculator>("EMECNegBackOuterBarretteCalculator",
                               energyCalculator(LArG4::BackOuterBarretteWheel, -1)),
        "EMECNegBackOuterBarretteCalculator");
    add(make<LArEndcapPresamplerCalculator>("EMECPresamplerCalculator",
                                            geometryCalculator("EMECPresamplerGeometry")),
        "EMECPresamplerCalculator");
    // LArG4FCALConfig and LArG4HECConfig.
    add(make<LArFCALCalculatorBase>("FCAL1Calculator", fcalCalculator(1)), "FCAL1Calculator");
    add(make<LArFCALCalculatorBase>("FCAL2Calculator", fcalCalculator(2)), "FCAL2Calculator");
    add(make<LArFCALCalculatorBase>("FCAL3Calculator", fcalCalculator(3)), "FCAL3Calculator");
    add(make<LArHECWheelCalculator>("HECWheelCalculator",
                                    [] {
                                        athena::configure("GeometryCalculator",
                                                          std::string("HECGeometry"));
                                        athena::configure("Birksk", 0.0486);
                                    }),
        "HECWheelCalculator");
}

LArHitsCollector::~LArHitsCollector() = default;

void LArHitsCollector::add(std::unique_ptr<AthService> service, const std::string &name) {
    // Gaudi initialises a service when it is first retrieved; the calculators retrieve their
    // geometry in their own initialisation, which comes after the geometry's here.
    if (service->initialize().isFailure()) {
        throw std::runtime_error(name + " failed to initialise");
    }
    if (auto *calculator = dynamic_cast<ILArCalculatorSvc *>(service.get())) {
        athena::declareService<ILArCalculatorSvc>(name, calculator);
    } else if (auto *barrel = dynamic_cast<ILArBarrelGeometry *>(service.get())) {
        athena::declareService<ILArBarrelGeometry>(name, barrel);
    } else if (auto *presampler = dynamic_cast<ILArBarrelPresamplerGeometry *>(service.get())) {
        athena::declareService<ILArBarrelPresamplerGeometry>(name, presampler);
    } else if (auto *endcap = dynamic_cast<LArG4::IECPresamplerGeometry *>(service.get())) {
        athena::declareService<LArG4::IECPresamplerGeometry>(name, endcap);
    } else if (auto *hec = dynamic_cast<LArG4::HEC::IHECGeometry *>(service.get())) {
        athena::declareService<LArG4::HEC::IHECGeometry>(name, hec);
    } else {
        throw std::logic_error(name + " is not a LAr service that lorentzet knows");
    }
    m_services.push_back(std::move(service));
}

int LArHitsCollector::makeDetectors(const std::string &tool, const std::string &collection,
                                    const std::vector<Detector> &detectors) {
    // SimpleSDTool::makeOneSD and SensitiveDetectorBase::assignSD: the volumes whose names match
    // the configured patterns, with the time bins of the default configuration.
    const CaloIdManager *identifiers = CaloIdManager::instance();
    MsgStream log("LArHitsCollector ");
    athena::recordValue(tool + ".OutputCollectionNames", collection);
    athena::recordValue(tool + ".TimeBinType", std::string(timeBinType));
    athena::recordValue(tool + ".TimeBinWidth", timeBinWidth / CLHEP::ns);
    int volumes = 0;
    for (const Detector &detector : detectors) {
        athena::recordValue(tool + "." + detector.calculatorProperty, detector.calculator);
        athena::recordValue(tool + "." + detector.volumesProperty, detector.volumes);
        auto *calculator = athena::findService<ILArCalculatorSvc>(detector.calculator);
        calculator->initializeForSDCreation();
        const std::vector<std::string> names = LArG4::findLogicalVolumes(detector.volumes, log);
        // Geant4 owns the sensitive detector once it is registered.
        auto *sensitive =
            new LArG4SimpleSD(detector.name, calculator, collection, timeBinType, timeBinWidth);
        sensitive->setupHelpers(identifiers->getEM_ID(), identifiers->getFCAL_ID(),
                                identifiers->getHEC_ID());
        G4SDManager::GetSDMpointer()->AddNewDetector(sensitive);
        const std::set<std::string> wanted(names.begin(), names.end());
        for (G4LogicalVolume *volume : *G4LogicalVolumeStore::GetInstance()) {
            if (wanted.contains(static_cast<const std::string &>(volume->GetName()))) {
                volume->SetSensitiveDetector(sensitive);
                ++volumes;
            }
        }
    }
    return volumes;
}

std::array<int, 4> LArHitsCollector::attach() {
    // The volumes and detector names of LArG4SDToolConfig and of the makeSD of each tool.
    return {
        makeDetectors("LArEMBSensitiveDetector", "LArHitEMB",
                      {{"LAr::Barrel::Presampler::Module",
                        "EMBPSCalculator",
                        "EMBPresamplerCalculator",
                        "PresamplerVolumes",
                        {"LArMgr::LAr::Barrel::Presampler::Module"}},
                       {"LAr::EMB::STAC",
                        "EMBCalculator",
                        "EMBCalculator",
                        "StacVolumes",
                        {"LArMgr::LAr::EMB::STAC"}}}),
        makeDetectors("LArEMECSensitiveDetector", "LArHitEMEC",
                      {{"LAr::EMEC::Pos::InnerWheel",
                        "EMECPosIWCalculator",
                        "EMECPosInnerWheelCalculator",
                        "PosIWVolumes",
                        {"LArMgr::LAr::EMEC::Pos::InnerWheel"}},
                       {"LAr::EMEC::Neg::InnerWheel",
                        "EMECNegIWCalculator",
                        "EMECNegInnerWheelCalculator",
                        "NegIWVolumes",
                        {"LArMgr::LAr::EMEC::Neg::InnerWheel"}},
                       {"LAr::EMEC::Pos::OuterWheel",
                        "EMECPosOWCalculator",
                        "EMECPosOuterWheelCalculator",
                        "PosOWVolumes",
                        {"LArMgr::LAr::EMEC::Pos::OuterWheel"}},
                       {"LAr::EMEC::Neg::OuterWheel",
                        "EMECNegOWCalculator",
                        "EMECNegOuterWheelCalculator",
                        "NegOWVolumes",
                        {"LArMgr::LAr::EMEC::Neg::OuterWheel"}},
                       {"LAr::Endcap::Presampler::LiquidArgon",
                        "EMECPSCalculator",
                        "EMECPresamplerCalculator",
                        "PresVolumes",
                        {"LArMgr::LAr::Endcap::Presampler::LiquidArgon"}},
                       {"LAr::EMEC::Pos::BackOuterBarrette::Module::Phidiv",
                        "EMECPosBOBCalculator",
                        "EMECPosBackOuterBarretteCalculator",
                        "PosBOBarretteVolumes",
                        {"LArMgr::LAr::EMEC::Pos::BackOuterBarrette::Module::Phidiv"}},
                       {"LAr::EMEC::Neg::BackOuterBarrette::Module::Phidiv",
                        "EMECNegBOBCalculator",
                        "EMECNegBackOuterBarretteCalculator",
                        "NegBOBarretteVolumes",
                        {"LArMgr::LAr::EMEC::Neg::BackOuterBarrette::Module::Phidiv"}}}),
        makeDetectors("LArFCALSensitiveDetector", "LArHitFCAL",
                      {{"LAr::FCAL::Module1::Gap",
                        "FCAL1Calculator",
                        "FCAL1Calculator",
                        "FCAL1Volumes",
                        {"LArMgr::LAr::FCAL::Module1::Gap"}},
                       {"LAr::FCAL::Module2::Gap",
                        "FCAL2Calculator",
                        "FCAL2Calculator",
                        "FCAL2Volumes",
                        {"LArMgr::LAr::FCAL::Module2::Gap"}},
                       {"LAr::FCAL::Module3::Gap",
                        "FCAL3Calculator",
                        "FCAL3Calculator",
                        "FCAL3Volumes",
                        {"LArMgr::LAr::FCAL::Module3::Gap"}}}),
        makeDetectors("LArHECSensitiveDetector", "LArHitHEC",
                      {{"LAr::HEC::Module::Depth::Slice::Wheel",
                        "HECWheelCalculator",
                        "HECWheelCalculator",
                        "WheelVolumes",
                        {"LArMgr::LAr::HEC::Module::Depth::Slice"}}}),
    };
}

void LArHitsCollector::beginEvent() {
    // SimpleSDTool::SetupEvent: a new builder for each collection.
    for (std::size_t i = 0; i < collectionNames.size(); ++i) {
        m_hits.at(i) = m_collections->Emplace<LArHitContainerBuilder>(collectionNames.at(i),
                                                                      collectionNames.at(i));
    }
}

std::array<const LArHitContainer *, 4> LArHitsCollector::endEvent() {
    // SimpleSDTool::Gather.
    std::array<const LArHitContainer *, 4> containers{};
    for (std::size_t i = 0; i < collectionNames.size(); ++i) {
        m_hits.at(i)->Finalize();
        containers.at(i) = m_hits.at(i);
    }
    return containers;
}

} // namespace lorentzet::simulation
