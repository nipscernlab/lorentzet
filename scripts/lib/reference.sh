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
# The events are generated with the release that the authors of the job options tested them with
# (docs/reproduce.md, D32), which runs in the CentOS 7 container.
readonly generation_release=21.6.65
readonly generation_image=/cvmfs/atlas.cern.ch/repo/containers/fs/singularity/x86_64-centos7

top=$(cd "${BASH_SOURCE[0]%/*}/../.." && pwd -P)
readonly top

# finish_table FILE: gives FILE.part, the table that an export has just written, its last line,
# "# end N" with the number of lines before it, and its name. The readers of lorentzet refuse a
# table without it (src/lorentzet/athena/InputTable.h).
finish_table() {
    local lines
    lines=$(wc -l <"$1.part")
    echo "# end ${lines}" >>"$1.part"
    mv "$1.part" "$1"
}

# table_state FILE
# Prints complete if FILE ends with the line of finish_table, incomplete otherwise.
table_state() {
    local last="" lines=0
    if [[ -s "$1" ]]; then
        last=$(tail -n 1 "$1")
        lines=$(wc -l <"$1")
    fi
    if [[ "${last}" == "# end $((lines - 1))" ]]; then
        echo complete
    else
        echo incomplete
    fi
}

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
            # Each run has its own log, so that several can start at once.
            log=$(mktemp "${TMPDIR}/asetup.XXXXXX")
            if ! asetup "$1" >"${log}" 2>&1; then
                echo "asetup $1 failed (build/tmp/${log##*/})" >&2
                exit 1
            fi
            rm "${log}"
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
