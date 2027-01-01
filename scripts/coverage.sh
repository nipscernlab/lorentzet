#!/usr/bin/env bash
# Measures how much of src/ the tests run and fails below the floor (GUIDELINES.md section 6). It
# builds with gcov counters, runs every test and writes the lines covered in each file to
# build/coverage.txt. The Athena code of third_party/ is not counted. The build stays instrumented:
# run scripts/build.sh afterwards for the normal one.
#
# Usage: scripts/coverage.sh [JOBS]
set -euo pipefail

# Percentage of lines. It only goes up: raise it when the tests cover more.
readonly floor=90
# gcov of the compiler of the build; gcovr is the one of the LCG view (SOURCES.md).
readonly gcov=/cvmfs/sft.cern.ch/lcg/releases/gcc/14.2.0-2f0a0/x86_64-el9/bin/gcov

top=$(cd "${BASH_SOURCE[0]%/*}/.." && pwd -P)
cd "${top}"

scripts/produce_inputs.sh
LORENTZET_COVERAGE=ON scripts/build.sh "${1:-4}"
find build -name '*.gcda' -delete
scripts/run.sh ctest --test-dir build --output-on-failure --parallel 4

scripts/run_python.sh gcovr --root /w --object-directory build --gcov-executable "${gcov}" \
    --filter 'src/' --txt build/coverage.txt --print-summary --fail-under-line "${floor}"
