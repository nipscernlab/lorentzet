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

readonly release=25.0.62
readonly payload=/cvmfs/atlas-condb.cern.ch/repo/conditions/cond09/cond09_mc.000114.gen.COND/cond09_mc.000114.gen.COND._0003.pool.root
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9

top=$(git rev-parse --show-toplevel)
inputs="${top}/inputs"
mkdir -p "${inputs}/home"

cat >"${inputs}/export_lar_alignment.py" <<PYTHON
import ROOT

payload = ROOT.TFile.Open("${payload}")
tree = payload.Get("CollectionTree")
tree.GetEntry(0)
alignment = tree.DetCondKeyTrans__LAR_Align
with open("lar_alignment.txt", "w") as table:
    table.write("# LAr alignment of the reference simulation (tag s4676, run 350000)\n")
    table.write("# folder /LAR/Align, tag LARAlign-IOVDEP-01, from ${payload}\n")
    table.write("# key, then the 3x4 transform row by row: xx xy xz dx yx yy yz dy zx zy zz dz\n")
    table.write("# lengths in mm\n")
    for key, transform in alignment.keyTrans():
        values = [transform(i, j) for i in range(3) for j in range(4)]
        table.write(str(key) + " " + " ".join(repr(v) for v in values) + "\n")
PYTHON

# The status of this script is the status of the export, its last command.
cat >"${inputs}/export_lar_alignment_inside.sh" <<INSIDE
unset KRB5CCNAME X509_USER_PROXY
export HOME=/w/inputs/home
cd /w/inputs
export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
source "\${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
asetup Athena,${release} >asetup.log 2>&1
python export_lar_alignment.py
INSIDE

rm -f "${inputs}/lar_alignment.txt"
status=0
apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}" \
    bash /w/inputs/export_lar_alignment_inside.sh || status=$?
rm -rf "${inputs:?}/home" "${inputs}/export_lar_alignment_inside.sh" \
    "${inputs}/export_lar_alignment.py" "${inputs}/asetup.log" "${inputs}/.asetup.save"
if [[ ${status} -ne 0 || ! -s "${inputs}/lar_alignment.txt" ]]; then
    echo "The export failed (status ${status})" >&2
    exit 1
fi

echo "Wrote inputs/lar_alignment.txt"
