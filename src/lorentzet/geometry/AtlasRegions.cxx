// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/geometry/AtlasRegions.h"

#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "CLHEP/Units/SystemOfUnits.h"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4ProductionCuts.hh"
#include "G4Region.hh"

namespace lorentzet::geometry {
namespace {

// One RegionCreator: its volumes and cuts. The cuts that a configuration does not set keep the
// default of RegionCreator, 1 mm.
struct RegionSpec {
    std::string name;
    std::vector<std::string> volumes;
    double gammaCut = 1. * CLHEP::mm;
    double electronCut = 1. * CLHEP::mm;
    double positronCut = 1. * CLHEP::mm;
    double protonCut = 1. * CLHEP::mm;
};

RegionSpec withEMCuts(std::string name, std::vector<std::string> volumes, double cut) {
    return {std::move(name), std::move(volumes), cut, cut, cut, 1. * CLHEP::mm};
}

// ATLAS_RegionCreatorListCfg for the flags of the reference, in its order. The ranges of the EMB,
// EMEC and HEC are those of a physics list without _EMV or _EMX, as FTFP_BERT_ATL.
std::vector<RegionSpec> referenceRegions() {
    std::vector<RegionSpec> regions;
    regions.push_back(
        withEMCuts("ITkPixel",
                   {"ITkPixel::InnerBarrelSingleMod_Sensor", "ITkPixel::InnerRingSingleMod_Sensor",
                    "ITkPixel::InnerQuadMod_Sensor", "ITkPixel::OuterQuadMod_Sensor",
                    "ITkPixel::InclinedQuadMod_Sensor"},
                   0.05 * CLHEP::mm));
    regions.push_back(
        withEMCuts("ITkStrip",
                   {"ITkStrip::BRLSensorSS", "ITkStrip::BRLSensorMS", "ITkStrip::ECSensor0",
                    "ITkStrip::ECSensor1", "ITkStrip::ECSensor2", "ITkStrip::ECSensor3",
                    "ITkStrip::ECSensor4", "ITkStrip::ECSensor5", "ITkStrip::ECSensorBack0",
                    "ITkStrip::ECSensorBack1", "ITkStrip::ECSensorBack2", "ITkStrip::ECSensorBack3",
                    "ITkStrip::ECSensorBack4", "ITkStrip::ECSensorBack5"},
                   0.05 * CLHEP::mm));
    // The HGTD of the reference is described with GeoModelXml.
    regions.push_back(
        withEMCuts("HGTD",
                   {"HGTD::HGTDSiSensorPosL0", "HGTD::HGTDSiSensorPosL1", "HGTD::HGTDSiSensorPosL2",
                    "HGTD::HGTDSiSensorPosL3", "HGTD::HGTDSiSensorNegL0", "HGTD::HGTDSiSensorNegL1",
                    "HGTD::HGTDSiSensorNegL2", "HGTD::HGTDSiSensorNegL3", "HGTD::HGTDSiSensor"},
                   0.05 * CLHEP::mm));
    // BeamPipeSimMode FastSim: 10 mm for e-, e+ and gamma; the fast simulation model of this region
    // belongs to the simulation, not to the geometry.
    regions.push_back(
        withEMCuts("BeampipeFwdCut",
                   {"BeamPipe::SectionF198", "BeamPipe::SectionF199", "BeamPipe::SectionF200"},
                   10. * CLHEP::mm));
    regions.push_back(withEMCuts("EMB", {"LArMgr::LAr::EMB::STAC"}, 0.1 * CLHEP::mm));
    regions.push_back(withEMCuts("EMEC", {"LArMgr::LAr::EMEC::Mother"}, 0.1 * CLHEP::mm));
    regions.push_back(withEMCuts("HEC", {"LArMgr::LAr::HEC::LiquidArgon"}, 1.0 * CLHEP::mm));
    regions.push_back(withEMCuts("FCAL", {"LArMgr::LAr::FCAL::LiquidArgonC"}, 0.03 * CLHEP::mm));
    // FrozenShowersFCalOnly adds the regions of the FCal frozen showers, the presampler and the
    // dead material; the shower libraries themselves belong to the simulation.
    regions.push_back(
        withEMCuts("FCALPara", {"LArMgr::LAr::FCAL::Module1::Absorber"}, 0.03 * CLHEP::mm));
    regions.push_back(
        withEMCuts("FCAL2Para",
                   {"LArMgr::LAr::FCAL::Module2::Absorber", "LArMgr::LAr::FCAL::Module3::Absorber"},
                   0.03 * CLHEP::mm));
    regions.push_back({"PreSampLAr", {"LArMgr::LAr::Endcap::Presampler::LiquidArgon"}});
    // BeamPipeSimMode FastSim ends the beam pipe sections at 197, before BeampipeFwdCut.
    std::vector<std::string> deadMaterial;
    for (int section = 191; section < 198; ++section) {
        deadMaterial.push_back("BeamPipe::SectionF" + std::to_string(section));
    }
    for (const char *volume :
         {"LArMgr::LAr::Endcap::Cryostat::Cylinder",
          "LArMgr::LAr::Endcap::Cryostat::Cylinder::Mixed",
          "LArMgr::LAr::Endcap::Cryostat::Cone::Mixed", "LArMgr::LAr::Endcap::Cryostat::Cone",
          "DiskShieldingPlugs", "ToroidShieldingInnerPlugs", "ForwardShieldingMainCylinder"}) {
        deadMaterial.emplace_back(volume);
    }
    regions.push_back(withEMCuts("DeadMaterial", deadMaterial, 1.0 * CLHEP::mm));
    // The drift wall regions set e- and e+ only; gamma and proton keep 1 mm.
    regions.push_back({"DriftWall",
                       {"Muon::MDTDriftWall"},
                       1. * CLHEP::mm,
                       0.05 * CLHEP::mm,
                       0.05 * CLHEP::mm,
                       1. * CLHEP::mm});
    regions.push_back({"DriftWall1", {"Muon::Endplug"}});
    regions.push_back({"DriftWall2", {"Muon::SensitiveGas"}});
    return regions;
}

} // namespace

std::map<std::string, int> createRegions() {
    std::map<std::string, int> assigned;
    G4LogicalVolumeStore *store = G4LogicalVolumeStore::GetInstance();
    // A new G4Region registers itself in G4RegionStore, which owns it, as for the cuts it holds;
    // the static analyser cannot see that ownership.
    // NOLINTBEGIN(clang-analyzer-cplusplus.NewDeleteLeaks)
    for (const RegionSpec &spec : referenceRegions()) {
        auto *region = new G4Region(spec.name);
        int volumes = 0;
        for (const std::string &name : spec.volumes) {
            int matching = 0;
            for (G4LogicalVolume *volume : *store) {
                // G4String and std::string compare ambiguously; RegionCreator casts the same way.
                if (static_cast<const std::string &>(volume->GetName()) == name) {
                    ++matching;
                    volume->SetRegion(region);
                    region->AddRootLogicalVolume(volume);
                }
            }
            if (matching == 0) {
                std::cout << "WARNING No volumes matching \"" << name
                          << "\" found in G4 LogicalVolumeStore. " << spec.name
                          << " G4PhysicsRegion may not behave as intended.\n";
            }
            volumes += matching;
        }
        auto *cuts = new G4ProductionCuts();
        cuts->SetProductionCut(spec.gammaCut, "gamma");
        cuts->SetProductionCut(spec.electronCut, "e-");
        cuts->SetProductionCut(spec.positronCut, "e+");
        cuts->SetProductionCut(spec.protonCut, "proton");
        region->SetProductionCuts(cuts);
        assigned[spec.name] = volumes;
    }
    // NOLINTEND(clang-analyzer-cplusplus.NewDeleteLeaks)
    return assigned;
}

void setVoxelDensities() {
    // VoxelDensityToolCfg for ITkPixel and ITkStrip; the map is ordered by name, as the Gaudi map
    // property that holds it, and a volume matches when its name contains the key.
    static const std::map<std::string, double> byNamePart{
        {"ITkPixelDetector", 0.05},
        {"ITkStrip::Barrel", 0.05},
        {"ITkStrip::ITkStrip_Forward", 0.05},
        {"ITkStrip::SCT_Forward", 0.05},
    };
    bool muonSystem = false;
    bool embStac = false;
    for (G4LogicalVolume *volume : *G4LogicalVolumeStore::GetInstance()) {
        const std::string &name = volume->GetName();
        if (name == "Muon::MuonSys") {
            volume->SetSmartless(0.1);
            std::cout << "INFO Set VoxelDensity for Muon::MuonSys to 0.1\n";
            muonSystem = true;
        } else if (name == "LArMgr::LAr::EMB::STAC") {
            volume->SetSmartless(0.5);
            std::cout << "INFO Set VoxelDensity for LArMgr::LAr::EMB::STAC to 0.5\n";
            embStac = true;
        }
        for (const auto &[part, density] : byNamePart) {
            if (name.find(part) != std::string::npos) {
                volume->SetSmartless(density);
                std::cout << "INFO Set VoxelDensity for " << name << " to " << density << '\n';
            }
        }
    }
    if (!muonSystem) {
        std::cout << "INFO Muon::MuonSys not in G4 logical volume store. VoxelDensity not set.\n";
    }
    if (!embStac) {
        std::cout << "INFO LArMgr::LAr::EMB::STAC not in G4 logical volume store. VoxelDensity "
                     "not set.\n";
    }
}

} // namespace lorentzet::geometry
