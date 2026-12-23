# Reproducing lorentzet from scratch

This document is the recipe: how to rebuild everything lorentzet produces, and why each step is
done the way it is. Every place where lorentzet could not simply run Athena code is listed with the
Athena source that settles it, so that a later change of Athena release can be redone step by step.
Everything here needs no CERN account; [`SOURCES.md`](../SOURCES.md) lists every input.

## From zero to the hits tests

On a Linux machine with `apptainer` and CVMFS (`atlas.cern.ch`, `atlas-condb.cern.ch`,
`sft.cern.ch`):

```bash
git clone https://github.com/nipscernlab/lorentzet.git && cd lorentzet
scripts/dump_geometry.sh        # inputs/geometry-ATLAS-P2-RUN4-05-00-00-sim.db, with the PLR
scripts/export_lar_alignment.sh # inputs/lar_alignment.txt
scripts/export_emec_data.sh     # inputs/emec_data.txt
scripts/export_tile_lookup.sh   # inputs/tile_lookup.txt
scripts/export_lar_tables.sh    # inputs/lar_cells.txt and inputs/lar_geometry.txt
scripts/build.sh                # build/
scripts/test_geometry.sh        # compares with the log of the reference
scripts/test_lar.sh             # LAr hits
scripts/test_tile.sh            # Tile hits
scripts/test_hits_file.sh       # hits file
```

`scripts/check.sh` runs the same steps and every other check; CI runs it on each pull request, on a
GitHub runner, so the recipe is exercised from scratch outside CERN every time.

## The reference

Athena 25.0.62, tag s4676: `Sim_tf.py` with `FullG4MT_QS`, geometry `ATLAS-P2-RUN4-05-00-00`,
conditions `OFLCOND-MC21-SDR-RUN4-05`, `preInclude Campaigns.MC23PhaseIISimulation`,
`postInclude PyJobTransforms.UseFrontier`, `preExec flags.IOVDb.UseCREST=False`, run 350000.

## Decisions, in the order of the build

Each entry says what lorentzet does, why, and where in Athena the answer comes from. The numbers
D1 to D31 are stable, so that commits and issues can refer to them.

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

### LAr hits

- D21. **The LAr data of the calculators is exported by running the Athena services.** The LAr
  sensitive detector and calculators read the identifier helpers (`CaloIdManager`), the LAr detector
  parameters (`LArGeo::RAL`), the HEC blocks of `HECDetectorManager`, the FCAL tube map
  (`FCAL_ChannelMap`) and three tables of the geometry database (`EmecSamplingSep`, `EmecGeometry`,
  `PresamplerPosition`). `scripts/export_lar_tables.sh` builds the LAr geometry with Athena 25.0.62
  and writes them: the 173 312 EM, 5 632 HEC and 3 524 FCAL cells, each with its compact identifier
  and checked to round trip through `channel_id`; the parameters that the EMB calculators read; the
  HEC blocks and radial segments; the 30 685 FCAL tubes in the order of their copy numbers; the rows
  with the keys the calculators use. That job does not read the LAr alignment, which these data do
  not depend on (D4 covers it).
- D22. **The cell identifiers come from the exported table** (decision of 2026-12-23: importing
  `CaloIdentifier` with its dictionary gives the same numbers at a much larger cost). The helpers of
  the reference run without checks (`do_checks` is 0 in the export), so for fields that make no
  cell Athena would still pack an identifier, while lorentzet throws `LArID_Exception` and the
  sensitive detector drops the hit. lorentzet counts these cases; the test requires none.
- D23. **The LAr calculators and sensitive detector are imported unpatched.** `src/compat` adds the
  interfaces they include: services found by name and interface, as Gaudi does, property update
  handlers called once the component is made and before it is initialised, as Gaudi calls them when
  the job options set the property (the EMEC calculators choose their wheel this way), the rows of
  the geometry database, `DecodeVersionKey`, `LArGeo::VDetectorParameters`, `CaloIdManager` and the
  HEC manager from the tables, and `AthenaHitsVector`. `FCAL_ChannelMap` is the Athena class,
  filled with its `add_tube` from the table and checked tube by tube. `LArG4Identifier` is built
  without ROOT, with `LARG4NOROOT`, as Athena builds it.
- D24. **The LAr high voltage of the conditions database is not provided.** The reference runs the
  four calculators with it off (`EMBHVEnable`, `EMECHVEnable`, `HECHVEnable`, `FCALHVEnable`); the
  EMEC calculators read their high voltage map from file (`HVEMECMap_v02.dat`). The managers that
  the switched off code names are declarations whose members throw.
- D25. **The calculators take the properties of `LArG4SDToolConfig` with `CalibrationRun` off**, the
  setting of the reference log: the Birks constant 0.0486 of the HEC and FCAL, the out of time cuts
  of 300 ns in the EMEC and 2.5 ns in the FCAL, the wheel and side of each EMEC calculator, the FCAL
  module of each FCAL calculator, the default charge collection correction of the EMEC; the other
  properties keep their declared defaults. The maps come from `ReleaseData/v20` through
  `ATLASCALDATA`, as in the reference log, and the calculator messages are those of that log.
- D26. **The hit collections of an event are opened before Geant4 processes it**, in the primary
  generator action, with one collection map for the LAr and the Tile. Geant4 initialises the
  sensitive detectors before the begin of event action of the user, and Athena opens the
  collections before it hands the event to Geant4, so each LAr sensitive detector registers its
  part of the collection in the order of the tools, as in Athena.

### Hits file

- D27. **The hits file keeps the persistent classes and branch names of the ATLAS HITS files.** The
  classes `LArHitContainer_p2`, `TileHitVector_p1` and `TileHit_p1` come unpatched from the Athena
  headers of `LArSimEventTPCnv` and `TileSimEventTPCnv`, and their ROOT dictionary is made by
  `genreflex` with the class identifiers of the Athena selection files, as Athena makes it. Their
  versions and checksums are those of the HITS file of the reference, and the branches are named as
  there, the class name and the collection name joined by an underscore.
- D28. **The Athena converters fill them, unpatched.** `LArHitContainerCnv_p2` sorts the hits by the
  `CaloCell_ID` hash of their cell, stores each hash as the difference from the previous one, packs
  the energies to 18 bits and the times to 16 bits with the `Compressor` of `CxxUtils`;
  `TileHitVectorCnv_p1` copies the Tile hits. `src/compat` gives them the conversion functions of
  `TPTools` and a `CaloCell_ID` from the LAr tables: `CaloCell_Base_ID::initialize` numbers the
  cells of `LArEM_ID`, `LArHEC_ID` and `LArFCAL_ID` one after the other, each from the end of the
  previous one, so the hash of a cell is its hash in its helper plus the cells of the helpers
  before. The Tile and mini FCAL cells come after the LAr ones and no LAr hit reaches them. The hash
  ranges of the reference HITS file are the same (EM below 173 312, HEC from 173 312, FCAL from
  178 944 to 182 467).
- D29. **Each class is split into one branch per member** (decision of 2026-12-23, so that the
  hits read in Python without ROOT). The ATLAS files write each collection whole (split level 0),
  and uproot 5.6 reads neither those LAr nor those Tile branches; split level 99 is read by uproot
  and by ROOT under the same class and branch names. A ROOT reader of ATLAS HITS files reads the
  lorentzet files; a reader written with uproot for the lorentzet files does not read the ATLAS
  files.
- D30. **The tree and its settings are those of the reference file, without the POOL bookkeeping.**
  `CollectionTree`, titled as its name, LZMA compression at level 1 (ROOT setting 201), baskets
  flushed every 10 events. The trees that only Athena reads (`##Params`, `##Links`,
  `POOLContainer`, `POOLContainerForm`, `POOLCollectionTree`, `MetaData`) are not written, since
  opening the file in Athena is not an aim of lorentzet (issue #7).
- D31. **Only the calorimeter collections are written for now.** In Athena the event information
  (`EventInfo`) and the truth record (`TruthEvent`) of the HITS file come from the input EVNT, so
  they come with the reading of EVNT (issue #8); until then entry N is the N-th event of the
  particle gun. The other collections of the reference file are of other detectors (ITk, HGTD, PLR,
  muon chambers), of track records at the calorimeter and muon system boundaries
  (`CaloEntryLayer`, `MuonEntryLayer`, `MuonExitLayer`) or of truth jets.

## Known differences and open checks

- **ITk alignment:** the reference reads `/Indet/Align`; lorentzet applies the LAr alignment only.
  Whether the ITk deltas of the reference are non-zero is not yet checked.
- **Envelope overlaps:** the `LArMgr` envelope out of `CALO` by 7.3 cm, `Muon::MuonSys` out of
  `MUONQ02` by 1 cm and 2 µm between `ITkPixel` and `HGTD` follow from the Athena configuration;
  that the reference has them too is an inference, since its log runs no overlap check.
- **Not yet built:** the physics options of the reference, the magnetic field, the fast simulation
  models of `BeampipeFwdCut` and of the FCal frozen showers (their shower libraries are public, in
  `GroupData/LArG4ShowerLibData/MC23_v2` on `atlas.cern.ch`), the reading of EVNT with the event
  information and truth record of the hits file
  ([issues](https://github.com/nipscernlab/lorentzet/issues)). Until the frozen showers exist, the
  FCAL hits are those of the full Geant4 shower.

- **Random numbers** differ from Athena, so the hits are compared in distribution, never event by
  event.

When an entry here changes, the pull request that changes it updates this document.
