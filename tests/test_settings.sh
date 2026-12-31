#!/usr/bin/env bash
# Initialises the simulation without events and checks the settings that Geant4 then holds
# (tests/README.md): cuts, electromagnetic options, neutron limit, stacking action, magnetic field
# and sensitive detectors; and the properties of the Athena components, which must be those of the
# job of the reference. Needs the inputs of scripts/, with inputs/epos900311_3.EVNT.root, and the
# build of scripts/build.sh.
#
# Usage: tests/test_settings.sh
set -euo pipefail

# shellcheck source=tests/common.sh
source "${BASH_SOURCE[0]%/*}/common.sh"

log=build/test_settings.log
scripts/run.sh build/lorentzet-simulate --evnt inputs/epos900311_3.EVNT.root --events 0 \
    >"${log}" 2>&1
if grep '^setting ' "${log}" \
    | diff -u -I '^#' tests/reference/simulation_settings.txt -; then
    echo "ok: Geant4 holds the settings of the reference"
else
    fail "the settings of the simulation changed (diff above)"
fi

grep -v '^#' tests/reference/component_properties.txt >build/test_settings.athena
# Athena names a component by its own name, lorentzet with that of its owner in front in the
# algorithm of the beam effects, and the list of the extra particles is a file of inputs/ here.
if sed -n 's/^property //p' "${log}" \
    | sed -E 's/^BeamEffectsAlg\.//; s/^GenEventVertexPositioner\.//; s| [^ ]*/inputs/| |' \
    | LC_ALL=C sort -u \
    | diff -u build/test_settings.athena -; then
    echo "ok: the components hold the properties of the reference"
else
    fail "the components differ from those of Athena (diff above)"
fi
exit "${status}"
