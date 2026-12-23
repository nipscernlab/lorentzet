#!/usr/bin/env bash
# Runs a command of lorentzet in the environment it is built in (scripts/build.sh): the AlmaLinux 9
# container of ATLAS with Athena 25.0.62 set up from CVMFS, so that the program finds the libraries
# and the Geant4 data of that release. The command runs from the top of the repository.
#
# Usage: scripts/run.sh COMMAND [ARGUMENTS...]
# Example: scripts/run.sh build/lorentzet-geometry --overlaps LAr::
set -euo pipefail

readonly release=25.0.62
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9

if [[ $# -eq 0 ]]; then
    echo "usage: scripts/run.sh COMMAND [ARGUMENTS...]" >&2
    exit 2
fi

top=$(git rev-parse --show-toplevel)
mkdir -p "${top}/build/home"

# The command is passed as positional parameters, so that no argument is split or expanded twice.
# The script in single quotes is expanded inside the container, not here.
# shellcheck disable=SC2016
apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}" \
    bash -c '
        unset KRB5CCNAME X509_USER_PROXY
        export HOME=/w/build/home
        mkdir -p /w/build/tmp
        export TMPDIR=/w/build/tmp
        cd /w/build
        export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
        source "${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
        asetup Athena,'"${release}"' >asetup_run.log 2>&1
        cd /w
        exec "$@"
    ' run "$@"
