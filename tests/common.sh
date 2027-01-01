# Sourced, not run, by the test scripts: they run from the top of the repository, record each
# failed check with fail and end with the status.
# shellcheck shell=bash
# The test script that sources this file ends with the status.
# shellcheck disable=SC2034

top=$(cd "${BASH_SOURCE[0]%/*}/.." && pwd -P)
cd "${top}" || exit 1

status=0
fail() {
    echo "FAILED: $*" >&2
    status=1
}
