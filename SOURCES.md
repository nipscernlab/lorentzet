# Public sources

Every input of lorentzet is reachable from outside the ATLAS collaboration, with no login, no
password and no certificate. This file lists each of them with the public location and the way to
fetch it. CI checks every row on each pull request with no credentials, by mounting the CVMFS
repositories `atlas.cern.ch`, `atlas-condb.cern.ch` and `sft.cern.ch` anonymously and by downloading
each web location anonymously, where a login page counts as a failure, so a row that stops being
public turns CI red. Run the same check locally with `scripts/check_sources.sh`.

A pull request that adds an input adds its row here. The kind is `cvmfs`, for a path in a CVMFS
repository of ATLAS, which any CVMFS client mounts without credentials, or `url`, for a web location
that answers an anonymous request. LAr is liquid argon, EMB and EMEC its electromagnetic barrel and
endcap, GCC the GNU compiler and LCG the software stack of the LHC Computing Grid. The style tools
that `npx` downloads are pinned in `scripts/check.sh`, and `actionlint` in `ci.yml`.

| Input | Kind | Location | Used for |
|---|---|---|---|
| AlmaLinux 9 container of ATLAS | cvmfs | `/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9` | Building and running |
| ATLAS setup scripts | cvmfs | `/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase` | Setting up the Athena release |
| Athena 25.0.62 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/Athena/25.0.62` | The reference simulation and the geometry dump |
| AthenaExternals 25.0.62 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/AthenaExternals/25.0.62` | GeoModel and the dSFMT random engine, as Athena 25.0.62 uses them |
| Particle data table of AthenaExternals 25.0.62 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/AthenaExternals/25.0.62/InstallArea/x86_64-el9-gcc14-opt/share/PDGTABLE.MeV` | The particle properties of the input filters, through `DATAPATH` |
| AthGeneration 21.6.65 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/21.6/AthGeneration/21.6.65` | `Gen_tf.py` and EPOS LHC, which make the EVNT file (`scripts/generate_evnt.sh`) |
| CentOS 7 container of ATLAS | cvmfs | `/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-centos7` | Running AthGeneration 21.6.65 |
| Test log that the authors committed with the job option of dataset 900311 | url | `https://gitlab.cern.ch/atlas-physics/pmg/mcjoboptions/-/raw/706fc357/900xxx/900311/log.generate.short` | The release of the event generation, AthGeneration 21.6.65 (D32) |
| Job option of dataset 900311 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/Generators/MCJobOptions/900xxx/900311` | The minimum bias of EPOS LHC at 14 TeV of the reference input |
| Test log that the authors committed with the job option of dataset 800831 | url | `https://gitlab.cern.ch/atlas-physics/pmg/mcjoboptions/-/raw/dfcdf1f7/800xxx/800831/log.generate.short` | The release of the event generation of the high-pT sample, AthGeneration 21.6.65 (D58) |
| Job option of dataset 800831 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/Generators/MCJobOptions/800xxx/800831` | The high-pT minimum bias of Pythia 8 at 14 TeV, second sample of the validation (D58) |
| Parton densities NNPDF23 LO | cvmfs | `/cvmfs/sft.cern.ch/lcg/external/lhapdfsets/current/NNPDF23_lo_as_0130_qed` | The A3 tune of Pythia 8 in dataset 800831, through LHAPDF |
| EvtGen 1.7.0 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/21.6/sw/lcg/releases/LCG_88b/MCGenerators/evtgen/1.7.0` | The decays of the heavy hadrons in dataset 800831 |
| Geant4 10.6.patch03.atlasmt15 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/Geant4/share/geant4.10.6.patch03.atlasmt15` | Geant4, as Athena 25.0.62 uses it |
| Athena source code, release 25.0.62 | url | `https://gitlab.cern.ch/atlas/athena/-/raw/release/25.0.62/Projects/Athena/version.txt` | The version file stands for the whole tree of the release: the configuration taken from Athena, and the code of `third_party/athena`, which `scripts/import_athena.sh` downloads file by file |
| Athena licence | url | `https://gitlab.cern.ch/atlas/athena/-/raw/release/25.0.62/LICENSE` | The licence of code taken from Athena |
| ATLAS conditions and geometry databases, through Frontier | url | `http://atlasfrontier-ai.cern.ch:8000/atlr/Frontier` | Conditions and the geometry database `ATLASDD` (the EMEC wheel parameters), read by the scripts that produce `inputs/`, which CI runs; this row checks only that the server answers; Athena 25.0.62 has no local copy of `ATLASDD` in its data path, so it reads it through Frontier. The beam spot of the reference, `/Indet/Beampos`, read by `scripts/simulate_athena.sh` |
| LAr alignment of the reference | cvmfs | `/cvmfs/atlas-condb.cern.ch/repo/conditions/cond09/cond09_mc.000114.gen.COND/cond09_mc.000114.gen.COND._0003.pool.root` | `scripts/export_lar_alignment.sh` (`/LAR/Align`, tag `LARAlign-IOVDEP-01`, run 350000) |
| GCC 14.2.0 | cvmfs | `/cvmfs/sft.cern.ch/lcg/releases/gcc/14.2.0-2f0a0/x86_64-el9` | The compiler, as Athena 25.0.62 sets it up |
| LCG release of Athena 25.0.62 | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/sw/lcg/releases/LCG_109a_ATLAS_5` | CLHEP, Eigen, Boost, XercesC, ROOT, HepMC3, HepPDT and TBB, as Athena 25.0.62 uses them |
| Clang 22.1.5 | cvmfs | `/cvmfs/sft.cern.ch/lcg/releases/clang/22.1.5-9c029/x86_64-el9` | `clang-tidy` |
| LCG 109 view | cvmfs | `/cvmfs/sft.cern.ch/lcg/views/LCG_109/x86_64-el9-gcc14-opt` | Python, uproot and NumPy, with no ATLAS software, for `scripts/run_python.sh`: the reading of a hits file; gcovr, for `scripts/coverage.sh` |
| clang-format 23.1.8 | url | `https://pypi.org/pypi/clang-format/23.1.8/json` | The C++ formatter, in the version of the code style workflow of the organisation |
| Ruff 0.17.7 | url | `https://pypi.org/pypi/ruff/0.17.7/json` | The Python formatter and linter, in the version of that workflow |
| shfmt 3.15.0 | url | `https://github.com/mvdan/sh/releases/download/v3.15.0/shfmt_v3.15.0_linux_amd64` | The shell formatter, in the version of that workflow |
| ShellCheck 0.12.0 | url | `https://github.com/koalaman/shellcheck/releases/download/v0.12.0/shellcheck-v0.12.0.linux.x86_64.tar.gz` | The shell linter, in the version of that workflow |
| Tile attenuation lengths | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/Athena/25.0.62/InstallArea/x86_64-el9-gcc14-opt/share/TileAttenuation.dat` | The Tile calculator, through `DATAPATH` |
| LAr EMB current and eta maps | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/atlas/offline/ReleaseData/v20/LArG4Barrel` | The EMB calculators, through `ATLASCALDATA` |
| LAr EMEC field and high voltage maps | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/atlas/offline/ReleaseData/v20/LArG4EC` | The EMEC calculators, through `ATLASCALDATA` |
| ATLAS magnetic field map | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/atlas/offline/ReleaseData/v20/MagneticFieldMaps/bfieldmap_7730_20400_14m.root` | The field service of the reference, through `DATAPATH` |
| LAr frozen shower libraries | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/database/GroupData/LArG4ShowerLibData/MC23_v2` | The frozen showers of the FCal, from the six files that `LArG4ShowerLibSvcCfg` lists, through `CALIBPATH` |
| Tile optical ratios | cvmfs | `/cvmfs/atlas.cern.ch/repo/sw/software/25.0/Athena/25.0.62/InstallArea/x86_64-el9-gcc14-opt/share/TileOpticalRatio.dat` | The Tile calculator, through `DATAPATH` |
