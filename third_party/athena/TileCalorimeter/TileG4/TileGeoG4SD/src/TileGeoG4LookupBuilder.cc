/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//************************************************************
//
// Class building look-up tables for TileGeoG4SD
//
// Author: Vakho Tsulaia <Vakhtang.Tsulaia@cern.ch>
//
//************************************************************

#include "TileGeoG4SD/TileGeoG4LookupBuilder.hh"


#include "TileGeoG4SD/TileGeoG4Lookup.hh"

#include "TileDetDescr/TileDddbManager.h"
// lorentzet: the lookup comes from the table of scripts/export_tile_lookup.sh.
#include "lorentzet/athena/TileLookupLoader.h"

#include "G4ios.hh"


// out-of-class static member definition
std::mutex TileGeoG4LookupBuilder::s_dbManagerMutex;

std::mutex& TileGeoG4LookupBuilder::GetDbManagerMutex()
{
  return s_dbManagerMutex;
}

TileGeoG4LookupBuilder::TileGeoG4LookupBuilder(StoreGateSvc* /*pDetStore*/, const int verboseLevel)  // lorentzet: the detector store is not used.
  : m_theManager(nullptr),
    m_tileID(nullptr),
    m_dbManager(nullptr),
    m_isE5(false),
    m_verboseLevel(verboseLevel) {
  // lorentzet: Athena takes TileDetDescrManager, TileDddbManager and TileID from the
  // detector store here; their content comes from the exported table instead.
}

void TileGeoG4LookupBuilder::BuildLookup(bool is_tb) {
  // lorentzet: Athena builds the cells and sections from the Tile tables of the geometry
  // database (CreateGeoG4Cells, CreateGeoG4Sections); the loader rebuilds what that
  // build produced, exported from Athena, with the same final steps.
  lorentzet::athena::TileLookupLoader::build(*this, is_tb);
}

TileGeoG4Section* TileGeoG4LookupBuilder::GetSection(TileDddbManager::TileSections key) const {
  if (m_sectionMap) {
    auto it = std::as_const(*m_sectionMap).find(key);
    if (it != std::as_const(*m_sectionMap).end()) {
      return it->second.get();
    }
  }
  return 0;
}

void TileGeoG4LookupBuilder::ResetCells(TileHitVector* tileHitsCollection) {
  TileGeoG4SectionMap::iterator first = m_sectionMap->begin();
  TileGeoG4SectionMap::iterator last = m_sectionMap->end();

  TileGeoG4Sample* sample{};
  TileGeoG4Cell* cell{};
  size_t l_nSamp{}, l_nCell{}, j{};

  for (; first != last; ++first) {
    for (l_nSamp = 0; l_nSamp < first->second->samples.size(); l_nSamp++) {
      sample = first->second->samples[l_nSamp];
      for (l_nCell = 0; l_nCell < sample->cells.size(); l_nCell++) {
        cell = sample->cells[l_nCell];
        for (j = 0; j < cell->moduleToHitUp.size(); j++) {
          if (cell->moduleToHitUp[j]) {
            tileHitsCollection->Insert(TileHit(cell->moduleToHitUp[j]));
            delete cell->moduleToHitUp[j];
            cell->moduleToHitUp[j] = 0;
          }
        }
        for (j = 0; j < cell->moduleToHitDown.size(); j++) {
          if (cell->moduleToHitDown[j]) {
            tileHitsCollection->Insert(TileHit(cell->moduleToHitDown[j]));
            delete cell->moduleToHitDown[j];
            cell->moduleToHitDown[j] = 0;
          }
        }
        for (j = 0; j < cell->moduleToHitUpNegative.size(); j++) {
          if (cell->moduleToHitUpNegative[j]) {
            tileHitsCollection->Insert(TileHit(cell->moduleToHitUpNegative[j]));
            delete cell->moduleToHitUpNegative[j];
            cell->moduleToHitUpNegative[j] = 0;
          }
        }
        for (j = 0; j < cell->moduleToHitDownNegative.size(); j++) {
          if (cell->moduleToHitDownNegative[j]) {
            tileHitsCollection->Insert(TileHit(cell->moduleToHitDownNegative[j]));
            delete cell->moduleToHitDownNegative[j];
            cell->moduleToHitDownNegative[j] = 0;
          }
        }
        
        //reset CalibHit counter vectors (added by G.Kh)
        for (j = 0; j < cell->nCellHit.size(); j++)
          cell->nCellHit[j] = 0;
        for (j = 0; j < cell->nCellHitNegative.size(); j++)
          cell->nCellHitNegative[j] = 0;
      }
    }
  }
}

// lorentzet: CreateGeoG4Cells, CreateGeoG4Sections and MakeTileGeoG4npmt* read the
// geometry database and are replaced by the loader.
