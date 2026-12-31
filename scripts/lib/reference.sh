# Sourced, not run. The reference of lorentzet (docs/reproduce.md, "The reference") and the way
# into its containers, for every script that needs them: a change of release, geometry tag,
# conditions tag or container image is made here only.
# shellcheck shell=bash
# Not every script uses every constant.
# shellcheck disable=SC2034

readonly release=25.0.62
readonly geometry=ATLAS-P2-RUN4-05-00-00
readonly conditions=OFLCOND-MC21-SDR-RUN4-05
readonly run=350000
readonly image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-almalinux9
# The events are generated with the release that validated the job options (docs/reproduce.md,
# D32), which runs in the CentOS 7 container.
readonly generation_release=21.6.65
readonly generation_image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-centos7

top=$(git rev-parse --show-toplevel)
readonly top

# in_container IMAGE PROJECT DIRECTORY COMMAND [ARGUMENTS...]
# Runs COMMAND in the container IMAGE, with the release PROJECT of ATLAS set up from CVMFS, from
# DIRECTORY of the repository, which is mounted at /w. Returns the status of COMMAND. Nothing of
# the host goes in but CVMFS and the repository: no home directory, no environment, no
# credential. Needs apptainer on the host and CVMFS mounted at /cvmfs.
in_container() {
    local container_image=$1 project=$2 directory=$3
    shift 3
    # The tests run under CTest inside the container, and call the scripts that enter it.
    if [[ "${LORENTZET_PROJECT:-}" == "${project}" ]]; then
        (cd "${top}/${directory}" && "$@")
        return
    fi
    mkdir -p "${top}/build/home" "${top}/build/tmp"
    # The command is passed as positional parameters, so that no argument is split or expanded
    # twice. The script in single quotes is expanded inside the container, not here.
    # shellcheck disable=SC2016
    apptainer exec --cleanenv --contain --no-home -B /cvmfs -B "${top}:/w" "${container_image}" \
        bash -c '
            unset KRB5CCNAME X509_USER_PROXY
            export HOME=/w/build/home
            # The /tmp of a contained apptainer session is small, and linking against the Geant4
            # of the release, built with link-time optimisation, writes large temporary files.
            export TMPDIR=/w/build/tmp
            # asetup writes .asetup.save where it runs, so it runs in build/.
            cd /w/build
            export ATLAS_LOCAL_ROOT_BASE=/cvmfs/atlas.cern.ch/repo/ATLASLocalRootBase
            source "${ATLAS_LOCAL_ROOT_BASE}/user/atlasLocalSetup.sh" -q
            if ! asetup "$1" >asetup.log 2>&1; then
                echo "asetup $1 failed (build/asetup.log)" >&2
                exit 1
            fi
            export LORENTZET_PROJECT=$1
            cd "/w/$2"
            shift 2
            exec "$@"
        ' container "${project}" "${directory}" "$@"
}

# in_athena DIRECTORY COMMAND [ARGUMENTS...]: in the container and release of the reference.
in_athena() {
    in_container "${image}" "Athena,${release}" "$@"
}

# in_generation DIRECTORY COMMAND [ARGUMENTS...]: in the container and release of the generation.
in_generation() {
    in_container "${generation_image}" "AthGeneration,${generation_release}" "$@"
}
