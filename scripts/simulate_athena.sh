#!/usr/bin/env bash
# Simulates the events of an EVNT file with Athena 25.0.62 and the configuration of the reference,
# tag s4676 (docs/reproduce.md, "The reference"), in the AlmaLinux 9 container of ATLAS. The
# conditions and the geometry database are read from CVMFS and the public Frontier servers
# (SOURCES.md); nothing here needs a CERN account.
#
# Usage: scripts/simulate_athena.sh EVNT EVENTS OUTPUT [STREAM]
# STREAM names the random stream that seeds Geant4, Geant4 in the reference; another name gives the
# same events other random numbers, for a comparison of the reference with itself (D45).
# Writes the HITS file OUTPUT and keeps the logs in build/simulate_athena/, in a directory
# with the name of OUTPUT, so that runs with different outputs can go at once.
set -euo pipefail

if [[ $# -lt 3 || $# -gt 4 ]]; then
    echo "usage: scripts/simulate_athena.sh EVNT EVENTS OUTPUT [STREAM]" >&2
    exit 2
fi
evnt=$(realpath "$1")
events=$2
output=$(realpath -m "$3")
stream=${4:-Geant4}
readonly geant4="cfg.getEventAlgo('ISF_Kernel_FullG4MT_QS').SimulationTools['ISF_FullGeant4Tool']"

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
work="build/simulate_athena/$(basename "${output}")"
rm -rf "${top:?}/${work}"
mkdir -p "${top}/${work}" "$(dirname "${output}")"
if [[ "${evnt}" != "${top}"/* ]]; then
    echo "simulate_athena.sh: ${evnt} is not inside the repository" >&2
    exit 2
fi

in_athena "${work}" env ATHENA_CORE_NUMBER=1 Sim_tf.py --CA --multithreaded=False \
    --inputEVNTFile="/w/${evnt#"${top}"/}" --outputHITSFile=hits.root \
    --maxEvents="${events}" --simulator=FullG4MT_QS \
    --geometryVersion="default:${geometry}" --conditionsTag="default:${conditions}" \
    --preInclude=EVNTtoHITS:Campaigns.MC23PhaseIISimulation \
    --postInclude=default:PyJobTransforms.UseFrontier \
    --preExec="EVNTtoHITS:flags.IOVDb.UseCREST=False" \
    --postExec="EVNTtoHITS:${geant4}.RandomStreamName = '${stream}'" \
    >"${top}/${work}/sim.log" 2>&1

mv "${top}/${work}/hits.root" "${output}"
echo "Wrote ${output}"
