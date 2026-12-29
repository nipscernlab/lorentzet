// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The Tile hits of the reference simulation, collected as TileGeoG4SDTool of Athena 25.0.62 does.
//
// The tool attaches TileGeoG4SD to the Tile::Scintillator volumes with the TileGeoG4SDCalc
// calculator, both from Athena (third_party/athena). Before each event it puts a
// TileHitVectorBuilder named TileHitVec into the hit collections that the calculator reaches
// through the Geant4 event information; after the event ResetCells moves the hits of the Tile cells
// into that vector. The calculator keeps the defaults it declares, which are those of the
// reference.
#ifndef LORENTZET_SIMULATION_TILEHITSCOLLECTOR_H
#define LORENTZET_SIMULATION_TILEHITSCOLLECTOR_H

#include <memory>

#include "HitManagement/HitCollectionMap.h"
#include "TileSimEvent/TileHitVector.h"

class TileGeoG4SDCalc;
class TileHitVectorBuilder;

namespace lorentzet::simulation {

class TileHitsCollector {
  public:
    // Loads nothing: the Tile lookup must be loaded (athena::loadTileLookup) before. The hit
    // collections are those of the event, which the Geant4 event information must reach.
    explicit TileHitsCollector(std::shared_ptr<HitCollectionMap> collections);
    ~TileHitsCollector();
    TileHitsCollector(const TileHitsCollector &) = delete;
    TileHitsCollector &operator=(const TileHitsCollector &) = delete;

    // Attaches the sensitive detector to the Tile::Scintillator volumes; returns how many.
    int attach();

    // Opens the hit collection of a new event.
    void beginEvent();

    // Closes the event: moves the cell hits into the collection, which stays valid until the
    // next beginEvent().
    const TileHitVector &endEvent();

  private:
    std::unique_ptr<TileGeoG4SDCalc> m_calculator;
    std::shared_ptr<HitCollectionMap> m_collections;
    TileHitVectorBuilder *m_hits = nullptr;
};

} // namespace lorentzet::simulation

#endif
