#!/usr/bin/env bash
# Runs a command in the AlmaLinux 9 container of ATLAS with the public LCG view of CERN on CVMFS
# (sft.cern.ch), without Athena: the Python, uproot, NumPy and gcovr of LCG_109. It shows that a
# hits file reads with no ATLAS software (issue #7).
#
# Usage: scripts/run_python.sh COMMAND [ARGUMENTS...]
set -euo pipefail

readonly view=/cvmfs/sft.cern.ch/lcg/views/LCG_109/x86_64-el9-gcc14-opt

if [[ $# -eq 0 ]]; then
    echo "usage: scripts/run_python.sh COMMAND [ARGUMENTS...]" >&2
    exit 2
fi

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
mkdir -p "${top}/build/home"
# In the container already (scripts/lib/reference.sh), a clean environment takes its place.
enter=(apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}")
if [[ -n "${LORENTZET_PROJECT:-}" ]]; then
    enter=(env -i)
fi
"${enter[@]}" bash -c '
        export HOME=/w/build/home
        source "'"${view}"'/setup.sh"
        cd /w
        exec "$@"
    ' run "$@"
