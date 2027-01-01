#!/usr/bin/env bash
# Simulates the events of an EVNT file with Athena 25.0.62 and the configuration of the reference,
# tag s4676 (docs/reproduce.md, "The reference"), in the AlmaLinux 9 container of ATLAS. The
# conditions and the geometry database are read from CVMFS and the public Frontier servers
# (SOURCES.md); nothing here needs a CERN account.
#
# Usage: scripts/simulate_athena.sh EVNT EVENTS OUTPUT
# Writes the HITS file OUTPUT and keeps the logs in build/simulate_athena/, in a directory
# with the name of OUTPUT, so that runs with different outputs can go at once.
set -euo pipefail

if [[ $# -ne 3 ]]; then
    echo "usage: scripts/simulate_athena.sh EVNT EVENTS OUTPUT" >&2
    exit 2
fi
evnt=$(realpath "$1")
events=$2
output=$(realpath -m "$3")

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
    --preExec="EVNTtoHITS:flags.IOVDb.UseCREST=False" >"${top}/${work}/sim.log" 2>&1

mv "${top}/${work}/hits.root" "${output}"
echo "Wrote ${output}"
