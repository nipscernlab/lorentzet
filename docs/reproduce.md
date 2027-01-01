# Reproducing lorentzet from scratch

This document is the recipe: how to rebuild everything lorentzet produces, and why each step is
done the way it is. Every place where lorentzet could not simply run Athena code is listed with the
Athena source that settles it, so that a later change of Athena release can be redone step by step.
Everything here needs no CERN account; [`SOURCES.md`](../SOURCES.md) lists every input.

The names are those of ATLAS. CVMFS is the CernVM File System, from which the software and the
public data are read. LAr is liquid argon; its calorimeters are the electromagnetic barrel (EMB),
the electromagnetic endcap (EMEC), the hadronic endcap (HEC) and the forward calorimeter (FCal,
FCAL in the code). ITk is the inner tracker, HGTD the high-granularity timing detector and PLR the
pixel luminosity rings. EVNT and HITS are the ATLAS files of generated events and of simulation
hits. ISF is the Integrated Simulation Framework of Athena, PMT a photomultiplier tube and LCG the
software stack of the LHC Computing Grid.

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
scripts/export_simulation_input.sh # inputs/extra_particles.txt, the accept list, inputs/envelopes.txt
scripts/export_cell_positions.sh # inputs/cell_positions.txt
scripts/generate_evnt.sh 3 3    # inputs/epos900311_3.EVNT.root
scripts/build.sh                # build/
tests/test_geometry.sh          # compares with the log of the reference
tests/test_lar.sh               # LAr hits
tests/test_tile.sh              # Tile hits
tests/test_hits_file.sh         # hits file
tests/test_evnt.sh              # EVNT input, against Athena on the same events
tests/test_looper.sh            # looper killer
tests/test_settings.sh          # settings read back from Geant4, properties against Athena
tests/test_inputs.sh            # damaged tables and outputs refused
tests/test_validate.sh          # acceptance rule of the validation
```

The validation against the reference (D43 to D47) adds:

```bash
scripts/generate_evnt.sh 1000 1                  # inputs/epos900311_1.EVNT.root
scripts/simulate_athena.sh inputs/epos900311_1.EVNT.root 1000 build/validation/athena.HITS.root
scripts/run.sh build/lorentzet-simulate --evnt inputs/epos900311_1.EVNT.root --events 1000 \
    --output build/validation/lorentzet.HITS.root
scripts/run.sh python scripts/validate.py --require-pass build/validation/athena.HITS.root \
    build/validation/lorentzet.HITS.root          # build/validation/result/
```

The same validation on the high-pT sample (D58) changes the input only:

```bash
scripts/generate_evnt.sh 1000 1 800831           # inputs/pythia800831_1.EVNT.root
scripts/simulate_athena.sh inputs/pythia800831_1.EVNT.root 1000 \
    build/validation/athena_hard.HITS.root
scripts/run.sh build/lorentzet-simulate --evnt inputs/pythia800831_1.EVNT.root --events 1000 \
    --output build/validation/lorentzet_hard.HITS.root
scripts/run.sh python scripts/validate.py --require-pass --output build/validation/result_hard \
    build/validation/athena_hard.HITS.root build/validation/lorentzet_hard.HITS.root
```

`scripts/check.sh` runs the steps of the first block and every other check; CI runs it on each pull
request, on a GitHub runner, so that recipe is exercised from scratch outside CERN every time. It
runs `scripts/validate.py` on 3 events only, where the acceptance rule is not applied. The two
validations take several hours of simulation each and are run by hand: `--require-pass` makes
`scripts/validate.py` fail when the acceptance rule does not pass, and the summaries and figures of
the runs that this document quotes are in [`docs/validation`](validation/).

## The reference

Athena 25.0.62: `Sim_tf.py` with `FullG4MT_QS`, geometry `ATLAS-P2-RUN4-05-00-00`,
conditions `OFLCOND-MC21-SDR-RUN4-05`, `preInclude Campaigns.MC23PhaseIISimulation`,
`postInclude PyJobTransforms.UseFrontier`, `preExec flags.IOVDb.UseCREST=False`, run 350000.
`scripts/simulate_athena.sh` runs it on any EVNT file. `scripts/lib/reference.sh` holds the
release, the tags, the run number and the container images once, with the function that every
script uses to enter a container with the release set up; a change of reference starts there.

Its input is minimum bias of EPOS LHC at 14 TeV, the job option of dataset 900311, generated with
`Gen_tf.py` of AthGeneration 21.6.65 and seed 3 (`scripts/generate_evnt.sh`). That EVNT file was
made with these public tools too, so the whole chain from the generator to the HITS file of the
reference can be redone outside the collaboration.

This is the configuration that ATLAS calls tag s4676. The tag is a name of the ATLAS production
database, which needs a login, so a person outside the collaboration cannot check that the two are
the same. Nothing here depends on it: the options above are public and complete, and where the code
or the documents name the tag they mean these options.

The second sample of the validation holds the events with high transverse momentum that the first
mostly leaves out: minimum bias of Pythia 8 with a jet, a photon or a B hadron with a lepton, the
job option of dataset 800831 (D43, D58). ATLAS mixes a low and a high transverse momentum sample in
its Run 4 pile-up; that they are these two datasets is not shown by a public document.

## Decisions

Each entry says what lorentzet does, why, and where in Athena the answer comes from. The numbers
are stable, so that commits and issues can refer to them.

### Inputs

#### D1

The geometry database is dumped through the configuration functions of DumpGeo, not its
command line. With no input file, the command line of DumpGeo resets the conditions tag, the run
and the campaign to Run 3 test values after reading the flags it is given (`DumpGeoConfig.py`,
`__main__`). `scripts/dump_geometry.sh` calls `configureGeometry` and `DumpGeoCfg` with the flags
of the reference. ([#12](https://github.com/nipscernlab/lorentzet/pull/12))

#### D2

The conditions time is set by the run override of the event selector. The LAr alignment is
read at initialisation only when IOVDbSvc knows the run, which it takes from
`EventSelector.OverrideRunNumber` (`IOVDbSvc.cxx`); `forceRunNumber` is not enough. The dump
configures `EventSelectorAthenaPool` with run 350000, lumiblock 1, time stamp 1 s, as the
reference does. ([#12](https://github.com/nipscernlab/lorentzet/pull/12))

#### D3

The PLR is added to the dump. `configureGeometry` leaves it out (commented lines), while
the reference simulates it; the script adds `PLR_GeometryCfg`, as `PLRGeoDetectorToolCfg` does.
([#15](https://github.com/nipscernlab/lorentzet/pull/15))

#### D4

The LAr alignment is exported and applied by lorentzet. GeoModelIO writes only the default
transform of an alignable node (`WriteGeoModel.cpp`, `getDefTransform`), so the database has no
alignment, while the reference moves EMB, EMEC and the barrel cryostat by up to 6 mm.
`scripts/export_lar_alignment.sh` reads `/LAR/Align` (tag `LARAlign-IOVDEP-01`) from its file on
`atlas-condb.cern.ch`. ([#12](https://github.com/nipscernlab/lorentzet/pull/12))

#### D5

The EMEC wheel parameters are exported with `toEMECData()`. The database keeps the 16
wheel shapes only by name (`LArCustomShape`); Athena builds them from six tables of `ATLASDD`,
which 25.0.62 reads through Frontier, having no local copy in its data path.
([#13](https://github.com/nipscernlab/lorentzet/pull/13))

### Build

#### D6

The Athena code is imported, not rewritten. `scripts/import_athena.sh` copies the files
it lists, one path of the Athena repository per line, from the public repository and applies the
patches of `third_party/athena/patches`, described in [`NOTICE`](../NOTICE), which replace what
the files need from a running Athena job. CI checks that `third_party/athena` is exactly what the
script produces.
([#13](https://github.com/nipscernlab/lorentzet/pull/13))

#### D7

The LAr shapes are built with `PORTABLE_LAR_SHAPE`, the switch Athena provides to build them
without Gaudi, but the polynomial fit of the wheels keeps ROOT, as in Athena, instead of the
Eigen fit of the portable build (patch 0001, `sincos_poly.cxx`).

#### D8

`CxxUtils/checker_macros.h` is included in every Athena file, because the portable LAr
headers use `ATLAS_NOT_THREAD_SAFE` without including it.

#### D9

The Athena log messages go through `PortableMsgStream`, Athena's own stream for builds
without Gaudi (`src/compat`).

#### D10

ROOT is linked through `root-config`, since lorentzet only uses its matrix decomposition
and the ROOT CMake package pulls in dependencies it does not need; the LCG packages are put on
the CMake path by `scripts/build.sh`, since asetup does not put XercesC, Eigen, CLHEP and Boost
there.

#### D11

The Geo2G4 assembly factory is never destroyed. Its destructor frees one Geant4 placement
twice; Athena keeps it in `Geo2G4Svc` for the whole job, and lorentzet until the process ends.

### Geometry

#### D12

The LAr alignment is applied as `LArAlignHelper::applyAlignments` does: each alignable
transform is found by the volume it places (the keys of `LArGeoAlgsNV`, `LArGeoBarrel`,
`LArGeoEndcap`, `LArGeoHec`, `LArGeoFcal`), its delta is set from the table, or cleared when the
table has no entry, which is the case of `FCAL_POS` and `FCAL_NEG`. All 20 keys are found once, and
a key of the table that matches no transform stops the program.
([#13](https://github.com/nipscernlab/lorentzet/pull/13))

#### D13

The world is built as `G4AtlasDetectorConstructionTool` builds it, not as the GeoModel
world: the `Atlas`, `MUONQ02`, `ITK` and `CALO` envelopes of `G4GeometryToolConfig.py` (Run 4
dimensions), the `Air` of `MaterialDescriptionTool` defined before the geometry, each detector
built from the tree tops of its manager as `Geo2G4Builder::BuildTree` does, and every logical
volume named after its detector as `LVNotifier` does (`LArMgr::LAr::EMB::STAC`). The regions and
the sensitive detectors depend on these names. The physical volumes keep the names the builder
gives them (`LArBarrel`), as `G4GeometryNotifierSvcCfg` of the reference leaves `PVNotifier` off;
the field managers and the stacking action read them.
([#15](https://github.com/nipscernlab/lorentzet/pull/15),
[issue #36](https://github.com/nipscernlab/lorentzet/issues/36))

#### D14

The PLR tool builds nothing of its own: the PLR description places it inside the
`ITkPixelDetector` envelope (reference log), so it is converted with ITkPixel. This is an
inference from the log and the database. ([#15](https://github.com/nipscernlab/lorentzet/pull/15))

#### D15

The regions, cuts and voxel densities are those of `ATLAS_RegionCreatorListCfg` and
`VoxelDensityTool` for the flags of the reference, with the volumes found by exact name as
`RegionCreator` does. The test compares their messages with the reference log.
([#16](https://github.com/nipscernlab/lorentzet/pull/16))

### Tile hits

#### D16

The Tile lookup is exported by running the Athena builder. The Tile sensitive detector
maps each scintillator to its cell with `TileGeoG4LookupBuilder`, which reads the Tile tables of
the geometry database, `TileDetDescrManager` and `TileID`. `scripts/export_tile_lookup.sh` runs
that builder of Athena 25.0.62 (exported by `libAtlasGeant4Lib`) and writes its sections, samples,
cells, the cell of each scintillator, the PMT counts of C10, D4 and E5, the compact identifier of
the 9856 Tile PMTs (each checked against `TileID::pmt_id`) and the U-shape of `TileDetectorTool`.
Patch 0004 makes the builder load that table; the loader repeats the last steps of the Athena
build (`ScinToCell`, `AddModuleToCell`) and stops if the scintillator to cell map differs from the
table.

#### D17

The Tile sensitive detector and calculator are imported unpatched. `src/compat` replaces
the Athena and Gaudi interfaces they include: the service base with its properties and handles,
`StoreGateSvc` and `TileID` from the table, `IGeoModelSvc` and `TileDetectorTool` for the U-shape,
`PathResolver` through `DATAPATH` (where Athena finds `TileAttenuation.dat` and
`TileOpticalRatio.dat`), the hit collections of the event, `AtlasHitsVector`, `CLASS_DEF` and a
`TileCablingService` that throws in the functions the simulation does not call. The calculator
takes the properties of `TileGeoG4SDCalcCfg` for collisions (`OutputCollectionNames` `TileHitVec`,
`DoCalibHitParticleID` off) and its declared defaults otherwise; it reports the same Birks
constants as the reference log.

#### D18

One lookup for the job. Athena makes a new `TileHitVectorBuilder` and lookup for every
event and never frees the old cells; `ResetCells` returns the lookup to its initial state at the
end of every event, so lorentzet makes them once.

#### D19

Temporary files go to `build/tmp`. The Geant4 of the release is built with link-time
optimisation, and linking a program with its physics writes more temporary data than the `/tmp` of
a contained apptainer session holds.

#### D20

The physics list is `FTFP_BERT_ATL` from `G4PhysListFactory`, as in Athena, with the
neutron time cut (D48), the electromagnetic Geant4 commands (D49), the stacking action (D50), the
default production cut (D51), the physics options (D52), the magnetic field (D53) and the fast
simulation (D54) of the reference.

### LAr hits

#### D21

The LAr data of the calculators is exported by running the Athena services. The LAr
sensitive detector and calculators read the identifier helpers (`CaloIdManager`), the LAr detector
parameters (`LArGeo::RAL`), the HEC blocks of `HECDetectorManager`, the FCAL tube map
(`FCAL_ChannelMap`) and three tables of the geometry database (`EmecSamplingSep`, `EmecGeometry`,
`PresamplerPosition`). `scripts/export_lar_tables.sh` builds the LAr geometry with Athena 25.0.62
and writes them: the 173 312 EM, 5 632 HEC and 3 524 FCAL cells, each with its compact identifier
and checked to round trip through `channel_id`; the parameters that the EMB calculators read; the
HEC blocks and radial segments; the 30 685 FCAL tubes in the order of their copy numbers; the rows
with the keys the calculators use. That job does not read the LAr alignment, which these data do
not depend on (D4 covers it).

#### D22

The cell identifiers come from the exported table (importing `CaloIdentifier` with its dictionary
gives the same numbers at a much larger cost). The helpers of the reference run without checks
(`do_checks` is 0 in the export), so for fields that make no cell Athena would still pack an
identifier, while lorentzet throws `LArID_Exception` and the sensitive detector drops the hit.
lorentzet counts these cases; the test requires none.

#### D23

The LAr calculators and sensitive detector are imported unpatched. `src/compat` adds the
interfaces they include: services found by name and interface, as Gaudi does, property update
handlers called once the component is made and before it is initialised, as Gaudi calls them when
the job options set the property (the EMEC calculators choose their wheel this way), the rows of
the geometry database, `DecodeVersionKey`, `LArGeo::VDetectorParameters`, `CaloIdManager` and the
HEC manager from the tables, and `AthenaHitsVector`. `FCAL_ChannelMap` is the Athena class,
filled with its `add_tube` from the table and checked tube by tube. `LArG4Identifier` is built
without ROOT, with `LARG4NOROOT`, as Athena builds it.

#### D24

The LAr high voltage of the conditions database is not provided. The reference runs the
four calculators with it off (`EMBHVEnable`, `EMECHVEnable`, `HECHVEnable`, `FCALHVEnable`); the
EMEC calculators read their high voltage map from file (`HVEMECMap_v02.dat`). The managers that
the switched off code names are declarations whose members throw.

#### D25

The calculators take the properties of `LArG4SDToolConfig` with `CalibrationRun` off, the
setting of the reference log: the Birks constant 0.0486 of the HEC and FCAL, the out of time cuts
of 300 ns in the EMEC and 2.5 ns in the FCAL, the wheel and side of each EMEC calculator, the FCAL
module of each FCAL calculator, the default charge collection correction of the EMEC; the other
properties keep their declared defaults. The maps come from `ReleaseData/v20` through
`ATLASCALDATA`, as in the reference log, and the calculator messages are those of that log.

#### D26

The hit collections of an event are opened before Geant4 processes it, in the primary
generator action, with one collection map for the LAr and the Tile. Geant4 initialises the
sensitive detectors before the begin of event action of the user, and Athena opens the
collections before it hands the event to Geant4, so each LAr sensitive detector registers its
part of the collection in the order of the tools, as in Athena.

### Hits file

#### D27

The hits file keeps the persistent classes and branch names of the ATLAS HITS files. The
classes `LArHitContainer_p2`, `TileHitVector_p1` and `TileHit_p1` come unpatched from the Athena
headers of `LArSimEventTPCnv` and `TileSimEventTPCnv`, and their ROOT dictionary is made by
`genreflex` with the class identifiers of the Athena selection files, as Athena makes it. Their
versions and checksums are those of the HITS file of the reference, and the branches are named as
there, the class name and the collection name joined by an underscore.

#### D28

The Athena converters fill them, unpatched. `LArHitContainerCnv_p2` sorts the hits by the
`CaloCell_ID` hash of their cell, stores each hash as the difference from the previous one, packs
the energies to 18 bits and the times to 16 bits with the `Compressor` of `CxxUtils`;
`TileHitVectorCnv_p1` copies the Tile hits. `src/compat` gives them the conversion functions of
`TPTools` and a `CaloCell_ID` from the LAr tables: `CaloCell_Base_ID::initialize` numbers the
cells of `LArEM_ID`, `LArHEC_ID` and `LArFCAL_ID` one after the other, each from the end of the
previous one, so the hash of a cell is its hash in its helper plus the cells of the helpers
before. The Tile and mini FCAL cells come after the LAr ones and no LAr hit reaches them. The hash
ranges of the reference HITS file are the same (EM below 173 312, HEC from 173 312, FCAL from
178 944 to 182 467).

#### D29

Each class is split into one branch per member (so that the hits read in Python without ROOT). The
ATLAS files write each collection whole (split level 0), and uproot 5.6 reads neither those LAr nor
those Tile branches; split level 99 is read by uproot and by ROOT under the same class and branch
names. A ROOT reader of ATLAS HITS files reads the lorentzet files; a reader written with uproot for
the lorentzet files does not read the ATLAS files.

#### D30

The tree and its settings are those of the reference file, without the POOL bookkeeping.
`CollectionTree`, titled as its name, LZMA compression at level 1 (ROOT setting 201), baskets
flushed every 10 events. The trees that only Athena reads (`##Params`, `##Links`,
`POOLContainer`, `POOLContainerForm`, `POOLCollectionTree`, `MetaData`) are not written, since
opening the file in Athena is not an aim of lorentzet (issue #7).

#### D31

Only the calorimeter collections and, from an EVNT file, the input of the event are
written. In Athena the event information (`EventInfo`) and the truth record (`TruthEvent`) of
the HITS file come from the input EVNT, so a run of the particle gun has neither (D40). The other
collections of the reference file are of other detectors (ITk, HGTD, PLR, muon chambers), of
track records at the calorimeter and muon system boundaries (`CaloEntryLayer`, `MuonEntryLayer`,
`MuonExitLayer`) or of truth jets.

### EVNT input

#### D32

The EVNT file is generated with the release with which its author tested the job option. `Gen_tf.py`
of AthGeneration 21.6.65, in the CentOS 7 container of ATLAS, with the job option of dataset 900311
from the `MCJobOptions` area of CVMFS, unchanged (`scripts/generate_evnt.sh`). The release is the
one in the `log.generate.short` that the author of merge request 1094 of
`atlas-physics/pmg/mcjoboptions` committed in April 2021 with the job option, as the log of the
author's own test; that the production of the official EVNT files used it as well is an inference,
since only AMI, which needs a login, shows the release of a production. That log is of a test at 13
TeV; the events here are generated at 14 TeV, the energy of Run 4. With AthGeneration 23.6.69, 40 of
1040 events fail the energy balance of `TestHepMC` and a job of 1000 events stops below the
efficiency of 98% that `Gen_tf.py` demands; with 21.6.65 none fails.

#### D33

The generator events are read with the Athena converters, unpatched. The EVNT files of
AthGeneration 21.6 hold HepMC2 events in `McEventCollection_p5`, which `McEventCollectionCnv_p5`
of `GeneratorObjectsTPCnv` in Athena 25.0.62 turns into HepMC3 events, as the reference does with
its input; the truth record of the HITS files is `McEventCollection_p6`, read with
`McEventCollectionCnv_p6`. Both use HepMC3 3.3.1 and HepPDT 2.06.01 of the LCG release of Athena.
The ROOT dictionary is made with `HEPMC3` defined, as Athena makes it, or the checksum of
`GenEvent_p6` is not that of the files (523694915). The converters run in their pile-up mode,
which allocates the events with `new` instead of the `DataPool` of Athena, so that the
collection owns them; the events are the same. Writing an event to `McEventCollection_p6` and
reading it back gives the same particles and vertices (`lorentzet-read-evnt --round-trip`),
except the masses of massless particles, which the converter keeps in single precision.

#### D34

The event information is read without Athena and set as the simulation sets it. In an
EVNT file of AthGeneration 21.6 it is `EventInfo_p4`; its members are read through the streamer
information of the file (`TTreeFormula`) and copied as `EventInfoCnv_p4` of `EventTPCnv` and
`EventInfoCnvTool` of `xAODEventInfoCnv` copy them into `xAOD::EventInfo`: the identifiers of the
event, the type bits, the generator fields only for simulation, and the pile-up from the lumi
flags, which an EVNT file leaves empty. The channel number and generator event number of those
files are zero, and `EventInfoCnv::massageEventInfo` of `EventAthenaPool`, in a job that modifies
the event identifiers as the simulation does, sets them to the run number of the file (900311)
and to the event number. In a HITS file the static members of `xAOD::EventAuxInfo_v3` are read
through the streamer information as well and the dynamic ones from their branches. The run
number, lumiblock and time stamp then become 350000, 1 and 1, and the beam spot fields those of
D35, as the HITS file of the reference holds them; the event number and the generator weights
stay those of the EVNT file.

#### D35

The beam effects are the Athena tools, with the beam spot and the random numbers of the
reference. `BeamEffectsAlg` runs `GenEventValidityChecker` and `GenEventVertexPositioner` with
`VertexBeamCondPositioner` (simple time smearing, width 0.175 ns), configured as in the reference
and unpatched. The beam spot is that of `/Indet/Beampos` in `OFLCOND-MC21-SDR-RUN4-05` for run
350000: centre at the origin, widths 0.012, 0.012 and 50 mm, no tilt. lorentzet keeps these
numbers in `src/lorentzet/input/BeamEffects.cxx`, as the reference prints them in its log, and
`tests/test_evnt.sh` checks them on every pull request against Athena reading the conditions
through the public Frontier servers. The random numbers come from the dSFMT engine of
AthenaExternals, seeded as `RNGWrapper::setSeed` of AthenaKernel seeds it for MC21 (from the
tool name, the event number and the run number), so each event gets the vertex of the reference.

#### D36

The truth record is taken as `ISF_SimKernelMT` takes it. A shadow copy of the event gets
the patch of the quasi-stable particles (`ZeroLifetimePositioner`); `TruthPreselectionTool`, with
the filters of D37 and `GenParticleSimQuasiStableFilter`, selects the truth record from it; the
converter takes the predefined decays from the shadow copy, and the patch is removed from the
truth record after Geant4.

#### D37

The filters and the converter of ISF are the Athena code, configured as in the
reference. `ISF_InputConverter` keeps the quasi-stable particles, uses the shadow event and
does not take the generated mass. Its filters are the accept lists `G4particle_acceptlist.txt`
and that of the extra particles, the position filter over the regions 1 to 5 of the envelopes,
the eta filter to |eta| 6 within a radius of 30 mm and `GenParticleInteractingFilter`. The
particles that pass go to Geant4 through `ISF_to_G4Event`, with the masses of Geant4, as there.

#### D38

The envelopes come from the configuration of Athena. The geometry database has no
envelope tables, so `EnvelopeDefSvcCfg` of the reference uses its Python fallback;
`scripts/export_simulation_input.sh` writes those values to `inputs/envelopes.txt`, the same as in
the configuration of the reference job.

#### D39

The extra particles of the reference are added to Geant4 in every run.
`ExtraParticlesPhysicsTool` of Athena, with the 522 particles that `PDGHelpers` of Athena lists
for the reference, exported by `scripts/export_simulation_input.sh` with their accept list, the
same as in the reference job. The quasi-stable particles need them. The other physics options of
the reference are in D52.

#### D40

The hits file of an EVNT run holds the input of each event. The truth record in
`McEventCollection_p6_TruthEvent`, written by the Athena converter and split as the hits (D29),
with the classes, versions and checksums of the Athena file. The event information in plain
branches `EventInfo_<field>`, one per field of D34, instead of the `xAOD::EventInfo` classes, so
that uproot reads it. The names of the generator weights, which Athena keeps in the metadata of
the file, are not written.

#### D41

The truth record holds the particles of the generator and those of the simulation
(D55). The truth jets and the `TruthPreselection` and `TruthPileupParticles` collections are not
written.

#### D42

CI checks the input against Athena on the same events. `scripts/check.sh` generates
`inputs/epos900311_3.EVNT.root`, 3 events of seed 3, and `tests/test_evnt.sh` simulates them with
Athena (`scripts/simulate_athena.sh`, about 5 minutes and 3 GB) and with lorentzet, and requires the
same event information, first vertex and generator particles, and the same class layouts.

### Validation against the reference

#### D43

The validation simulates the same 1000 events with both simulations. The EVNT file of
seed 1 (`scripts/generate_evnt.sh 1000 1`) goes through `scripts/simulate_athena.sh`, with the
configuration of the reference, and through `lorentzet-simulate`; each runs in one process with
one thread, the one after the other.

#### D44

The quantities are those of `CaloHitAnalysis`, with three histograms added. `CaloHitAnalysis` of
`HitAnalysis` in Athena 25.0.62 is the algorithm with which ATLAS looks at the calorimeter hits when
it validates the simulation. `scripts/validate.py` fills its one-dimensional histograms with its
binning and its rules: one entry per LAr hit at the position of its cell, one per Tile hit with the
energies and the times of its time bins summed, the auxiliary Tile cells left out. The cell
positions come from `scripts/export_cell_positions.sh`, which builds them as `CaloHitAnalysisCfg`
does, with no LAr alignment. Its two-dimensional histograms are not compared: the position in x, y
and z, the map in eta and phi, the time against the energy, and the correlations of the energy with
the position. The three added are the time of the hits to 50 ns and to 1 µs and the energy of each
cell summed in an event. Added per sampling: the hits and the energy of each event, the energy of
each cell summed in an event, and the time of each LAr hit and of each Tile time bin, with the
fraction later than 150 ns; the sum of the times of a Tile hit, which `CaloHitAnalysis` takes, is
not a time.

#### D45

The comparison passes when no test falls below 0.05 over the number of tests. Athena
gives no rule that applies: its simulation tests compare two files exactly, with the same seeds
(`acmd.py diff-root`), and DCube applies binned tests to each histogram. The binned Kolmogorov
test of `TH1::KolmogorovTest` takes every hit as independent, and the hits of one shower fall
together, so `scripts/validate.py` does not use it. Its tests use that the two files hold the same
EVNT events in the same order
([issue #44](https://github.com/nipscernlab/lorentzet/issues/44),
[issue #48](https://github.com/nipscernlab/lorentzet/issues/48)):

- each pair of histograms gets a probability with the event as the unit: a permutation swaps the
  two members of each pair of events with probability one half, and the probability is the
  fraction of 10000 permutations, of seed 1 and with the measured arrangement counted, whose
  Kolmogorov distance between the summed histograms is at least the measured one;
- the ratio of the means of the hits and of the energy of each sampling, lorentzet over Athena,
  carries the error for paired events, the standard error of the candidate minus the ratio times
  the reference, event by event, over the mean of the reference, and gets the two-sided normal
  probability of its departure from one. On the 1000 events the paired error is 0.24 (hits) and
  0.41 (energy) of the error of independent samples, in the median.

- the histograms of the energy, the position and the time of the hits and of the energy of each cell
  get the same probability for each calorimeter on its own. In the sum of the calorimeters the Tile
  has 1 to 2 % of the hits, so the histograms of all the hits hardly see it
  ([issue #72](https://github.com/nipscernlab/lorentzet/issues/72)).

These are 95 tests on the events of the validation: the 12 histograms of all the hits (D44), 7 of
them again for each of the 5 calorimeters, and the 2 ratios of each of the 24 samplings. The
comparison passes when none has a probability below 0.05/95, so that a simulation equal to the
reference fails about once in twenty. A histogram or a sampling that only one of the files fills
counts too, with the probability that all its events fall in the same file by chance. The rule
applies from 1000 paired events up, the summary ends with the verdict, and `--require-pass` makes
the script fail without it. `scripts/validate.py` stops if the two files do not hold the same
events, by the number of each event and its generator particles in the truth record. The two-sample
Kolmogorov test of each quantity per event stays in the summary as information, since it does not
use the pairing. With this rule lorentzet passes on both samples (smallest probability 0.028 and
0.0062), and so does the reference against itself with other random numbers (0.012,
[`docs/validation`](validation/README.md)). The control is:

```bash
scripts/simulate_athena.sh inputs/epos900311_1.EVNT.root 1000 \
    build/validation/control.HITS.root Geant4Control
scripts/run.sh python scripts/validate.py --require-pass --output build/validation/result_control \
    build/validation/athena.HITS.root build/validation/control.HITS.root
```

The rule sees a real difference: with the 60 tests that leave out those of each calorimeter,
lorentzet without the fast simulation of the reference (D54) failed in 23.

The 60 tests were fixed on 2026-12-28, when the comparison on the EPOS LHC sample had been seen and
that on the Pythia 8 sample (D58) had not been made, so for them the second sample is an independent
confirmation. It is not one for the 35 tests of each calorimeter, added on 2026-12-31 after they had
been tried on both samples; lorentzet then simulated both again, with other random numbers (D59).

#### D46

The time per event excludes the initialisation. For Athena it is the average that
`ISF_Kernel` reports at the end of the job; for lorentzet the mean interval between the last
lines of consecutive events in its output, written line by line (`stdbuf -oL`) and stamped as it
comes. Both run on the same machine, alone on it.

#### D47

The HITS files of Athena are read with ROOT. Their branches are unsplit, which uproot
does not read, so `scripts/validate.py` reads both files with ROOT in the environment of Athena
25.0.62 (`scripts/run.sh`), where `TileHit_p1`, whose members are private, is read at the
offsets that ROOT gives for them. The hits files of lorentzet stay readable with uproot alone.

### Physics options

#### D48

Neutrons are killed 150 ns after the start of the event, with no energy cut. The
reference sends `/physics_engine/neutron/timeLimit 150 ns` once the physics is built:
`Sim.NeutronTimeCut` is 150 ns and `Sim.NeutronEnergyCut` is -1 in `SimConfigFlags.py`, and
`PhysicsListSvc::SetPhysicsOptions` turns the first into the command and skips the second.
lorentzet sends the same command after `G4RunManager::Initialize` and stops if Geant4 refuses it.
([issue #24](https://github.com/nipscernlab/lorentzet/issues/24))

#### D49

The electromagnetic Geant4 commands of the reference are sent before the initialisation.
`G4AtlasAlg` sends `Sim.G4Commands` before it initialises the run manager: the
`/run/verbose 2` of `SimConfigFlags.py`, and `/process/em/applyCuts true`,
`/process/em/UseGeneralProcess true` and `/process/em/useWoodcockTracking EMEC`, added by
`enableG4Optimizations` (`SimulationConfig/G4Optimizations.py`), which `Campaigns/PhaseII.py`
calls. lorentzet sends the last three in the same place and leaves out the first, which only sets
the output. Woodcock tracking is a command of the Geant4 of the release, patched by ATLAS.
With the last two commands, `enableG4Optimizations` adds the user action `FixG4CreatorProcess`
(`FixG4CreatorProcessToolCfg` in `Sim.OptionalUserActionList`): the general process and the Woodcock
tracking stand for the photon processes, and the action gives each secondary of a photon the
process that made it as its creator. `ISFUserActionSvcCfg`
(`G4AtlasServices/G4AtlasUserActionConfig.py`) puts it after the default actions, so lorentzet runs
the file of Athena, unpatched, after the looper killer (D56). No code of lorentzet reads the creator
process, and the hits files of the tests are the same with and without the action.
([issue #25](https://github.com/nipscernlab/lorentzet/issues/25))

#### D50

New tracks go through the stacking action of the reference. `AthenaStackingAction` of
Athena, configured as `AthenaStackingActionToolCfg` (`G4UserActions/G4UserActionsConfig.py`) does
it for an ATLAS geometry in an ISF job, kills neutrinos and photons below 50 eV, and plays the
Russian roulette of `enableNeutronRussianRoulette` and `enablePhotonRussianRoulette`
(`SimulationConfig/G4Optimizations.py`): of the neutrons below 2 MeV, and of the photons below
0.5 MeV created in a physical volume whose name starts with `LAr`, nine in ten are killed and the
rest go on with weight 10. The LAr and Tile calculators of Athena multiply the energy of each
step by the weight of its track, so the energy stays right on average. lorentzet builds the file
of Athena, patched only to leave out what an ISF job skips (`NOTICE`). Since the physical volumes
keep the names of the builder (D13), six volumes of the barrel cryostat (its walls, ears, legs and
`Total LAR Volume`) do not start with `LAr`, and the photons created in them are not played, as
in the reference. The roulette draws from the engine of the event (D59).
([issue #32](https://github.com/nipscernlab/lorentzet/issues/32))

#### D51

The default production cut is 1 mm, as in the reference. `PhysicsListSvcCfg`
(`G4AtlasServices/G4AtlasServicesConfig.py`) sets `GeneralCut` to 1, in the internal unit of
length, and `PhysicsListSvc::SetPhysicsOptions` passes it to `SetDefaultCutValue` once the physics
is built; lorentzet does the same at the same point, in place of the 0.7 mm of the physics list.
The regions with cuts of their own keep them (D15); the others, and the proton cut of every
region, take the 1 mm. ([issue #26](https://github.com/nipscernlab/lorentzet/issues/26))

#### D52

The physics options of the reference are registered in its order. `PhysicsListSvcCfg`
gives the reference, a quasi-stable particle simulation, three physics options, and
`PhysicsListSvc::CreatePhysicsList` registers them by type: the extra particles
(`ExtraParticlesPhysicsTool`), multiple scattering and ionisation for the particles of
`G4EMProcessesPhysicsToolCfg` (`G4EMProcessesPhysicsTool`, PDG code 5132, the Ξb⁻ and its
antiparticle) and the step limiter for every particle (`G4StepLimitationTool`). lorentzet builds
the files of Athena unchanged and registers the three in the same order.
([issue #27](https://github.com/nipscernlab/lorentzet/issues/27))

#### D53

The magnetic field is that of the reference. `StandardFieldSvc` of Athena reads the map
`MagneticFieldMaps/bfieldmap_7730_20400_14m.root` through `DATAPATH`, at the nominal currents of
7730 A and 20400 A, as `StandardFieldSvcCfg` leaves it. The field managers are those of
`ATLAS_FieldMgrListCfg` (`G4AtlasTools/G4FieldConfig.py`), in its order: the global one with the
tight muon stepping (`TightMuonsATLASFieldManager`), then those of the beam pipe, of the ITk, of
the muons only in the calorimeter (the physical volume `LArBarrel`, D13) and of the muon system,
each with the stepper `AtlasRK4` and the accuracy values of that file. lorentzet builds the files
of Athena unchanged and attaches the managers once the sensitive detectors exist, as
`G4AtlasDetectorConstructionTool::ConstructSDandField` does.
([issue #28](https://github.com/nipscernlab/lorentzet/issues/28))

#### D54

The fast simulation is that of the reference. `FastSimulationToolListCfg`
(`G4AtlasTools/G4AtlasToolsConfig.py`) gives the reference four models, since it simulates with
`BeamPipeSimMode` `FastSim` and `LArParameterization` `FrozenShowersFCalOnly`. In its order:
`SimpleFastKiller` kills every particle that enters the region `BeampipeFwdCut`.
`FCALFastShower` and `FCAL2FastShower` replace electrons, photons and neutrons of low energy in
the regions `FCALPara` and `FCAL2Para` with frozen showers. `DeadMaterialShower` kills the
electrons, photons, neutrons and charged pions below 1 TeV beyond |z| = 5698 mm in the region
`DeadMaterial`. The frozen showers come from the six libraries of `LArG4ShowerLibSvcCfg`
(`GroupData/LArG4ShowerLibData/MC23_v2`), which `LArG4ShowerLibSvc` finds through `CALIBPATH`.
The energy limits of the configuration are numbers in MeV, the internal unit: electrons from
3 MeV in FCAL1 and 1 MeV in FCAL2 up to 1 GeV, photons up to 10 MeV and neutrons up to 100 MeV.
`FastSimulationConstructorTool` adds the fast simulation process to every particle after the
physics options, as `PhysicsListSvc::CreatePhysicsList` does. The models are made after the
sensitive detectors and before the field managers, as in
`G4AtlasDetectorConstructionTool::ConstructSDandField`. lorentzet builds the files of Athena with
one patch (`NOTICE`): of the sensitive detectors of the frozen showers it keeps the FCAL one, the
only one the reference uses, which writes to `LArHitFCAL` like the FCAL sensitive detectors. That
detector reads the position and the tube of each FCAL module from `FCALDetectorManager`.
lorentzet reads them from the Geant4 volumes of the module absorbers, built from the same GeoModel
tree with the same LAr alignment. `tests/test_geometry.sh` checks them against the values of
Athena (`tests/reference/fcal_modules.txt`, written by `scripts/export_fcal_modules.sh`).
([issue #39](https://github.com/nipscernlab/lorentzet/issues/39))

### Simulation truth

#### D55

The simulation truth is that of the reference. `ISFFullUserActionSvcCfg`
(`G4AtlasServices/G4AtlasUserActionConfig.py`) gives the simulator `FullG4MT_QS` of the
reference the track processor `TrackProcessorUserActionFullG4` and the truth user action
`MCTruthUserAction` of `ISF_Geant4Tools`, before its default actions. In an ISF job these replace
`AthenaTrackingAction` and `MCTruthSteppingAction`, which `getDefaultActions` adds only outside
ISF. The track processor attaches to each track the generator particle it comes from and
classifies it. The truth user action gives the primaries and the registered secondaries an
`ISFTrajectory` (`SecondarySavingLevel` 2), which hands each step with secondaries to the truth
service as a `Geant4TruthIncident`. The truth service is that of `MC15aPlusTruthServiceCfg`, the
truth strategy of the reference: `TruthSvc` with the strategy groups `GroupID_MC15`,
`GroupIDHadInt_MC15`, `GroupCaloMuBrem` and `GroupCaloDecay_MC15` of `GenericTruthStrategy`, in
that order, partial vertices, end vertices forced in the inner detector, quasi-stable particles
included and not overwritten, since the reference uses the shadow event. `LegacyBarcodeSvc`
numbers the particles of the simulation from 200001 and its vertices from -200001, restarted at
each event after the largest barcodes of the generator, as `ISF_SimKernelMT` does before the
input converter; lorentzet does it right after the converter, which does not use the barcodes.
The actions run in the order of the user action service of the reference, through
`G4AtlasEventAction`, `G4AtlasTrackingAction` and `G4AtlasSteppingAction` of `G4AtlasServices`,
and the event is written after them. The track processor is configured for the Run 4 geometry
without the cavern (`TruthVolumeLevel` 1, `IsITkGeometry`) and with the GeoID service of the
input (D37). Its entry layer tool, which fills the track records of D31, is replaced by one that
records nothing. The files of Athena are built unpatched; `src/compat` replaces the entry layer
interface without the track record classes and the particle broker, which the actions include but
do not use. The barcode service needs TBB, taken from the LCG release of Athena 25.0.62. The
truth record goes to the hits file with the converter of D40. `lorentzet-read-evnt --truth
--simulation` and `scripts/read_hits.py --simulation` print the vertices and particles of the
simulation of an ATLAS and of a lorentzet file.
([issue #21](https://github.com/nipscernlab/lorentzet/issues/21))

### Looper killer

#### D56

Tracks that loop are stopped as in the reference. `getDefaultActions`
(`G4AtlasServices/G4AtlasUserActionConfig.py`) ends the default user actions of the reference with
`LooperKillerToolCfg` (`G4UserActions/G4UserActionsConfig.py`), which keeps the defaults of
`LooperKiller`: a track that reaches 1000000 steps gets 100 more steps of verbose Geant4 output
and is killed, and the event is aborted. lorentzet builds the file of Athena, unpatched, and runs
it after the stepping action of the track processor (D55), as the user action service of the
reference does; with the particle gun it is the first stepping action. An aborted event makes
`ProcessEvent` of the run manager of the reference return the abort, the transport tool of the ISF
then returns a failure and the job stops. lorentzet does not write the aborted event, ends the run
there and exits with an error that names the event. `src/compat` gives the message service and
the event store handle that the file names; the handle reads the `EventInfo` only when the action
is set to flag an error (`SetError`), which the reference does not do. At the end of the run
lorentzet prints the number of killed tracks, as `LooperKillerTool` does in its report. The
option `--looper-max-steps` of `lorentzet-simulate` sets the step limit; its default is that of
the reference, and only `tests/test_looper.sh` lowers it, to make the action fire.
The same function of Athena also adds `G4TrackCounterTool`, which only counts tracks for the log and
does not change the simulation; lorentzet does not have it.
([issue #42](https://github.com/nipscernlab/lorentzet/issues/42))

### ITk alignment

#### D57

The ITk is not aligned, as in the reference. The reference requests the folder
`/Indet/Align` (`ITkPixelAlignmentCfg`, `ITkStripAlignmentCfg`, `PLR_AlignmentCfg`) and never
retrieves it. `ITkPixelDetectorTool` and `ITkStripDetectorTool` take `Alignable` from
`ITk.Geometry.isAlignable`, `False` by default (`InDetConfig/ITkConfigFlags.py`), which
`Campaigns.MC23PhaseIISimulation` and the arguments of the job leave as it is; with it false,
`ITk::PixelDetectorTool::create` and `ITk::StripDetectorTool::create` register no alignment
channel, `PLRDetectorTool` registers none in any case, and the HGTD configuration has no
alignment. The log of the reference ends with the warning
`Folder /Indet/Align is requested but no data retrieved`, while `/LAR/Align` is retrieved.
lorentzet therefore applies the LAr alignment only (D4, D12), and `tests/test_evnt.sh` checks
those lines of the log of the reference.
([issue #46](https://github.com/nipscernlab/lorentzet/issues/46))

### High-pT sample

#### D58

The validation runs on a high-pT sample too. The job option of dataset 900311 keeps the events
without a jet above 35 GeV and without a photon above 8 GeV; the job option of dataset 800831,
`mc.Py8EG_minbias_inelastic_highjetphotonlepton.py`, keeps mostly the others (an event with a B
hadron and a lepton but no such jet or photon can enter both): minimum bias of Pythia 8 with the A3
tune and a jet above 35 GeV, a direct photon above 8 GeV or a B hadron with a lepton.
`scripts/generate_evnt.sh 1000 1 800831` generates it as it does the first sample (D32): the job
option from the `MCJobOptions` area of CVMFS, unchanged, with AthGeneration 21.6.65, the release in
the `log.generate.short` that the author of the job option committed with it to
`atlas-physics/pmg/mcjoboptions`. The filter keeps 1000 of 288381 events, an efficiency of 0.35 %,
and the generation takes about 80 minutes on one core. Both simulations then run on the same 1000
events (D43), at about 14.5 s per event each, and the acceptance rule is that of D45, unchanged.
These events put 3 to 8 times the energy of the first sample in each sampling, so the second
validation tests the showers of high energy, which the first one seldom has.
([issue #50](https://github.com/nipscernlab/lorentzet/issues/50))

### Random numbers

#### D59

Geant4 is seeded for each event, as in the reference. `G4TransportTool::setupEvent` of
`ISF_Geant4Tools` hands Geant4 the engine of its stream, `Geant4`, a dSFMT engine that
`RNGWrapper::setSeed` seeds from the name of the stream and the event and run numbers.
`lorentzet-simulate` does the same with the Athena code before each event, with the run of the
reference, 350000; the events of the particle gun are numbered from 1. An event therefore does not
depend on the ones before it: `--skip-events` simulates it on its own, and a file can be split among
jobs. `--seed` gives the offset of `RNGWrapper::setSeedLegacy`, which is 0 in the reference; another
value gives the same events other random numbers.

The vertex (D35) and these numbers come from the event number alone, and `Gen_tf.py` numbers the
events of every file from 1. Files made with other seeds but the same numbers would have the same
vertex in event N, so `scripts/generate_evnt.sh` takes the first event number and passes it on as
`--firstEvent`.
([issue #72](https://github.com/nipscernlab/lorentzet/issues/72))

### Checks of the inputs and of the configuration

#### D60

Each table of `inputs/` ends with `# end N`, where N is the number of lines before it. The scripts
write a table under another name and rename it once it is complete, and the program refuses one
without that line or with another count, so an export that stopped halfway cannot give hits from
part of a table. The program also fails if a hit has no cell in the tables. It writes the hits to
`FILE.part` and gives the file its name only when the whole job succeeds, so a job that fails leaves
no short file under the name of the output, and keeps the one that was there.

The Athena components keep the defaults of their code for what lorentzet does not configure, while
in Athena the Python configuration may set a property to something else. The numbers, strings and
lists that the components hold, 349 properties of 45 components, were therefore read from the job of
the reference and compared with those of lorentzet: all of them agree (`tests/test_settings.sh`). A
property that lorentzet configures and no component declares now stops the program, as in Gaudi.
Six Athena tools have no counterpart in lorentzet, which does their work in its own code: the
stacking action, the transport tool that seeds Geant4 and the four LAr sensitive detector tools. The
48 properties of them that lorentzet follows are compared in the same way.
([issue #72](https://github.com/nipscernlab/lorentzet/issues/72),
[issue #76](https://github.com/nipscernlab/lorentzet/issues/76))

## Known differences and open checks

- Overlaps: the `LArMgr` envelope out of `CALO` by 7.3 cm, `Muon::MuonSys` out of `MUONQ02`
  by 1 cm and 2 µm between `ITkPixel` and `HGTD` follow from the Athena configuration, and the
  reference has them too. Its log runs no overlap check, so `scripts/check_overlaps_athena.sh` adds
  the `VolumeDebugger` user action of Athena (`G4DebuggingTools`) to the simulation of one event
  of the reference job and lists what it reports, with the 1000 points per volume and the zero
  tolerance of `lorentzet-geometry --overlaps`. On 2026-12-29 it checked 1 024 701 placed volumes
  in 22 minutes and reported the three envelope overlaps (the one of `Muon::MuonSys` by at least
  6.2 mm; the depth is that of the deepest of the 1000 points) and, inside the LAr, the same 126
  overlaps as `lorentzet-geometry --overlaps LArMgr::`, in the same 11 volumes with the same count
  in each. The action removes the EMEC wheels before it checks, so they are outside this
  comparison. The check is not part of `scripts/check.sh`, which it would lengthen by 25 minutes.
  ([issue #52](https://github.com/nipscernlab/lorentzet/issues/52))
- Hits that differ from the reference: no difference detected in the calorimeter samplings. On the
  1000 events of the validation (D43), with every part of the reference that makes hits (D13, D48 to
  D54), the comparison passes the acceptance rule (D45). lorentzet leaves in each of the 24
  samplings as many hits and as much energy per event as the reference, within the error for paired
  events: hits 0.97 to 1.07 times, the largest departure 2.1 errors (FCAL2), and energy 0.92 to
  1.07 times, the largest departure 2.2 errors (FCAL2, probability 0.028 against the threshold of
  0.00053). The 12 histograms give probabilities of 0.44 or more with the event as
  the unit, and of 0.072 or more for each calorimeter on its own. A smaller difference can remain:
  the rule detects half of the time a departure of the energy of 2 % in FCAL0, 2 to 3 % in EMB1,
  EMB2, EME1 and EME2, 9 % in EMB3 and up to 60 % in the Tile samplings with little energy
  ([`docs/validation`](validation/README.md) has the table). On the 1000 events of the high-pT
  sample (D58) the comparison passes too: hits 0.98 to 1.05 times, the largest departure 2.0 errors
  (HEC1), and energy 0.89 to 1.09 times, the largest departure 2.7 errors (TileExt1, probability
  0.0062). The 12 histograms give 0.080 or more there, and 0.013 or more for each
  calorimeter on its own.
- Generator weight names are not written (D40).

- Random numbers: each event has the vertex of the reference (D35) and starts Geant4 from the
  random numbers of the reference (D59), but the two simulations stop drawing the same ones within
  the first showers, so the hits are compared in distribution, never event by event.

When an entry here changes, the pull request that changes it updates this document.
