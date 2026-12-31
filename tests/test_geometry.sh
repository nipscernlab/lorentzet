#!/usr/bin/env bash
# Builds the world of the reference and compares it with what Athena reports (tests/README.md).
# Needs the inputs of scripts/ in inputs/ and the build of scripts/build.sh.
#
# Usage: tests/test_geometry.sh
set -euo pipefail

# shellcheck source=tests/common.sh
source "${BASH_SOURCE[0]%/*}/common.sh"

output=build/test_geometry.log
scripts/run.sh build/lorentzet-geometry >"${output}" 2>&1

pattern='No volumes matching.*|Set VoxelDensity for .*|not in G4 logical volume store.*'
if grep -o -E "${pattern}" "${output}" | diff -u tests/reference/regions_and_voxels.txt -; then
    echo "ok: regions and voxel densities as in the reference"
else
    fail "regions or voxel densities differ from the reference (diff above)"
fi

# Each key of the LAr alignment moves one transform, by the translation in /LAR/Align, or by none
# when the folder has no entry for it (tests/reference/lar_alignment.txt).
if grep -E "^  LAr alignment " "${output}" | sed -e 's/^  LAr alignment //' \
    | diff -u -I '^#' tests/reference/lar_alignment.txt -; then
    echo "ok: the 20 LAr alignment keys are applied once each, with the translations of /LAR/Align"
else
    fail "the LAr alignment differs from the reference (diff above)"
fi
# The FCAL modules, which the frozen showers place their energy in, sit where Athena puts them and
# have the size it gives them (tests/reference/fcal_modules.txt, from
# scripts/export_fcal_modules.sh), to 1e-9 in every entry.
if grep -E "^  FCAL module " "${output}" | sed -e 's/^  FCAL module //' \
    | awk 'NR == FNR { if ($0 !~ /^#/) { reference[++n] = $0 } next }
         { ++m; if (split(reference[m], r, " ") != NF || NF != 17) bad = 1
           for (i = 1; i <= NF; ++i) { d = $i - r[i]; if (d < 0) d = -d; if (d > 1e-9) bad = 1 } }
         END { exit (bad || n != 6 || m != 6) }' tests/reference/fcal_modules.txt -; then
    echo "ok: the FCAL modules as in the reference"
else
    fail "the FCAL modules differ from the reference"
fi
# The physical volumes keep the names the builder gives them, as in the reference, where
# PVNotifier is off (G4GeometryToolConfig.py): the field manager of the muons in the calorimeter
# finds the physical volume LArBarrel by that name (G4FieldConfig.py).
if scripts/run.sh build/lorentzet-geometry --tree 3 2>&1 \
    | grep -E "^      LArBarrel \[" >/dev/null; then
    echo "ok: the physical volume LArBarrel keeps its name"
else
    fail "no physical volume named LArBarrel"
fi
exit "${status}"
