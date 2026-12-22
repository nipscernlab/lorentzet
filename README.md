# lorentzet

lorentzet is a Geant4 simulation of the ATLAS calorimeters that stops at the hits: the energy and
time deposited in each calorimeter cell. Its aim is to produce hits that match those of the ATLAS
simulation, Athena, for Run 4, in content and in file format, so that they can feed tools built for
the ATLAS hits outside the ATLAS software.

It is built only from what anyone can obtain without a CERN account: the open source code of
Athena, the public CVMFS repository `atlas.cern.ch` and public documents, so that a person outside
the collaboration can reproduce every step.

## Public inputs

Everything lorentzet uses can be obtained from outside the ATLAS collaboration, with no login, no
password and no certificate. [`SOURCES.md`](SOURCES.md) lists every input with its public location,
and CI checks each of them with no credentials on every pull request.

## Status

The repository builds the Geant4 geometry of the reference with its alignment. Sensitive detectors,
hits and the output file are still to come. Work is planned and tracked in the [issues](https://github.com/nipscernlab/lorentzet/issues).

## Reference

The reference is the Athena 25.0.62 simulation of Run 4: the geometry `ATLAS-P2-RUN4-05-00-00`, the
simulation flavour `FullG4MT_QS` and the conditions `OFLCOND-MC21-SDR-RUN4-05`. The detector
geometry is not stored in this repository. It is read from the public geometry database on CVMFS.

## Inputs

Three scripts produce the inputs of the simulation in `inputs/`, which git ignores. They run Athena
25.0.62 from CVMFS inside the AlmaLinux 9 container of ATLAS, with `apptainer`, and need no CERN
account.

```bash
scripts/dump_geometry.sh        # the geometry database ATLAS-P2-RUN4-05-00-00
scripts/export_lar_alignment.sh # the LAr alignment of the reference
scripts/export_emec_data.sh     # the parameters of the EMEC wheels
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
scripts/build.sh                                         # builds in build/
scripts/run.sh build/lorentzet-geometry                  # builds the Geant4 geometry
scripts/run.sh build/lorentzet-geometry --overlaps LAr:: # and checks the LAr for overlaps
```

`lorentzet-geometry` reads the inputs, applies the LAr alignment and converts the GeoModel tree to
Geant4 with the code of the Athena simulation (`ExtParameterisedVolumeBuilder` of Geo2G4, in
`third_party/athena`). On 2026-12-22, on a 32-core machine, it built 69 303 logical and 870 209
physical volumes in 4.3 s with 0.86 GB of memory. The overlap check of the 138 769 LAr volumes
finds 128 overlaps, all in the ATLAS geometry itself (cryostat cylinders, feedthrough envelopes, dead
material sectors and the FCal cable troughs and gaps), which the reference simulates as they are.

## Contributing

Read [`AGENTS.md`](AGENTS.md) before any change. It lists the local check, which runs what CI runs:

```bash
scripts/check.sh
```

## Licence

Apache License 2.0, in [`LICENSE`](LICENSE), the licence of Athena. Code taken from Athena keeps
its copyright notice and is listed in [`NOTICE`](NOTICE).
