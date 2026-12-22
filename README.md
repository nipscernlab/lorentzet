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

The repository holds its rules, its continuous integration and the scripts that produce its inputs.
No simulation code has been written yet. Work is planned and tracked in the [issues](https://github.com/nipscernlab/lorentzet/issues).

## Reference

The reference is the Athena 25.0.62 simulation of Run 4: the geometry `ATLAS-P2-RUN4-05-00-00`, the
simulation flavour `FullG4MT_QS` and the conditions `OFLCOND-MC21-SDR-RUN4-05`. The detector
geometry is not stored in this repository. It is read from the public geometry database on CVMFS.

## Inputs

Two scripts produce the inputs of the simulation in `inputs/`, which git ignores. Both run Athena
25.0.62 from CVMFS inside the AlmaLinux 9 container of ATLAS, with `apptainer`, and need no CERN
account.

```bash
scripts/dump_geometry.sh        # the geometry database ATLAS-P2-RUN4-05-00-00
scripts/export_lar_alignment.sh # the LAr alignment of the reference
```

The reference applies the LAr alignment to the geometry before building it in Geant4. A GeoModel
database keeps only the nominal position of each alignable volume, so lorentzet applies the
alignment itself, from the exported table.

## Contributing

Read [`AGENTS.md`](AGENTS.md) before any change. It lists the local check, which runs what CI runs:

```bash
scripts/check.sh
```

## Licence

Apache License 2.0, in [`LICENSE`](LICENSE), the licence of Athena. Code taken from Athena keeps
its copyright notice and is listed in [`NOTICE`](NOTICE).
