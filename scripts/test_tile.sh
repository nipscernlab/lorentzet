#!/usr/bin/env bash
# Simulates single particles through the Tile calorimeter and checks the Tile hits (tests/README.md).
# Needs the inputs of scripts/ in inputs/ and the build of scripts/build.sh.
#
# Usage: scripts/test_tile.sh
set -euo pipefail

top=$(git rev-parse --show-toplevel)
cd "${top}"

status=0
fail() {
    echo "FAILED: $*" >&2
    status=1
}

muons=build/test_tile_muons.log
electrons=build/test_tile_electrons.log
scripts/run.sh build/lorentzet-simulate --particle mu- --events 4 --seed 1 >"${muons}" 2>&1
scripts/run.sh build/lorentzet-simulate --particle e- --events 4 --seed 1 >"${electrons}" 2>&1

# The calculator reports the same Birks constants as in the log of the reference.
if grep -o -E "Using Birksk1=.*" "${muons}" | diff -u tests/reference/tile_calculator.txt -; then
    echo "ok: Tile calculator configured as in the reference"
else
    fail "Tile calculator differs from the reference (diff above)"
fi

# A 50 GeV muon crosses the three Tile samples: hits in every event, between 10 and 300 MeV.
events=$(grep -c "^event .* Tile hits" "${muons}" || true)
good=$(awk '/^event / && $4 == "Tile" && $3 > 0 && $7 > 10 && $7 < 300 {n++} END {print n + 0}' \
    "${muons}")
if [[ "${events}" -eq 4 && "${good}" -eq 4 ]]; then
    echo "ok: 50 GeV muons leave between 10 and 300 MeV of Tile hits"
else
    fail "${good} of ${events} muon events within 10 to 300 MeV of Tile hits"
fi

# A 50 GeV electron showers in the LAr: below 10 MeV in the Tile.
events=$(grep -c "^event .* Tile hits" "${electrons}" || true)
good=$(awk '/^event / && $4 == "Tile" && $7 < 10 {n++} END {print n + 0}' "${electrons}")
if [[ "${events}" -eq 4 && "${good}" -eq 4 ]]; then
    echo "ok: 50 GeV electrons leave below 10 MeV of Tile hits"
else
    fail "${good} of ${events} electron events below 10 MeV of Tile hits"
fi
exit "${status}"
