# Reproducing lorentzet from scratch

This document is the recipe: how to rebuild everything lorentzet produces, and why each step is
done the way it is. Every place where lorentzet could not simply run Athena code is listed with the
Athena source that settles it, so that a later change of Athena release can be redone step by step.
Everything here needs no CERN account; [`SOURCES.md`](../SOURCES.md) lists every input.

## From zero to the geometry test

On a Linux machine with `apptainer` and CVMFS (`atlas.cern.ch`, `atlas-condb.cern.ch`,
`sft.cern.ch`):

```bash
git clone https://github.com/nipscernlab/lorentzet.git && cd lorentzet
scripts/dump_geometry.sh        # inputs/geometry-ATLAS-P2-RUN4-05-00-00-sim.db, with the PLR
scripts/export_lar_alignment.sh # inputs/lar_alignment.txt
scripts/export_emec_data.sh     # inputs/emec_data.txt
scripts/build.sh                # build/
scripts/test_geometry.sh        # compares with the log of the reference
```

`scripts/check.sh` runs the same steps and every other check; CI runs it on each pull request, on a
GitHub runner, so the recipe is exercised from scratch outside CERN every time.

## The reference

Athena 25.0.62, tag s4676: `Sim_tf.py` with `FullG4MT_QS`, geometry `ATLAS-P2-RUN4-05-00-00`,
conditions `OFLCOND-MC21-SDR-RUN4-05`, `preInclude Campaigns.MC23PhaseIISimulation`,
`postInclude PyJobTransforms.UseFrontier`, `preExec flags.IOVDb.UseCREST=False`, run 350000.

## Decisions, in the order of the build

Each entry says what lorentzet does, why, and where in Athena the answer comes from. The numbers
D1 to D20 are stable, so that commits and issues can refer to them.

### Inputs

- D1. **The geometry database is dumped through the configuration functions of DumpGeo, not its
  command line.** With no input file, the command line of DumpGeo resets the conditions tag, the run
  and the campaign to Run 3 test values after reading the flags it is given (`DumpGeoConfig.py`,
  `__main__`). `scripts/dump_geometry.sh` calls `configureGeometry` and `DumpGeoCfg` with the flags
  of the reference. ([#12](https://github.com/nipscernlab/lorentzet/pull/12))
- D2. **The conditions time is set by the run override of the event selector.** The LAr alignment is
  read at initialisation only when IOVDbSvc knows the run, which it takes from
  `EventSelector.OverrideRunNumber` (`IOVDbSvc.cxx`); `forceRunNumber` is not enough. The dump
  configures `EventSelectorAthenaPool` with run 350000, lumiblock 1, time stamp 1 s, as the
  reference does. ([#12](https://github.com/nipscernlab/lorentzet/pull/12))
- D3. **The PLR is added to the dump.** `configureGeometry` leaves it out (commented lines), while
  the reference simulates it; the script adds `PLR_GeometryCfg`, as `PLRGeoDetectorToolCfg` does.
  ([#15](https://github.com/nipscernlab/lorentzet/pull/15))
- D4. **The LAr alignment is exported and applied by lorentzet.** GeoModelIO writes only the default
  transform of an alignable node (`WriteGeoModel.cpp`, `getDefTransform`), so the database has no
  alignment, while the reference moves EMB, EMEC and the barrel cryostat by up to 6 mm.
  `scripts/export_lar_alignment.sh` reads `/LAR/Align` (tag `LARAlign-IOVDEP-01`) from its file on
  `atlas-condb.cern.ch`. ([#12](https://github.com/nipscernlab/lorentzet/pull/12))
- D5. **The EMEC wheel parameters are exported with `toEMECData()`.** The database keeps the 16
  wheel shapes only by name (`LArCustomShape`); Athena builds them from six tables of `ATLASDD`,
  which 25.0.62 reads through Frontier, having no local copy in its data path.
  ([#13](https://github.com/nipscernlab/lorentzet/pull/13))

### Build

- D6. **The Athena code is imported, not rewritten.** `scripts/import_athena.sh` copies the 81 files
  of Geo2G4, GeoMaterial2G4, GeoSpecialShapes and their helpers from the public repository and
  applies three patches, described in [`NOTICE`](../NOTICE), that replace the detector store and the
  geometry database. CI checks that `third_party/athena` is exactly what the script produces.
  ([#13](https://github.com/nipscernlab/lorentzet/pull/13))
- D7. **The LAr shapes are built with `PORTABLE_LAR_SHAPE`, the switch Athena provides to build them
  without Gaudi, but the polynomial fit of the wheels keeps ROOT**, as in Athena, instead of the
  Eigen fit of the portable build (patch 0001, `sincos_poly.cxx`).
- D8. **`CxxUtils/checker_macros.h` is included in every Athena file**, because the portable LAr
  headers use `ATLAS_NOT_THREAD_SAFE` without including it.
- D9. **The Athena log messages go through `PortableMsgStream`**, Athena's own stream for builds
  without Gaudi (`src/compat`).
- D10. **ROOT is linked through `root-config`**, since lorentzet only uses its matrix decomposition
  and the ROOT CMake package pulls in dependencies it does not need; **the LCG packages are put on
  the CMake path by `scripts/build.sh`**, since asetup does not put XercesC, Eigen, CLHEP and Boost
  there.
- D11. **The Geo2G4 assembly factory is never destroyed.** Its destructor frees one Geant4 placement
  twice; Athena keeps it in `Geo2G4Svc` for the whole job, and lorentzet until the process ends.

### Geometry

- D12. **The LAr alignment is applied as `LArAlignHelper::applyAlignments` does**: each alignable
  transform is found by the volume it places (the keys of `LArGeoAlgsNV`, `LArGeoBarrel`,
  `LArGeoEndcap`, `LArGeoHec`, `LArGeoFcal`), its delta is set from the table, or cleared when the
  table has no entry. All 20 keys are found once.
  ([#13](https://github.com/nipscernlab/lorentzet/pull/13))
- D13. **The world is built as `G4AtlasDetectorConstructionTool` builds it**, not as the GeoModel
  world: the `Atlas`, `MUONQ02`, `ITK` and `CALO` envelopes of `G4GeometryToolConfig.py` (Run 4
  dimensions), the `Air` of `MaterialDescriptionTool` defined before the geometry, each detector
  built from the tree tops of its manager as `Geo2G4Builder::BuildTree` does, and every volume named
  after its detector as `LVNotifier` and `PVNotifier` do (`LArMgr::LAr::EMB::STAC`). The regions and
  the sensitive detectors depend on these names.
  ([#15](https://github.com/nipscernlab/lorentzet/pull/15))
- D14. **The PLR tool builds nothing of its own**: the PLR description places it inside the
  `ITkPixelDetector` envelope (reference log), so it is converted with ITkPixel. This is an
  inference from the log and the database. ([#15](https://github.com/nipscernlab/lorentzet/pull/15))
- D15. **The regions, cuts and voxel densities are those of `ATLAS_RegionCreatorListCfg` and
  `VoxelDensityTool` for the flags of the reference**, with the volumes found by exact name as
  `RegionCreator` does. The test compares their messages with the reference log.
  ([#16](https://github.com/nipscernlab/lorentzet/pull/16))

### Tile hits

- D16. **The Tile lookup is exported by running the Athena builder.** The Tile sensitive detector
  maps each scintillator to its cell with `TileGeoG4LookupBuilder`, which reads the Tile tables of
  the geometry database, `TileDetDescrManager` and `TileID`. `scripts/export_tile_lookup.sh` runs
  that builder of Athena 25.0.62 (exported by `libAtlasGeant4Lib`) and writes its sections, samples,
  cells, the cell of each scintillator, the PMT counts of C10, D4 and E5, the compact identifier of
  the 9856 Tile PMTs (each checked against `TileID::pmt_id`) and the U-shape of `TileDetectorTool`.
  Patch 0004 makes the builder load that table; the loader repeats the last steps of the Athena
  build (`ScinToCell`, `AddModuleToCell`) and stops if the scintillator to cell map differs from the
  table.
- D17. **The Tile sensitive detector and calculator are imported unpatched.** `src/compat` replaces
  the Athena and Gaudi interfaces they include: the service base with its properties and handles,
  `StoreGateSvc` and `TileID` from the table, `IGeoModelSvc` and `TileDetectorTool` for the U-shape,
  `PathResolver` through `DATAPATH` (where Athena finds `TileAttenuation.dat` and
  `TileOpticalRatio.dat`), the hit collections of the event, `AtlasHitsVector`, `CLASS_DEF` and a
  `TileCablingService` that throws in the functions the simulation does not call. The calculator
  takes the properties of `TileGeoG4SDCalcCfg` for collisions (`OutputCollectionNames` `TileHitVec`,
  `DoCalibHitParticleID` off) and its declared defaults otherwise; it reports the same Birks
  constants as the reference log.
- D18. **One lookup for the job.** Athena makes a new `TileHitVectorBuilder` and lookup for every
  event and never frees the old cells; `ResetCells` returns the lookup to its initial state at the
  end of every event, so lorentzet makes them once.
- D19. **Temporary files go to `build/tmp`.** The Geant4 of the release is built with link-time
  optimisation, and linking a program with its physics writes more temporary data than the `/tmp` of
  a contained apptainer session holds.
- D20. **The physics list is `FTFP_BERT_ATL` from `G4PhysListFactory`, with its own default cut**,
  as in Athena, where `PhysicsListSvc` sets no general cut (`GeneralCut` 0). The physics options of
  the reference (its Geant4 commands, the neutron time cut, the step limitation, the extra
  particles), the magnetic field and the fast simulation models are not yet part of lorentzet.

## Known differences and open checks

- **ITk alignment:** the reference reads `/Indet/Align`; lorentzet applies the LAr alignment only.
  Whether the ITk deltas of the reference are non-zero is not yet checked.
- **Envelope overlaps:** the `LArMgr` envelope out of `CALO` by 7.3 cm, `Muon::MuonSys` out of
  `MUONQ02` by 1 cm and 2 µm between `ITkPixel` and `HGTD` follow from the Athena configuration;
  that the reference has them too is an inference, since its log runs no overlap check.
- **Not yet built:** the physics options of the reference, the magnetic field, the fast simulation
  models of `BeampipeFwdCut` and of the FCal frozen showers (whether their libraries are public is
  not yet checked), the LAr sensitive detectors, the hits file and the reading of EVNT
  ([issues](https://github.com/nipscernlab/lorentzet/issues)).

- **Random numbers** differ from Athena, so the hits are compared in distribution, never event by
  event.

When an entry here changes, the pull request that changes it updates this document.
