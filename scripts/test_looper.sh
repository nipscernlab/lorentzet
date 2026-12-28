#!/usr/bin/env bash
# Makes the looper killer of the reference fire and checks that it stops the run (tests/README.md).
# Needs the inputs of scripts/ in inputs/ and the build of scripts/build.sh.
#
# Usage: scripts/test_looper.sh
set -euo pipefail

top=$(git rev-parse --show-toplevel)
cd "${top}"

status=0
fail() {
    echo "FAILED: $*" >&2
    status=1
}

# With the step limit of the reference no track of a test event reaches it, so the test lowers it
# to 300: in the first event of a 50 GeV pion with seed 1 a track of the shower goes on for more
# than the 100 steps of verbose output that follow the limit, and is killed.
log=build/test_looper.log
simulation=0
scripts/run.sh build/lorentzet-simulate --particle pi- --events 2 --seed 1 \
    --looper-max-steps 300 >"${log}" 2>&1 || simulation=$?

if [[ "${simulation}" -ne 0 ]] \
    && grep -q "LooperKiller triggered" "${log}" \
    && grep -q "The event will abort now" "${log}" \
    && grep -q "^LooperKiller killed 1 tracks" "${log}" \
    && grep -q "event 0 was aborted by the looper killer" "${log}" \
    && ! grep -q "^event 0:" "${log}" \
    && ! grep -q "^event 1:" "${log}"; then
    echo "ok: a track at the step limit is killed, its event aborted and the run stopped with an error"
else
    fail "the looper killer did not stop the run as the reference does (${log})"
fi

exit "${status}"
