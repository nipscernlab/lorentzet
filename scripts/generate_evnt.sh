#!/usr/bin/env bash
# Generates an EVNT file of the reference input (issues #8 and #50) at 14 TeV, with the job option
# of the dataset from the MCJobOptions area of CVMFS and Gen_tf of AthGeneration 21.6.65, the
# release with which the authors of the job options below tested them (log.generate.short of merge
# requests 1094 and 1205 of mcjoboptions), in the CentOS 7 container of ATLAS. The two datasets are
# those of the validation (docs/reproduce.md, D43 and D58):
#   900311  minimum bias of EPOS LHC, the default;
#   800831  minimum bias of Pythia 8 with a jet, a photon or a B hadron with a lepton at high pT.
# Nothing here needs a CERN account.
#
# Usage: scripts/generate_evnt.sh EVENTS SEED [DATASET [FIRST_EVENT]]
# The events are numbered from FIRST_EVENT, 1 by default. The vertex and the random numbers of the
# simulation of an event come from its number, so files that are used together need different
# numbers, not only different seeds.
# Writes inputs/epos900311_SEED.EVNT.root or inputs/pythia800831_SEED.EVNT.root, with _fromN after
# SEED when the events start at another number N, and keeps the logs in build/generate_evnt_NAME/.
# An existing file is not written again: delete it first.
set -euo pipefail

readonly job_options=/cvmfs/atlas.cern.ch/repo/sw/Generators/MCJobOptions

if [[ $# -lt 2 || $# -gt 4 ]]; then
    echo "usage: scripts/generate_evnt.sh EVENTS SEED [DATASET [FIRST_EVENT]]" >&2
    exit 2
fi
events=$1
seed=$2
dataset=${3:-900311}
first_event=${4:-1}

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
case "${dataset}" in
    900311)
        job_option=mc.Epos_minbias_inelastic_lowjetphoton.py
        name=epos900311
        ;;
    800831)
        job_option=mc.Py8EG_minbias_inelastic_highjetphotonlepton.py
        name=pythia800831
        ;;
    *)
        echo "dataset ${dataset} is not one of 900311 and 800831" >&2
        exit 2
        ;;
esac
name+=_${seed}
if [[ "${first_event}" != 1 ]]; then
    name+=_from${first_event}
fi
output="inputs/${name}.EVNT.root"
if [[ -e "${top}/${output}" ]]; then
    echo "generate_evnt.sh: ${output} exists already" >&2
    exit 1
fi
work="build/generate_evnt_${name}"
rm -rf "${top:?}/${work}"
mkdir -p "${top}/${work}/${dataset}" "${top}/inputs"
cp "${job_options}/${dataset:0:3}xxx/${dataset}/${job_option}" "${top}/${work}/${dataset}/"

in_generation "${work}" Gen_tf.py --ecmEnergy=14000. \
    --jobConfig="/w/${work}/${dataset}" --randomSeed="${seed}" --maxEvents="${events}" \
    --firstEvent="${first_event}" \
    --outputEVNTFile=evnt.root >"${top}/${work}/gen.log" 2>&1

mv "${top}/${work}/evnt.root" "${top}/${output}"
echo "Wrote ${output}"
