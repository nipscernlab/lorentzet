#!/usr/bin/env bash
# Builds lorentzet in build/ against the software of Athena 25.0.62 (issue #4): the compiler,
# Geant4, GeoModel, CLHEP, Eigen and ROOT of that release on CVMFS, set up by asetup inside the
# AlmaLinux 9 container of ATLAS. No CERN account is used.
#
# Usage: scripts/build.sh [JOBS]
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
set -euo pipefail

readonly release=25.0.62
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9
readonly jobs=${1:-4}
# asetup does not put every package of the LCG release of Athena 25.0.62 on the CMake path; these
# are the ones that Geant4 of AthenaExternals and this project need, from that same release.
readonly lcg=/cvmfs/atlas.cern.ch/repo/sw/software/25.0/sw/lcg/releases/LCG_109a_ATLAS_5
readonly platform=x86_64-el9-gcc14-opt
prefix="${lcg}/eigen/3.4.1/${platform};${lcg}/clhep/2.4.7.2/${platform}"
prefix="${prefix};${lcg}/XercesC/3.3.0/${platform};${lcg}/Boost/1.90.0/${platform}"
prefix="${prefix};${lcg}/hepmc3/3.3.1/${platform};${lcg}/HepPDT/2.06.01/${platform}"
prefix="${prefix};${lcg}/tbb/2022.2.0/${platform}"

top=$(git rev-parse --show-toplevel)
mkdir -p "${top}/build/home"

cat >"${top}/build/build_inside.sh" <<INSIDE
set -e
unset KRB5CCNAME X509_USER_PROXY
export HOME=/w/build/home
# The /tmp of a contained apptainer session is small, and linking against the Geant4 of the
# release, built with link-time optimisation, writes large temporary files.
mkdir -p /w/build/tmp
export TMPDIR=/w/build/tmp
# asetup writes .asetup.save where it runs, so it runs in build/.
cd /w/build
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
set +e
source "\${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
asetup Athena,${release} >asetup.log 2>&1
set -e
cd /w
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release "-DCMAKE_PREFIX_PATH=${prefix};\${CMAKE_PREFIX_PATH:-}"
cmake --build build --parallel ${jobs}
INSIDE

apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}" \
    bash /w/build/build_inside.sh
