#!/usr/bin/env bash
# Exports the LAr alignment of the reference simulation to a text table
# (issue #4). The reference (tag s4676) applies it to the GeoModel tree before
# building the Geant4 geometry, but a GeoModel database keeps only the default
# position of each alignable transform (GeoModelIO, WriteGeoModel.cpp, uses
# getDefTransform), so lorentzet applies it itself, from this table.
#
# The payload is the one the reference reads for run 350000: folder /LAR/Align,
# tag LARAlign-IOVDEP-01 under OFLCOND-MC21-SDR-RUN4-05, stored in a conditions
# file on the public CVMFS repository atlas-condb.cern.ch (SOURCES.md).
# scripts/dump_geometry.sh logs the same folder, tag and object size.
#
# Usage: scripts/export_lar_alignment.sh
# Needs apptainer on the host and CVMFS mounted at /cvmfs.
# Writes inputs/lar_alignment.txt.
set -euo pipefail

readonly dataset=/cvmfs/atlas-condb.cern.ch/repo/conditions/cond09/cond09_mc.000114.gen.COND
readonly payload=${dataset}/cond09_mc.000114.gen.COND._0003.pool.root

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
inputs="${top}/inputs"
mkdir -p "${inputs}"

cat >"${inputs}/export_lar_alignment.py" <<PYTHON
import ROOT

payload = ROOT.TFile.Open("${payload}")
tree = payload.Get("CollectionTree")
tree.GetEntry(0)
alignment = tree.DetCondKeyTrans__LAR_Align
with open("lar_alignment.txt.part", "w") as table:
    table.write("# LAr alignment of the reference simulation (tag s4676, run 350000)\n")
    table.write("# folder /LAR/Align, tag LARAlign-IOVDEP-01, from ${payload}\n")
    table.write("# key, then the 3x4 transform row by row: xx xy xz dx yx yy yz dy zx zy zz dz\n")
    table.write("# lengths in mm\n")
    for key, transform in alignment.keyTrans():
        values = [transform(i, j) for i in range(3) for j in range(4)]
        table.write(str(key) + " " + " ".join(repr(v) for v in values) + "\n")
PYTHON

rm -f "${inputs}/lar_alignment.txt.part"
set +e
in_athena inputs python export_lar_alignment.py
status=$?
set -e
rm -f "${inputs}/export_lar_alignment.py"
if [[ ${status} -ne 0 || ! -s "${inputs}/lar_alignment.txt.part" ]]; then
    echo "The export failed (status ${status})" >&2
    exit 1
fi

finish_table "${inputs}/lar_alignment.txt"
echo "Wrote inputs/lar_alignment.txt"
