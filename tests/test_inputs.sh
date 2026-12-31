#!/usr/bin/env bash
# Checks that lorentzet-simulate refuses damaged input tables, an output that would destroy the
# input, and options it cannot read (tests/README.md, issue #72). Needs the inputs of scripts/ in
# inputs/ and the build of scripts/build.sh.
#
# Usage: tests/test_inputs.sh
set -euo pipefail

# shellcheck source=tests/common.sh
source "${BASH_SOURCE[0]%/*}/common.sh"

work=build/test_inputs
rm -rf "${work}"
mkdir -p "${work}"
readonly evnt=inputs/epos900311_3.EVNT.root

# refused NAME MESSAGE OPTIONS...: the program must fail and say MESSAGE.
refused() {
    local name=$1 message=$2
    shift 2
    if scripts/run.sh build/lorentzet-simulate --events 0 "$@" >"${work}/${name}.log" 2>&1; then
        fail "${name}: accepted (${work}/${name}.log)"
    elif grep -q "^lorentzet-simulate: .*${message}" "${work}/${name}.log"; then
        echo "ok: ${name} refused"
    else
        fail "${name}: refused for another reason (${work}/${name}.log)"
    fi
}

# Each table without its last lines, and one that lost lines in the middle.
damaged() {
    local name=$1 table=$2
    mkdir -p "${work}/${name}"
    ln -sr inputs/* "${work}/${name}/"
    rm "${work}/${name}/${table}.txt"
    cat >"${work}/${name}/${table}.txt"
    refused "${name}" "${table}.txt is not complete" --inputs "${work}/${name}" --evnt "${evnt}"
}
for table in lar_alignment emec_data tile_lookup lar_cells lar_geometry extra_particles envelopes; do
    head -n -2 "inputs/${table}.txt" | damaged "${table}_cut" "${table}"
done
grep -v '^pmt ' inputs/tile_lookup.txt | damaged tile_lookup_without_pmts tile_lookup

# The output must not be the input, nor a directory.
cp "${evnt}" "${work}/input.root"
refused output_is_input "is the input" --evnt "${work}/input.root" --output "${work}/input.root"
if ! cmp -s "${evnt}" "${work}/input.root"; then
    fail "the input was changed"
fi
mkdir "${work}/directory"
refused output_is_directory "is not a file" --output "${work}/directory"

# Numbers with trailing text or out of range.
refused seed_with_text "option --seed does not take 5x" --seed 5x
refused negative_energy "option --energy does not take -1" --energy -1
refused negative_skip "option --skip-events does not take -1" --skip-events -1
exit "${status}"
