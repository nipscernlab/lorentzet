#!/usr/bin/env bash
# Runs the overlap check of Athena 25.0.62 on the geometry of the reference, tag s4676
# (docs/reproduce.md, "The reference"), in the AlmaLinux 9 container of ATLAS. The check is the
# VolumeDebugger user action of Athena (Simulation/G4Utilities/G4DebuggingTools), added to the
# simulation of one event; it runs at the start of the run, on every placed volume, with the
# 1000 points per volume and the zero tolerance that lorentzet-geometry --overlaps uses. The
# action removes the EMEC wheels from the geometry before it checks.
#
# Usage: scripts/check_overlaps_athena.sh EVNT OUTPUT
# Writes to OUTPUT one line per pair of overlapping volumes, with the number of reports, and
# keeps the logs in build/overlaps_athena/. About 25 minutes on one core.
set -euo pipefail

if [[ $# -ne 2 ]]; then
    echo "usage: scripts/check_overlaps_athena.sh EVNT OUTPUT" >&2
    exit 2
fi
evnt=$(realpath "$1")
output=$(realpath -m "$2")

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
work="build/overlaps_athena"
rm -rf "${top:?}/${work}"
mkdir -p "${top}/${work}"
if [[ "${evnt}" != "${top}"/* ]]; then
    echo "check_overlaps_athena.sh: ${evnt} is not inside the repository" >&2
    exit 2
fi

action=G4DebuggingTools.G4DebuggingToolsConfig.VolumeDebuggerToolCfg
flags="flags.IOVDb.UseCREST=False; flags.Sim.OptionalUserActionList+=[\"${action}\"]"
tool='[t for s in cfg.getServices() if hasattr(s, "UserActionTools")'
tool+=' for t in s.UserActionTools if "VolumeDebugger" in t.getName()][0]'
settings="d = ${tool}; d.RunGeoTest = True; d.Verbose = True; d.DumpGDML = False"
settings+="; d.Resolution = 1000; d.Tolerance = 0."

# The transform ends with an error status, because it takes the overlap reports for errors of
# the job; the line that the check prints at its end tells whether it ran.
set +e
in_athena "${work}" env ATHENA_CORE_NUMBER=1 Sim_tf.py --CA --multithreaded=False \
    --inputEVNTFile="/w/${evnt#"${top}"/}" --outputHITSFile=hits.root \
    --maxEvents=1 --simulator=FullG4MT_QS \
    --geometryVersion="default:${geometry}" --conditionsTag="default:${conditions}" \
    --preInclude=EVNTtoHITS:Campaigns.MC23PhaseIISimulation \
    --postInclude=default:PyJobTransforms.UseFrontier \
    --preExec="EVNTtoHITS:${flags}" --postExec="EVNTtoHITS:${settings}" \
    >"${top}/${work}/sim.log" 2>&1
set -e

log="${top}/${work}/log.EVNTtoHITS"
if ! grep -q "VolumeDebugger .*Overlap check:" "${log}"; then
    echo "check_overlaps_athena.sh: the overlap check did not run, see ${log}" >&2
    exit 1
fi

# Each report names the volume in one line and its mother or sister in the next one.
mkdir -p "$(dirname "${output}")"
sed 's/^[0-9:]* *//' "${log}" \
    | awk '
        /Overlap is detected for volume/ { volume = $6; next }
        volume != "" && /^with its mother volume/ { print volume, "out of", $5; volume = "" }
        volume != "" && /^with / { print volume, "with", $2; volume = "" }
    ' \
    | sort \
    | uniq -c >"${output}"
checked=$(grep -c "Checking overlaps for volume" "${log}")
pairs=$(wc -l <"${output}")
echo "Wrote ${output}: ${pairs} pairs in ${checked} volumes checked"
