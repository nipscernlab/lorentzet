// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/TileHitsCollector.h"

#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4SDManager.hh"
#include "AthenaBaseComps/AthService.h"
#include "TileGeoG4SD.hh"
#include "TileGeoG4SD/TileHitVectorBuilder.hh"
#include "TileGeoG4SDCalc.hh"

namespace lorentzet::simulation {
namespace {

// TileGeoG4SDToolCfg: the volumes and the name of the hit collection.
constexpr const char *scintillatorVolume = "Tile::Scintillator";
constexpr const char *collectionName = "TileHitVec";

std::unique_ptr<TileGeoG4SDCalc> makeCalculator() {
    // TileGeoG4SDCalcCfg for collisions, with Sim.ParticleID off as in the reference; every other
    // property keeps the default that TileGeoG4SDCalc declares.
    athena::configure("OutputCollectionNames",
                      std::vector<std::string>{std::string(collectionName)});
    athena::configure("DoCalibHitParticleID", false);
    auto calculator = std::make_unique<TileGeoG4SDCalc>("TileGeoG4SDCalc", nullptr);
    athena::clearConfiguration();
    return calculator;
}

} // namespace

TileHitsCollector::TileHitsCollector(std::shared_ptr<HitCollectionMap> collections)
    : m_calculator(makeCalculator()), m_collections(std::move(collections)) {
    if (m_calculator->initialize().isFailure()) {
        throw std::runtime_error("TileGeoG4SDCalc failed to initialise");
    }
}

TileHitsCollector::~TileHitsCollector() = default;

int TileHitsCollector::attach() {
    // Geant4 owns the sensitive detector once it is registered.
    auto *detector = new TileGeoG4SD("TileGeoG4SD", collectionName, m_calculator.get());
    G4SDManager::GetSDMpointer()->AddNewDetector(detector);
    int volumes = 0;
    for (G4LogicalVolume *volume : *G4LogicalVolumeStore::GetInstance()) {
        if (static_cast<const std::string &>(volume->GetName()) == scintillatorVolume) {
            volume->SetSensitiveDetector(detector);
            ++volumes;
        }
    }
    return volumes;
}

void TileHitsCollector::beginEvent() {
    // Athena makes a new TileHitVectorBuilder with a new lookup for every event. The lookup is the
    // same each time, and ResetCells leaves it in its initial state at the end of every event, so
    // lorentzet makes them once and empties the hits before each event.
    if (m_hits == nullptr) {
        m_hits = m_collections->Emplace<TileHitVectorBuilder>(collectionName, collectionName,
                                                              m_calculator->GetLookupBuilder());
    } else {
        m_hits->Clear();
    }
}

const TileHitVector &TileHitsCollector::endEvent() {
    // TileGeoG4SDTool::Gather.
    m_hits->ResetCells();
    return *m_hits;
}

} // namespace lorentzet::simulation
