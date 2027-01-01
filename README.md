# lorentzet

lorentzet is a Geant4 simulation of the ATLAS calorimeters that stops at the hits: the energy and
time deposited in each calorimeter cell. Its aim is to produce hits that match those of the ATLAS
simulation, Athena, for Run 4, in content and in file format, so that they can feed tools built for
the ATLAS hits outside the ATLAS software.

It is written by NIPS-CERN, a group of the Federal University of Juiz de Fora. It is not a product
of the ATLAS collaboration, which has not reviewed it.

It is built only from what anyone can obtain without a CERN account: the open source code of Athena,
the public CernVM File System (CVMFS) repositories of ATLAS and CERN, the public ATLAS conditions
server and public documents, so that a person outside the collaboration can reproduce every step.

## Public inputs

Everything lorentzet uses can be obtained from outside the ATLAS collaboration, with no login, no
password and no certificate. [`SOURCES.md`](SOURCES.md) lists every input with its public location,
and CI checks each of them with no credentials on every pull request.

## Requirements

- Linux on x86-64, with `git`, `curl` and
  [`apptainer`](https://apptainer.org/docs/admin/main/installation.html).
- [CVMFS](https://cvmfs.readthedocs.io/en/stable/cpt-quickstart.html) with the repositories
  `atlas.cern.ch`, `atlas-condb.cern.ch` and `sft.cern.ch`.
- Access to `atlasfrontier-ai.cern.ch` on port 8000, the public server of the ATLAS conditions, and
  to `gitlab.cern.ch`, both without login.

Compilers, Geant4, ROOT and Athena come from CVMFS; nothing else is installed.

## Map of the repository

| Path | Content |
|---|---|
| `src/apps` | the programs: `lorentzet-simulate`, `lorentzet-geometry` and the two readers |
| `src/lorentzet` | the code of lorentzet: geometry, input, simulation and output |
| `src/compat` | replacements of the Athena and Gaudi interfaces that the copied code includes |
| `third_party/athena` | the code copied from Athena, with its patches |
| `scripts` | the inputs, the build, the reference simulation, the validation and the checks |
| `tests` | the tests and what they compare with, described in [`tests/README.md`](tests/README.md) |
| `docs` | the recipe and its decisions, [`reproduce.md`](docs/reproduce.md), and the validation |

## Status

The repository builds the Geant4 world of the reference, with its alignment, volume names, regions
and production cuts, produces the liquid argon (LAr) and Tile hits with the sensitive detectors of
Athena and writes them in the classes of the ATLAS HITS files. It simulates the events of an ATLAS
file of generated events (EVNT) as the reference does, up to the Geant4 primaries, and records the
event information and the generator particles as Athena does, with the physics options, the default
production cut, the neutron time cut, the electromagnetic Geant4 commands, the stacking action, the
magnetic field and the fast simulation of the reference. On 1000 events of each of two minimum bias
samples, one of low and one of high transverse momentum, the comparison with Athena detects no
difference in the hits under the acceptance rule of [`docs/reproduce.md`](docs/reproduce.md) (D45,
D58). The summaries, the figures and the size of the differences that the comparison can detect are
in [`docs/validation`](docs/validation/). Work is planned and tracked in the
[issues](https://github.com/nipscernlab/lorentzet/issues).

## Reference

The reference is the Athena 25.0.62 simulation of Run 4: the geometry `ATLAS-P2-RUN4-05-00-00`, the
simulation flavour `FullG4MT_QS` and the conditions `OFLCOND-MC21-SDR-RUN4-05`. The detector
geometry is not stored in this repository. It is read from the public geometry database on CVMFS.

The detectors keep their ATLAS names. The LAr calorimeters are the electromagnetic barrel (EMB),
the electromagnetic endcap (EMEC), the hadronic endcap (HEC) and the forward calorimeter (FCal,
FCAL in the code). Around them the geometry has the inner tracker (ITk), the high-granularity
timing detector (HGTD), the pixel luminosity rings (PLR) and the muon chambers.

## Inputs

`scripts/produce_inputs.sh` runs the eight scripts that produce the inputs of the simulation in
`inputs/`, which git ignores. They run Athena 25.0.62 from CVMFS inside the AlmaLinux 9 container of
ATLAS, or AthGeneration 21.6.65 inside the CentOS 7 one for the event generation, with `apptainer`,
and need no CERN account.

```bash
scripts/produce_inputs.sh       # all of the following
scripts/dump_geometry.sh        # the geometry database ATLAS-P2-RUN4-05-00-00, with the PLR
scripts/export_lar_alignment.sh # the LAr alignment of the reference
scripts/export_emec_data.sh     # the parameters of the EMEC wheels
scripts/export_tile_lookup.sh   # the Tile lookup and the Tile photomultiplier identifiers
scripts/export_lar_tables.sh    # the LAr cell identifiers and the LAr data of the calculators
scripts/export_simulation_input.sh # the extra particles and the envelopes of the input filters
scripts/export_cell_positions.sh # the positions of the calorimeter cells, for the validation
scripts/generate_evnt.sh 3 3    # an EVNT file of 3 minimum bias events of EPOS LHC, seed 3
```

The database keeps the 16 EMEC wheel shapes only by name; Athena builds them from parameters of the
ATLAS geometry database, which the third script exports with the same Athena function.

The reference applies the LAr alignment to the geometry before building it in Geant4. A GeoModel
database keeps only the nominal position of each alignable volume, so lorentzet applies the
alignment itself, from the exported table.

## Build and run

lorentzet is built against the software of the reference: the compiler, Geant4 10.6.3, GeoModel,
CLHEP, Eigen and ROOT of Athena 25.0.62 on CVMFS, inside the AlmaLinux 9 container of ATLAS.

```bash
scripts/build.sh                                            # builds in build/
scripts/run.sh build/lorentzet-geometry --tree 2            # builds the world, prints its top
scripts/run.sh build/lorentzet-geometry --overlaps LArMgr:: # checks the LAr for overlaps
```

`lorentzet-geometry` reads the inputs, applies the LAr alignment and builds the world as the Athena
simulation does for Run 4: the `Atlas` envelope holds the `MUONQ02`, `ITK` and `CALO` envelopes and
the beam pipe, each detector is converted from the tree tops of its GeoModel manager with the code
of the Athena simulation (`ExtParameterisedVolumeBuilder` of Geo2G4, in `third_party/athena`), and
every volume takes the name of its detector as a prefix, as in Athena (`LArMgr::LAr::EMB::STAC`):

```text
Atlas::Atlas
  MUONQ02::MUONQ02
    Muon::MuonSys
  ITK::ITK
    ITkPixel::ITkPixel      (with the PLR inside it)
    ITkStrip::ITkStrip
    HGTD::HGTD
  CALO::CALO
    LArMgr::LArMgr          (LAr barrel and the two end-cap cryostats)
    Tile::Tile              (central barrel and the two end-caps)
  BeamPipe::BeamPipe
```

It then creates the physics regions with their production cuts and sets the voxel densities, as
`RegionCreator` and `VoxelDensityTool` of Athena do for the reference: ITkPixel, ITkStrip, HGTD,
BeampipeFwdCut, EMB, EMEC, HEC, FCAL, FCALPara, FCAL2Para, PreSampLAr, DeadMaterial and the three
drift wall regions of the muon system. `tests/test_geometry.sh` checks the result against the log
of the reference (`tests/README.md`): the volume names that the region lists do not find and the
voxel densities set are the same, line by line.

On 2026-12-22, on a 32-core machine, it built 69 315 logical and 870 378 physical volumes, with the
regions, in 4.3 s with 0.87 GB of memory (`--tree DEPTH` prints the hierarchy).

The overlap check finds overlaps that come from the ATLAS geometry and the envelope dimensions of
Athena, which the reference uses as they are: 126 inside the LAr (cryostat cylinders, feedthrough
envelopes, dead material sectors and the FCal cable troughs and gaps), the `LArMgr` envelope out of
`CALO` by 7.3 cm near z = -3546 mm, `Muon::MuonSys` out of `MUONQ02` by 1 cm, and 2 µm between
`ITkPixel` and `HGTD`. Athena has them too: `scripts/check_overlaps_athena.sh` runs the overlap
check of Athena on the reference geometry, and it reports the same overlaps
([issue #52](https://github.com/nipscernlab/lorentzet/issues/52)).

## Calorimeter hits

```bash
scripts/run.sh build/lorentzet-simulate --particle pi- --energy 50 --eta 0.35 --events 10
```

`lorentzet-simulate` shoots single particles from the origin through the world of the reference
with the physics list `FTFP_BERT_ATL` and reports the LAr and Tile hits of each event.

The LAr hits come from the LAr sensitive detector and calculators of Athena (`LArG4SimpleSD` with
the EMB, EMEC, HEC and FCAL calculators, in `third_party/athena`), attached to the volumes and
configured as `LArG4SDToolConfig` does for the reference, and are kept in the collections
`LArHitEMB`, `LArHitEMEC`, `LArHitHEC` and `LArHitFCAL`, as in Athena. Each hit carries the
identifier of its cell, taken from the identifiers of the Athena helpers
(`scripts/export_lar_tables.sh`). A 50 GeV electron leaves about 9 GeV of hits in the EMB, 5 GeV in
the EMEC and 0.55 GeV in the FCAL, the visible fraction of each sampling calorimeter.
`tests/test_lar.sh` checks these energies within wider bounds, that every hit finds its cell and
that the calculators report the same constants and maps as in the reference.

The Tile hits come from the Tile sensitive detector and calculator of Athena (`TileGeoG4SD`,
`TileGeoG4SDCalc`, in `third_party/athena`), with the Tile lookup that `TileGeoG4LookupBuilder` of
Athena builds (`scripts/export_tile_lookup.sh`), and are kept in a `TileHitVector` named
`TileHitVec`, as in Athena. A 50 GeV muon leaves 40 to 85 MeV of Tile hits, a 50 GeV electron below
2 MeV. `tests/test_tile.sh` checks this within wider bounds and that the calculator is configured as
in the reference.

## Hits file

```bash
scripts/run.sh build/lorentzet-simulate --particle e- --eta 0.35 --events 10 --output e.HITS.root
scripts/run.sh build/lorentzet-read-hits e.HITS.root   # with ROOT and the Athena converters
scripts/run_python.sh python scripts/read_hits.py e.HITS.root   # with uproot, no ROOT or Athena
```

With `--output`, `lorentzet-simulate` writes the hits of each event in the persistent classes of the
ATLAS HITS files, `LArHitContainer_p2` and `TileHitVector_p1`, filled by the converters of Athena.
They are in the tree `CollectionTree`, one entry per event, in the branches
`LArHitContainer_p2_LArHitEMB`, `LArHitContainer_p2_LArHitEMEC`, `LArHitContainer_p2_LArHitFCAL`,
`LArHitContainer_p2_LArHitHEC` and `TileHitVector_p1_TileHitVec`, with the class layouts, the
compression and the flush interval of the ATLAS files. Each branch is split into one sub-branch per
member, where the ATLAS files keep each branch whole, so that uproot reads the file into NumPy
arrays without ROOT; it cannot read the ATLAS files that way. ROOT reads it by the same names, and
the dictionary that the build makes (`liblorentzet_hits_dict.so` with its rootmap) gives it the
classes.

A LAr hit holds the `CaloCell_ID` hash of its cell, stored as the difference from the previous hit,
its energy in MeV packed to 18 bits and its time in ns packed to 16 bits, as Athena packs them.
`scripts/read_hits.py` shows how to unpack them in Python. A Tile hit holds the identifier of its
photomultiplier (PMT) and its energies and times. In a run of the particle gun entry N is the N-th
event of the gun; in a run of an EVNT file each entry also holds the input of the event (next
section). `tests/test_hits_file.sh` checks the layout, that the Athena converters read back the hits
written and that uproot reads the same hits.

## Events of an EVNT file

```bash
scripts/run.sh build/lorentzet-simulate --evnt inputs/epos900311_3.EVNT.root --output mb.HITS.root
scripts/run.sh build/lorentzet-read-evnt inputs/epos900311_3.EVNT.root   # the generator events
scripts/run_python.sh python scripts/read_hits.py --truth mb.HITS.root   # the input, with uproot
```

With `--evnt`, `lorentzet-simulate` simulates the generator events of an EVNT file of the ATLAS
event generation, all of them unless `--events` says otherwise, with the Athena code that the
reference runs between the EVNT and Geant4: the beam effects (`BeamEffectsAlg`, which moves each
event to a vertex drawn from the beam spot of the reference, with the random numbers that Athena
draws), the patch of the quasi-stable particles, the filters of the input converter and the
converter of the Integrated Simulation Framework (ISF), which hands the particles and their
predefined decays to Geant4. Geant4 starts each event from the random numbers of the reference, set
by the event number, so files simulated for the same analysis need different event numbers, the
fourth argument of `scripts/generate_evnt.sh`. `--seed` other than 0 gives other random numbers,
and `--skip-events` starts after the first events of the file, to split it among jobs. The EVNT files
of AthGeneration 21.6 hold their events in `McEventCollection_p5` and `EventInfo_p4`, which it reads
with the converters of Athena 25.0.62, as the reference does.

The hits file then also holds, in each entry, the truth record of the event in the branch
`McEventCollection_p6_TruthEvent`, the class and the name of the ATLAS HITS files, and the event
information in plain branches named `EventInfo_<field>` after the members of `xAOD::EventInfo`. The
truth record holds the particles of the generator and those that the simulation adds to it, as in
Athena.
`tests/test_evnt.sh` simulates the same events with Athena and checks that the event information,
the vertex of each event and every particle of the generator are the same, line by line.

## Validation against the reference

```bash
scripts/export_cell_positions.sh   # inputs/cell_positions.txt, the nominal cell positions
scripts/run.sh python scripts/validate.py athena.HITS.root lorentzet.HITS.root
```

`scripts/validate.py` compares a hits file of the reference with one of lorentzet for the same
events. It fills nine one-dimensional histograms of `CaloHitAnalysis`, the hit analysis of Athena,
with its binning and the nominal cell positions, and three more, of the hit times and of the energy
summed per cell. For each calorimeter sample it adds the hits and the energy of each event. Both
files hold the same events, so each pair of histograms is compared with a Kolmogorov test that takes
the event as the unit, and each ratio of means carries its error for paired events. From 1000 events
up the summary ends with a verdict: the comparison passes when none of these tests has a probability
below 0.05 over their number. It writes `summary.txt` and two figures in `build/validation/result`.
The recipe of the measurement on 1000 events is in `docs/reproduce.md`.

## Contributing

Read [`AGENTS.md`](AGENTS.md) before any change. It lists the local check, which runs what CI runs
but for the commit messages and the workflow files:

```bash
scripts/check.sh
```

## Licence

Apache License 2.0, in [`LICENSE`](LICENSE), the licence of Athena. Code taken from Athena keeps its
copyright notice and is listed in [`NOTICE`](NOTICE). Three classes of it, `G4ShiftedCone`,
`Geo2G4AssemblyVolume` and `Geo2G4AssemblyTriplet`, derive from Geant4 and are under the Geant4
Software License, in [`LICENSE.Geant4`](LICENSE.Geant4). This product includes software developed by
Members of the Geant4 Collaboration (<http://cern.ch/geant4>).
