#!/usr/bin/env bash
# Simulates single particles through the LAr calorimeters and checks the LAr hits (tests/README.md).
# Needs the inputs of scripts/ in inputs/ and the build of scripts/build.sh.
#
# Usage: tests/test_lar.sh
set -euo pipefail

# shellcheck source=tests/common.sh
source "${BASH_SOURCE[0]%/*}/common.sh"

# One run per calorimeter: 50 GeV electrons in the EMB, the EMEC and the FCAL, 50 GeV pions in the
# HEC, four events each.
declare -A runs=([emb]="e- 0.35" [emec]="e- 2.0" [fcal]="e- 3.8" [hec]="pi- 2.0")
for name in emb emec fcal hec; do
    read -r particle eta <<<"${runs[${name}]}"
    scripts/run.sh build/lorentzet-simulate --particle "${particle}" --eta "${eta}" --events 4 \
        --seed 1 >"build/test_lar_${name}.log" 2>&1
done

# The calculators report the same Birks constants and read the same maps as in the log of the
# reference. Athena prints a component name longer than 18 characters as its first 15 and "...".
if awk '/^INFO +: [^ ]+ Use Birks/ {
            name = $3
            if (length(name) > 18) name = substr(name, 1, 15) "..."
            sub(/^INFO +: [^ ]+ /, "")
            print name " " $0
        }
        /^(filename|fileLocation|Eta Map read) / { print }' build/test_lar_emb.log \
    | LC_ALL=C sort | diff -u tests/reference/lar_calculators.txt -; then
    echo "ok: LAr calculators configured as in the reference"
else
    fail "LAr calculators differ from the reference (diff above)"
fi

# The frozen showers read the same shower libraries, from the same public files, as in the log of
# the reference.
if grep "LArG4ShowerLibSvc" build/test_lar_fcal.log \
    | grep -o -E "(Resolving input filename to .*|FCAL[12]/[0-9]+: .*)$" \
    | diff -u tests/reference/shower_libraries.txt -; then
    echo "ok: shower libraries as in the reference"
else
    fail "shower libraries differ from the reference (diff above)"
fi

# Every hit gets a cell of the identifier tables.
for name in emb emec fcal hec; do
    if ! grep -q "^LAr fields without a cell in the identifier tables: 0$" \
        "build/test_lar_${name}.log"; then
        fail "the ${name} run has LAr fields without a cell (build/test_lar_${name}.log)"
    else
        echo "ok: every LAr hit of the ${name} run has a cell of the identifier tables"
    fi
done

# check RUN COLLECTION MIN MAX TEXT: in every event the collection holds hits of a total energy
# between MIN and MAX MeV.
check() {
    local log="build/test_lar_$1.log"
    local events good
    events=$(grep -c "^event .* $2 hits" "${log}" || true)
    good=$(awk -v collection="$2" -v low="$3" -v high="$4" \
        '/^event / && $4 == collection && $3 > 0 && $7 > low && $7 < high {n++}
         END {print n + 0}' "${log}")
    if [[ "${events}" -eq 4 && "${good}" -eq 4 ]]; then
        echo "ok: $5"
    else
        fail "${good} of ${events} events: $5"
    fi
}
check emb LArHitEMB 6000 14000 "50 GeV electrons leave 6 to 14 GeV of EMB hits"
check emec LArHitEMEC 3000 7500 "50 GeV electrons leave 3 to 7.5 GeV of EMEC hits"
check fcal LArHitFCAL 300 1000 "50 GeV electrons leave 0.3 to 1 GeV of FCAL hits"
check hec LArHitHEC 10 5000 "50 GeV pions leave 10 MeV to 5 GeV of HEC hits"
exit "${status}"
