#!/usr/bin/env bash
# Initialises the simulation without events and checks the settings that Geant4 then holds
# (tests/README.md): cuts, electromagnetic options, neutron limit, stacking action, magnetic field.
# Needs the inputs of scripts/ in inputs/ and the build of scripts/build.sh.
#
# Usage: tests/test_settings.sh
set -euo pipefail

# shellcheck source=tests/common.sh
source "${BASH_SOURCE[0]%/*}/common.sh"

log=build/test_settings.log
scripts/run.sh build/lorentzet-simulate --events 0 >"${log}" 2>&1
if grep '^setting ' "${log}" \
    | diff -u -I '^#' tests/reference/simulation_settings.txt -; then
    echo "ok: Geant4 holds the settings of the reference"
else
    fail "the settings of the simulation changed (diff above)"
fi
exit "${status}"
