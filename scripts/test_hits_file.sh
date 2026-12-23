#!/usr/bin/env bash
# Writes hits files and checks them (tests/README.md): the layout of the ATLAS HITS files, the hits
# read back with the Athena converters, and the same hits read with uproot without ROOT or Athena.
# Needs the inputs of scripts/ in inputs/ and the build of scripts/build.sh.
#
# Usage: scripts/test_hits_file.sh
set -euo pipefail

top=$(git rev-parse --show-toplevel)
cd "${top}"

status=0
fail() {
    echo "FAILED: $*" >&2
    status=1
}

# Three runs of three events that fill every collection: electrons in the EMB and the Tile behind
# it, pions in the EMEC and the HEC, electrons in the FCAL.
declare -A runs=([barrel]="e- 0.35" [endcap]="pi- 2.0" [forward]="e- 3.8")
for name in barrel endcap forward; do
    read -r particle eta <<<"${runs[${name}]}"
    file="build/test_hits_${name}.root"
    scripts/run.sh build/lorentzet-simulate --particle "${particle}" --eta "${eta}" --events 3 \
        --seed 1 --output "${file}" >"build/test_hits_${name}.log" 2>&1
    grep '^event ' "build/test_hits_${name}.log" >"build/test_hits_${name}.simulated"
    scripts/run.sh build/lorentzet-read-hits "${file}" >"build/test_hits_${name}.read" \
        2>"build/test_hits_${name}.read.err"
    scripts/run_python.sh python scripts/read_hits.py "${file}" >"build/test_hits_${name}.python" \
        2>"build/test_hits_${name}.python.err"
done

# The layout is that of the ATLAS HITS files, with each class split into its members.
if scripts/run_python.sh python scripts/read_hits.py --layout build/test_hits_barrel.root \
    2>build/test_hits_layout.err | diff -u tests/reference/hits_file_layout.txt -; then
    echo "ok: the hits file has the classes and settings of the ATLAS HITS files"
else
    fail "the layout of the hits file differs from the reference (diff above)"
fi

# The Athena converters read back the hits that were written: the same number in each collection,
# and the same energy within the precision of the 18 bit packing of the LAr energies.
for name in barrel endcap forward; do
    if paste -d ' ' "build/test_hits_${name}.simulated" "build/test_hits_${name}.read" | awk '
        {
            same = $1 == $9 && $2 == $10 && $3 == $11 && $4 == $12
            difference = $7 - $15
            if (difference < 0) difference = -difference
            if (!same || difference > 1e-3 * $7 + 1e-6) bad++
            n++
        }
        END { exit !(n == 15 && bad == 0) }'; then
        echo "ok: the ${name} hits read back with the Athena converters"
    else
        fail "the ${name} hits read back differ (build/test_hits_${name}.read)"
    fi
done

# uproot reads the same hits, with no ROOT and no Athena.
for name in barrel endcap forward; do
    if diff -u "build/test_hits_${name}.read" "build/test_hits_${name}.python"; then
        echo "ok: uproot reads the ${name} hits as the Athena converters do"
    else
        fail "uproot reads the ${name} hits differently (diff above)"
    fi
done

# Every LAr hit has a CaloCell_ID hash in the range of its calorimeter: the EM cells first, then
# the HEC and the FCAL cells, as the tables count them.
em=$(grep -c '^em ' inputs/lar_cells.txt)
hec=$(grep -c '^hec ' inputs/lar_cells.txt)
fcal=$(grep -c '^fcal ' inputs/lar_cells.txt)
for name in barrel endcap forward; do
    scripts/run_python.sh python scripts/read_hits.py --hashes "build/test_hits_${name}.root"
done >build/test_hits.hashes 2>build/test_hits.hashes.err
if awk -v em="${em}" -v hec="${hec}" -v fcal="${fcal}" '
    $2 == "none" { next }
    $1 == "LArHitEMB" || $1 == "LArHitEMEC" { low = 0; high = em }
    $1 == "LArHitHEC" { low = em; high = em + hec }
    $1 == "LArHitFCAL" { low = em + hec; high = em + hec + fcal }
    { seen[$1] = 1; if ($2 < low || $3 >= high) bad++ }
    END { exit !(length(seen) == 4 && bad == 0) }' build/test_hits.hashes; then
    echo "ok: every LAr hit has the hash of a cell of its calorimeter"
else
    fail "LAr hits with a hash outside their calorimeter (build/test_hits.hashes)"
fi
exit "${status}"
