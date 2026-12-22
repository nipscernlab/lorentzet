# Public sources

Every input of lorentzet is reachable from outside the ATLAS collaboration, with no login, no
password and no certificate. This file lists each of them with the public location and the way to
fetch it. CI checks every row on each pull request with no credentials, by mounting the CVMFS
repositories `atlas.cern.ch` and `atlas-condb.cern.ch` anonymously and by downloading each web
location anonymously, so a row that stops being public turns CI red. Run the same check locally
with `scripts/check_sources.sh`.

A pull request that adds an input adds its row here. The kind is `cvmfs`, for a path in a CVMFS
repository of ATLAS, which any CVMFS client mounts without credentials, or `url`, for a web location
that answers an anonymous request.

| Input | Kind | Location | Used for |
|---|---|---|---|
| AlmaLinux 9 container of ATLAS | cvmfs | `/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9` | Building and running |
| ATLAS setup scripts | cvmfs | `/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase` | Setting up the Athena release |
| Athena 25.0.62 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/Athena/25.0.62` | The reference simulation and the geometry dump |
| AthenaExternals 25.0.62 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/AthenaExternals/25.0.62` | GeoModel, as Athena 25.0.62 uses it |
| Geant4 10.6.patch03.atlasmt15 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/Geant4/share/geant4.10.6.patch03.atlasmt15` | Geant4, as Athena 25.0.62 uses it |
| Athena source code, release 25.0.62 | url | `https://gitlab.cern.ch/atlas/athena/-/tree/release/25.0.62` | Code and configuration taken from Athena |
| Athena licence | url | `https://gitlab.cern.ch/atlas/athena/-/raw/release/25.0.62/LICENSE` | The licence of code taken from Athena |
| ATLAS conditions database, through Frontier | url | `http://atlasfrontier-ai.cern.ch:8000/atlr/Frontier` | Conditions read by the geometry dump, as in the reference |
| LAr alignment of the reference | cvmfs | `/cvmfs/atlas-condb.cern.ch/repo/conditions/cond09/cond09_mc.000114.gen.COND/cond09_mc.000114.gen.COND._0003.pool.root` | `scripts/export_lar_alignment.sh` (`/LAR/Align`, tag `LARAlign-IOVDEP-01`, run 350000) |
