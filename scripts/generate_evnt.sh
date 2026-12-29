#!/usr/bin/env bash
# Generates an EVNT file of the reference input (issues #8 and #50) at 14 TeV, with the job option of
# the dataset from the MCJobOptions area of CVMFS and Gen_tf of AthGeneration 21.6.65, the release
# with which ATLAS validated the job options below (log.generate.short of merge requests 1094 and
# 1205 of mcjoboptions), in the CentOS 7 container of ATLAS. The two datasets are those that the
# Run 4 pile-up of ATLAS mixes:
#   900311  minimum bias of EPOS LHC, the default;
#   800831  minimum bias of Pythia 8 with a jet, a photon or a B hadron with a lepton at high pT.
# Nothing here needs a CERN account.
#
# Usage: scripts/generate_evnt.sh EVENTS SEED [DATASET]
# Writes inputs/epos900311_SEED.EVNT.root or inputs/pythia800831_SEED.EVNT.root and keeps the logs
# in build/generate_evnt_SEED/ or build/generate_evnt_800831_SEED/.
set -euo pipefail

readonly release=21.6.65
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-centos7
readonly job_options=/cvmfs/atlas.cern.ch/repo/sw/Generators/MCJobOptions

if [[ $# -lt 2 || $# -gt 3 ]]; then
    echo "usage: scripts/generate_evnt.sh EVENTS SEED [DATASET]" >&2
    exit 2
fi
events=$1
seed=$2
dataset=${3:-900311}

top=$(git rev-parse --show-toplevel)
case "${dataset}" in
    900311)
        job_option=mc.Epos_minbias_inelastic_lowjetphoton.py
        name=epos900311
        work="build/generate_evnt_${seed}"
        ;;
    800831)
        job_option=mc.Py8EG_minbias_inelastic_highjetphotonlepton.py
        name=pythia800831
        work="build/generate_evnt_${dataset}_${seed}"
        ;;
    *)
        echo "dataset ${dataset} is not one of 900311 and 800831" >&2
        exit 2
        ;;
esac
rm -rf "${top:?}/${work}"
mkdir -p "${top}/${work}/${dataset}" "${top}/build/home" "${top}/inputs"
cp "${job_options}/${dataset:0:3}xxx/${dataset}/${job_option}" "${top}/${work}/${dataset}/"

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
        Gen_tf.py --ecmEnergy=14000. --jobConfig="/w/$1/$4" --randomSeed="$2" \
            --maxEvents="$3" --outputEVNTFile=evnt.root >gen.log 2>&1
    ' generate "${work}" "${seed}" "${events}" "${dataset}"

mv "${top}/${work}/evnt.root" "${top}/inputs/${name}_${seed}.EVNT.root"
echo "wrote inputs/${name}_${seed}.EVNT.root"
