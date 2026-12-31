// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The Tile lookup of the reference, for the Tile sensitive detector of Athena in
// third_party/athena.
//
// TileGeoG4LookupBuilder of Athena builds the Tile sections, samples and cells from the Tile tables
// of the geometry database and from TileDetDescrManager, which exist only inside Athena.
// scripts/export_tile_lookup.sh runs that builder in Athena 25.0.62 and writes what it builds; this
// loader fills a TileGeoG4LookupBuilder from that table, with the same steps that end the Athena
// build (TileGeoG4Section::ScinToCell and AddModuleToCell), and checks the result against the
// table.
#ifndef LORENTZET_ATHENA_TILELOOKUPLOADER_H
#define LORENTZET_ATHENA_TILELOOKUPLOADER_H

#include <cstdint>
#include <string>

class TileGeoG4LookupBuilder;

namespace lorentzet::athena {

// Reads inputs/tile_lookup.txt; throws std::runtime_error if it is missing or malformed.
void loadTileLookup(const std::string &path);

// How often the calculator asked for a cell that the lookup does not hold; zero in a sound run.
std::uint64_t tileIdentifierMisses();

class TileLookupLoader {
  public:
    // Fills the builder with the loaded lookup, as TileGeoG4LookupBuilder::BuildLookup does; throws
    // std::runtime_error if the lookup is not loaded or if the rebuilt scintillator to cell map
    // differs from the table.
    static void build(TileGeoG4LookupBuilder &builder, bool testBeam);
};

} // namespace lorentzet::athena

#endif
