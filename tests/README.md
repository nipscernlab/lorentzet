# Tests

After `scripts/produce_inputs.sh` and `scripts/build.sh`, this runs every test, four at a time:

```bash
scripts/run.sh ctest --test-dir build --output-on-failure --parallel 4
```

Each test is a script that also runs on its own from the top of the repository.

`tests/test_geometry.sh` builds the world of the reference with `lorentzet-geometry` and compares
what it reports with what Athena reports for the same step.

[`reference/regions_and_voxels.txt`](reference/regions_and_voxels.txt) holds the messages of
`RegionCreator` and `VoxelDensityTool` in the log of the reference simulation: the volume names of
the region lists that match no volume, and the voxel densities set. The log is that of `Sim_tf.py`
of Athena 25.0.62 with the configuration of tag s4676 (`FullG4MT_QS`, `ATLAS-P2-RUN4-05-00-00`,
`OFLCOND-MC21-SDR-RUN4-05`), run on 2026-12-20 with no CERN account. The lines are the ones the
`grep` of the test extracts, in their order. Since the messages name the volumes that exist and the
ones that do not, they check the volume names, the regions and the voxel densities at once.

Four of the files in `tests/reference/` hold messages of the log of the reference. These commands
write them again from the simulation of one event:

```bash
scripts/simulate_athena.sh inputs/epos900311_3.EVNT.root 1 build/reference.HITS.root
log=build/simulate_athena/reference.HITS.root/log.EVNTtoHITS
export LC_ALL=C
grep -oE 'No volumes matching.*|Set VoxelDensity for .*|not in G4 logical volume store.*' "${log}" \
    >tests/reference/regions_and_voxels.txt
grep -oE 'Using Birksk1=.*' "${log}" >tests/reference/tile_calculator.txt
grep LArG4ShowerLibSvc "${log}" \
    | grep -oE '(Resolving input filename to .*|FCAL[12]/[0-9]+: .*)$' \
    >tests/reference/shower_libraries.txt
sed -nE -e 's/^[0-9:]+ ([^ ]+) +INFO (Use Birks.*)/\1 \2/p' \
    -e 's/^[0-9:]+ ((filename|fileLocation|Eta Map read) .*)/\1/p' "${log}" \
    | sort >tests/reference/lar_calculators.txt
```

The test also checks that the physical volumes keep the names the builder gives them, as in the
reference (D13 in `docs/reproduce.md`): the field managers and the photon Russian roulette of the
reference read these names, and the test finds the physical volume `LArBarrel` by its name.

The test also checks that each of the 20 LAr alignment keys moves exactly one transform, by the
translation that [`reference/lar_alignment.txt`](reference/lar_alignment.txt) gives, read back from
the geometry.

The test also checks the position and size of the FCAL modules, which the frozen showers of the
reference read to place their energy (`docs/reproduce.md`, D54).
[`reference/fcal_modules.txt`](reference/fcal_modules.txt) holds the absolute transform and the
tube of each module as `FCALDetectorManager` of Athena 25.0.62 gives them, with the conditions of
the reference; `scripts/export_fcal_modules.sh` writes it with no CERN account. The values that
lorentzet reads from the Geant4 volumes must agree to 1e-9.

`tests/test_settings.sh` initialises the simulation without events and compares what Geant4 then
holds with [`reference/simulation_settings.txt`](reference/simulation_settings.txt): the production
cuts of each region, the electromagnetic options, the time at which neutrons are killed, the
stacking and stepping actions, the magnetic field at four points, the parameters of each field
manager and the number of volumes of each sensitive detector.
`lorentzet-simulate` prints these lines in every run. The file holds what lorentzet reported when
the test was written, not what Athena prints, so the test catches a setting that is lost or changed;
the agreement of each value with Athena rests on the sources in `docs/reproduce.md`.

The test also compares the numbers, strings and lists that the Athena components hold in their
properties with [`reference/component_properties.txt`](reference/component_properties.txt), where
they are those of the job of the reference in Athena 25.0.62: the calculators of the calorimeters,
the frozen showers, the field managers, the input filters and the truth strategies. The file also
holds the properties of the Athena tools whose work lorentzet does in its own code: the thresholds
and weights of the stacking action, the name of the random stream of Geant4, and the volumes, the
calculator and the time bin of each LAr sensitive detector. `scripts/export_component_properties.sh`
writes the file with no CERN account.

`tests/test_inputs.sh` checks that `lorentzet-simulate` refuses a table of `inputs/` that was cut or
lost lines, an output that is the input file or a directory, options that are not numbers in their
range, an unknown particle and more events than the file has. A job that fails, before or after it
starts, must leave an output that was there as it was.

`tests/test_validate.sh` checks the acceptance rule of `scripts/validate.py` on invented hits: it
must pass two simulations that differ only by their random numbers, and fail one that loses a
sampling, one that gains a sampling, one whose energies are 10 % higher and one whose Tile, with one
hit in eighty, has its hits 3 ns later. It must give no verdict with so few permutations that no
histogram could fail.

`tests/test_lar.sh` simulates 50 GeV electrons from the origin at eta 0.35, 2.0 and 3.8, into the
EMB, the EMEC and the FCAL, and 50 GeV pions at eta 2.0, into the HEC, with `lorentzet-simulate`.
[`reference/lar_calculators.txt`](reference/lar_calculators.txt) holds the messages of the LAr
calculators in the log of the reference: the Birks constant of each calculator and the eta maps of
the EMB, sorted, with the component names shortened as Athena prints them.
[`reference/shower_libraries.txt`](reference/shower_libraries.txt) holds the messages of
`LArG4ShowerLibSvc` in the log of the reference: the public file that each of the six shower
libraries of the frozen showers is read from, and the comment of each library; lorentzet must read
the same ones. Every hit must find its
cell in the identifier tables, and each calorimeter must hold, in every event, hits of a total
energy within bounds set around the visible fraction of a shower in it (6 to 14 GeV in the EMB, 3
to 7.5 GeV in the EMEC, 0.3 to 1 GeV in the FCAL, 10 MeV to 5 GeV for pions in the HEC). Like those
of the Tile test, these bounds check the sensitive detectors, not the agreement with Athena.

`tests/test_tile.sh` simulates 50 GeV muons and electrons from the origin at eta 0.35 with
`lorentzet-simulate`. [`reference/tile_calculator.txt`](reference/tile_calculator.txt) holds the
Birks constants that `TileGeoG4SDCalc` reports in the log of the reference. The muons must leave
between 10 and 300 MeV of Tile hits in every event, as a minimum ionising particle that crosses the
three samples does, and the electrons, which shower in the LAr, below 10 MeV. These bounds check the
sensitive detector, not the agreement with Athena, which the validation against the reference does
([issue #9](https://github.com/nipscernlab/lorentzet/issues/9)).

`tests/test_hits_file.sh` writes hits files of three events of 50 GeV electrons at eta 0.35 and
3.8 and 50 GeV pions at eta 2.0, which fill every collection.
[`reference/hits_file_layout.txt`](reference/hits_file_layout.txt) holds the layout of the file as
`scripts/read_hits.py --layout` prints it: the tree, its compression and flush interval, the
branches with their classes, and the version, checksum and members of each class. The class
checksums are those that ROOT computes from the Athena headers, the same as in the HITS file of the
reference; the branches are split, where the ATLAS files are not (`docs/reproduce.md`, D29). The
Athena converters must read back the same number of hits in every collection and event, with the
same energy within the precision of the 18 bit packing, uproot must read exactly what the Athena
converters read, and every LAr hit must carry the hash of a cell of its calorimeter.

`tests/test_evnt.sh` checks the reading of EVNT against Athena itself, with no stored reference. It
reads the 3 events of `inputs/epos900311_3.EVNT.root` and writes them back with the Athena
converter, which must give the same particles and vertices. It then simulates them with Athena, with
the configuration of the reference (`scripts/simulate_athena.sh`), and with `lorentzet-simulate`.
The event information, the first vertex of each event and the barcode, PDG code, status and momentum
of every particle of the generator, read from the truth record of the Athena file with the Athena
converter and from the lorentzet file with uproot, must be the same, line by line, and every hit of
lorentzet must find its identifier. The versions, checksums and members of the classes of the hits
and of the truth record must be the same too. Both truth records must also hold, in every event, the
vertices and particles that the simulation adds with the truth strategy of the reference
(`docs/reproduce.md`, D55), numbered as its barcode service numbers them: particles from 200001 and
vertices from -200001, one after the other. Which interactions are recorded depends on the random
numbers of Geant4, so they are not compared line by line. The hits are not compared line by line,
since Geant4 draws other random numbers; the test only runs `scripts/validate.py` on the two files,
which must read the 3 events of each, pair them for its test with the event as the unit
(`docs/reproduce.md`, D45), say that the acceptance rule is not applied to so few events and draw
its figures, and must refuse to pair a file of other events. The test also reads the log of the
reference, which must retrieve the LAr alignment and request that of the ITk without retrieving it
(`docs/reproduce.md`, D57). The comparison in distribution is the validation against the reference
([issue #9](https://github.com/nipscernlab/lorentzet/issues/9)).

The last event, simulated on its own with `--skip-events`, must leave the hits that it leaves after
the others, since each event has its own random numbers (`docs/reproduce.md`, D59), and other hits
with another `--seed`.

`tests/test_looper.sh` makes the looper killer of the reference fire (`docs/reproduce.md`, D56).
With the step limit of the reference no track of a test event reaches it, so the test simulates
50 GeV pions from the origin at eta 0.35 with `--looper-max-steps 300`. A track of the first event
must reach the limit and be killed, the event must be aborted and not reported, and
`lorentzet-simulate` must stop there with an error that names the event, as the job of the
reference stops.

## Coverage

`scripts/coverage.sh` builds with line counters, runs every test and fails when the tests run less
than 90 % of the lines of `src/`, the floor that only goes up. On 2026-12-30 they ran 90.7 %, 1960
of 2161 lines; most of the others report inputs that are missing or malformed. The Athena code is
not counted. CI runs it once a week and on demand (`.github/workflows/coverage.yml`), not on pull
requests, because it needs a build of its own.
