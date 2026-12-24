#!/usr/bin/env bash
# Generates the EVNT file of the reference input (issue #8): minimum bias of EPOS LHC at 14 TeV, with
# the job option of dataset 900311 from the MCJobOptions area of CVMFS and Gen_tf of AthGeneration
# 23.6.69, in the AlmaLinux 9 container of ATLAS. Nothing here needs a CERN account.
#
# The job option of 900311 uses GeV without importing it, and releases 23.6 no longer define it for
# old job options, so the script prepends the import to a copy of it; the rest of the file is the one
# on CVMFS.
#
# Usage: scripts/generate_evnt.sh EVENTS SEED
# Writes inputs/epos900311_SEED.EVNT.root and keeps the logs in build/generate_evnt_SEED/.
set -euo pipefail

readonly release=23.6.69
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9
readonly job_options=/cvmfs/atlas.cern.ch/repo/sw/Generators/MCJobOptions/900xxx/900311
readonly job_option=mc.Epos_minbias_inelastic_lowjetphoton.py

if [[ $# -ne 2 ]]; then
    echo "usage: scripts/generate_evnt.sh EVENTS SEED" >&2
    exit 2
fi
events=$1
seed=$2

top=$(git rev-parse --show-toplevel)
work="build/generate_evnt_${seed}"
rm -rf "${top:?}/${work}"
mkdir -p "${top}/${work}/900311" "${top}/build/home" "${top}/inputs"
{
    echo "from AthenaCommon.SystemOfUnits import GeV"
    cat "${job_options}/${job_option}"
} >"${top}/${work}/900311/${job_option}"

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
        asetup AthGeneration,'"${release}"' >asetup.log 2>&1
        Gen_tf.py --ecmEnergy=14000. --jobConfig="/w/$1/900311" --randomSeed="$2" \
            --maxEvents="$3" --outputEVNTFile=evnt.root >gen.log 2>&1
    ' generate "${work}" "${seed}" "${events}"

mv "${top}/${work}/evnt.root" "${top}/inputs/epos900311_${seed}.EVNT.root"
echo "wrote inputs/epos900311_${seed}.EVNT.root"
