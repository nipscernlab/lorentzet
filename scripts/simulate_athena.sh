#!/usr/bin/env bash
# Simulates the events of an EVNT file with Athena 25.0.62 and the configuration of the reference,
# tag s4676 (docs/reproduce.md, "The reference"), in the AlmaLinux 9 container of ATLAS. The
# conditions and the geometry database are read from CVMFS and the public Frontier servers
# (SOURCES.md); nothing here needs a CERN account.
#
# Usage: scripts/simulate_athena.sh EVNT EVENTS OUTPUT
# Writes the HITS file OUTPUT and keeps the logs in build/simulate_athena/.
set -euo pipefail

readonly release=25.0.62
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9

if [[ $# -ne 3 ]]; then
    echo "usage: scripts/simulate_athena.sh EVNT EVENTS OUTPUT" >&2
    exit 2
fi
evnt=$(realpath "$1")
events=$2
output=$(realpath -m "$3")

top=$(git rev-parse --show-toplevel)
work="build/simulate_athena"
rm -rf "${top:?}/${work}"
mkdir -p "${top}/${work}" "${top}/build/home"
case "${evnt}" in "${top}"/*) ;; *)
    echo "simulate_athena.sh: ${evnt} is not inside the repository" >&2
    exit 2
    ;;
esac

# The arguments are passed as positional parameters, and the script in single quotes is expanded
# inside the container, not here.
# shellcheck disable=SC2016
apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${image}" \
    bash -c '
        unset KRB5CCNAME X509_USER_PROXY
        export HOME=/w/build/home
        cd "/w/$1"
        export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
        source "${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
        asetup Athena,'"${release}"' >asetup.log 2>&1
        export ATHENA_CORE_NUMBER=1
        Sim_tf.py --CA --multithreaded=False --inputEVNTFile="/w/$2" --outputHITSFile=hits.root \
            --maxEvents="$3" --simulator=FullG4MT_QS \
            --geometryVersion=default:ATLAS-P2-RUN4-05-00-00 \
            --conditionsTag=default:OFLCOND-MC21-SDR-RUN4-05 \
            --preInclude=EVNTtoHITS:Campaigns.MC23PhaseIISimulation \
            --postInclude=default:PyJobTransforms.UseFrontier \
            --preExec="EVNTtoHITS:flags.IOVDb.UseCREST=False" >sim.log 2>&1
    ' simulate "${work}" "${evnt#"${top}"/}" "${events}"

mv "${top}/${work}/hits.root" "${output}"
echo "wrote ${output}"
