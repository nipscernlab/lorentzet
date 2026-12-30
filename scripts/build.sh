#!/usr/bin/env bash
# Builds lorentzet in build/ against the software of Athena 25.0.62 (issue #4): the compiler,
# Geant4, GeoModel, CLHEP, Eigen and ROOT of that release on CVMFS, set up by asetup inside the
# AlmaLinux 9 container of ATLAS. No CERN account is used.
#
# Usage: scripts/build.sh [JOBS]
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
set -euo pipefail

readonly jobs=${1:-4}
# ON in scripts/coverage.sh only.
readonly coverage=${LORENTZET_COVERAGE:-OFF}
# asetup does not put every package of the LCG release of Athena 25.0.62 on the CMake path; these
# are the ones that Geant4 of AthenaExternals and this project need, from that same release.
readonly lcg=/cvmfs/atlas.cern.ch/repo/sw/software/25.0/sw/lcg/releases/LCG_109a_ATLAS_5
readonly platform=x86_64-el9-gcc14-opt
prefix="${lcg}/eigen/3.4.1/${platform};${lcg}/clhep/2.4.7.2/${platform}"
prefix="${prefix};${lcg}/XercesC/3.3.0/${platform};${lcg}/Boost/1.90.0/${platform}"
prefix="${prefix};${lcg}/hepmc3/3.3.1/${platform};${lcg}/HepPDT/2.06.01/${platform}"
prefix="${prefix};${lcg}/tbb/2022.2.0/${platform}"

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
# The script in single quotes is expanded inside the container, where asetup has set
# CMAKE_PREFIX_PATH, not here.
# shellcheck disable=SC2016
in_athena . bash -c '
    set -e
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release "-DLORENTZET_COVERAGE=$3" \
        "-DCMAKE_PREFIX_PATH=$1;${CMAKE_PREFIX_PATH:-}"
    cmake --build build --parallel "$2"
' build "${prefix}" "${jobs}" "${coverage}"
