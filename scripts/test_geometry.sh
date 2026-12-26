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
# The physical volumes keep the names the builder gives them, as in the reference, where
# PVNotifier is off (G4GeometryToolConfig.py): the field manager of the muons in the calorimeter
# finds the physical volume LArBarrel by that name (G4FieldConfig.py).
if scripts/run.sh build/lorentzet-geometry --tree 3 2>&1 | grep -E "^      LArBarrel \[" >/dev/null; then
    echo "ok: the physical volume LArBarrel keeps its name"
else
    echo "FAILED: no physical volume named LArBarrel" >&2
    status=1
fi
exit "${status}"
