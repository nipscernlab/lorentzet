#!/usr/bin/env bash
# Runs a command of lorentzet in the environment it is built in (scripts/build.sh): the AlmaLinux 9
# container of ATLAS with Athena 25.0.62 set up from CVMFS, so that the program finds the libraries
# and the Geant4 data of that release. The command runs from the top of the repository.
#
# Usage: scripts/run.sh COMMAND [ARGUMENTS...]
# Example: scripts/run.sh build/lorentzet-geometry --overlaps LArMgr::
set -euo pipefail

if [[ $# -eq 0 ]]; then
    echo "usage: scripts/run.sh COMMAND [ARGUMENTS...]" >&2
    exit 2
fi

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
in_athena . "$@"
