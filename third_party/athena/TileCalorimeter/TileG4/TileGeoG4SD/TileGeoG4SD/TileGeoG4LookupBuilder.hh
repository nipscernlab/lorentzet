/*
  Copyright (C) 2002-2025 CERN for the benefit of the ATLAS collaboration
*/

//************************************************************
//
// Class building look-up tables for TileGeoG4SD
//
// Author: Vakho Tsulaia <Vakhtang.Tsulaia@cern.ch>
//
//************************************************************

#ifndef TILEGEOG4SD_TILEGEOG4LOOKUPBUILDER_H
#define TILEGEOG4SD_TILEGEOG4LOOKUPBUILDER_H


#include "TileDetDescr/TileDddbManager.h"
#include "TileSimEvent/TileHitVector.h" //typedef
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include "TileGeoG4SD/TileGeoG4Lookup.hh"

class TileGeoG4Cell;
class TileGeoG4Section;
class StoreGateSvc;
class TileDetDescrManager;
class TileID;
// lorentzet: the lookup is loaded from the table of scripts/export_tile_lookup.sh.
namespace lorentzet::athena { class TileLookupLoader; }

class TileGeoG4LookupBuilder {
  friend class lorentzet::athena::TileLookupLoader; // lorentzet: fills the lookup
public:
  TileGeoG4LookupBuilder(StoreGateSvc* pDetStore, const int verboseLevel);
  void BuildLookup(bool test_beam = false);
  TileGeoG4Section* GetSection(TileDddbManager::TileSections key) const;
  
  static std::mutex& GetDbManagerMutex();

  // Method invoked at the end of each event by SD
  // it copies all TileHits to TileHitVector and deletes them
  void ResetCells(TileHitVector* tileHitsCollection);
  // returns number of PMTs in C10 Cells
  int TileGeoG4npmtC10(int side, int module) {
    return m_npmtC10[side][module];
  }
  // returns number of PMTs in D4 Cells
  int TileGeoG4npmtD4(int side, int module) {
    return m_npmtD4[side][module];
  }
  // returns number of PMTs in E4' Cells
  int TileGeoG4npmtE5(int side, int module) {
    return m_npmtE5[side][module];
  }

private:
  typedef std::map<std::string, TileGeoG4Cell*, std::less<std::string> > TileGeoG4CellMap;
  typedef std::map<TileDddbManager::TileSections, std::unique_ptr<TileGeoG4Section>, std::less<TileDddbManager::TileSections> > TileGeoG4SectionMap;

  void CreateGeoG4Cells();
  void CreateGeoG4Sections(bool is_tb);
  // Fill array of number of PMTs for C10 Cells
  void MakeTileGeoG4npmtC10();
  // Fill array of number of PMTs for D4 Cells
  void MakeTileGeoG4npmtD4();
  // Fill array of number of PMTs for E4' Cells
  void MakeTileGeoG4npmtE5();

  const TileDetDescrManager* m_theManager;
  const TileID* m_tileID;
  TileDddbManager* m_dbManager;
  // Synchronize access to this DddbManager that is shared between all TileGeoG4LookupBuilder instances
  static std::mutex s_dbManagerMutex;
  std::unique_ptr<TileGeoG4CellMap> m_cellMap;
  std::unique_ptr<TileGeoG4SectionMap> m_sectionMap;
  bool m_isE5{};
  int m_npmtC10[2][64]{}; //array of number of PMTs for C10 Cells
  int m_npmtD4[2][64]{};  //array of number of PMTs for D4 Cells
  int m_npmtE5[2][64]{};  //array of number of PMTs for E4' Cells

  int m_verboseLevel; //!< Level of verbosity, passed in from above
};

#endif // TILEGEOG4SD_TILEGEOG4LOOKUPBUILDER_H
