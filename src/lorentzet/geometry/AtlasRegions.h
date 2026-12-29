// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The physics regions, production cuts and voxel densities of the reference simulation.
//
// G4AtlasDetectorConstruction of Athena 25.0.62 creates, after the world, the regions of
// ATLAS_RegionCreatorListCfg (G4GeometryToolConfig.py, G4PhysicsRegionConfig.py) with
// RegionCreator, then runs the post-geometry configuration, where VoxelDensityTool sets the voxel
// density of some volumes. This file reproduces both for the flags of the reference (tag s4676):
// FTFP_BERT_ATL, LArParameterization FrozenShowersFCalOnly, BeamPipeSimMode FastSim, no cavern
// background, the muon system with the Run 3 setup (Muon, not MuonR4).
#ifndef LORENTZET_GEOMETRY_ATLASREGIONS_H
#define LORENTZET_GEOMETRY_ATLASREGIONS_H

#include <map>
#include <string>

namespace lorentzet::geometry {

// Creates the regions and assigns their volumes, found by exact name in the logical volume store as
// RegionCreator does, with its warning for a name that matches no volume. Returns, for each region,
// the number of logical volumes assigned to it.
std::map<std::string, int> createRegions();

// Sets the voxel densities as VoxelDensityTool::postGeometryConfigure does, with its messages.
void setVoxelDensities();

} // namespace lorentzet::geometry

#endif
