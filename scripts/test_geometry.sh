#!/usr/bin/env bash
# Builds the world of the reference and compares it with what Athena reports (tests/README.md).
# Needs the inputs of scripts/ in inputs/ and the build of scripts/build.sh.
#
# Usage: scripts/test_geometry.sh
set -euo pipefail

top=$(git rev-parse --show-toplevel)
cd "${top}"

output=build/test_geometry.log
scripts/run.sh build/lorentzet-geometry >"${output}" 2>&1

status=0
pattern='No volumes matching.*|Set VoxelDensity for .*|not in G4 logical volume store.*'
if grep -o -E "${pattern}" "${output}" | diff -u tests/reference/regions_and_voxels.txt -; then
    echo "ok: regions and voxel densities as in the reference"
else
    echo "FAILED: regions or voxel densities differ from the reference (diff above)" >&2
    status=1
fi

aligned=$(grep -c -E "LAr alignment key [A-Z0-9_]+: 1 transform" "${output}" || true)
if [[ "${aligned}" -eq 20 ]]; then
    echo "ok: the 20 LAr alignment keys are applied once each"
else
    echo "FAILED: ${aligned} of the 20 LAr alignment keys applied once" >&2
    status=1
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
    echo "FAILED: the FCAL modules differ from the reference" >&2
    status=1
fi
# The physical volumes keep the names the builder gives them, as in the reference, where
# PVNotifier is off (G4GeometryToolConfig.py): the field manager of the muons in the calorimeter
# finds the physical volume LArBarrel by that name (G4FieldConfig.py).
if scripts/run.sh build/lorentzet-geometry --tree 3 2>&1 \
    | grep -E "^      LArBarrel \[" >/dev/null; then
    echo "ok: the physical volume LArBarrel keeps its name"
else
    echo "FAILED: no physical volume named LArBarrel" >&2
    status=1
fi
exit "${status}"
