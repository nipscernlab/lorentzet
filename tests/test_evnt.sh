#!/usr/bin/env bash
# Simulates the events of an EVNT file with lorentzet and with Athena and checks that both record
# the same input (tests/README.md, issue #8): the event information, the vertex of each event after
# the beam effects and every particle of the generator, and that scripts/validate.py compares their
# hits. Needs the inputs of scripts/ in inputs/, the EVNT file of scripts/generate_evnt.sh and the
# build of scripts/build.sh.
#
# Usage: tests/test_evnt.sh
set -euo pipefail

readonly evnt=inputs/epos900311_3.EVNT.root
readonly events=3

# shellcheck source=tests/common.sh
source "${BASH_SOURCE[0]%/*}/common.sh"

# The Athena converter reads the generator events of the EVNT file and writes them back unchanged.
if scripts/run.sh build/lorentzet-read-evnt --round-trip "${evnt}" >build/test_evnt_round_trip.log \
    2>&1 && grep -q '^round trip: identical$' build/test_evnt_round_trip.log; then
    echo "ok: the generator events of the EVNT file survive the Athena converter"
else
    fail "the round trip of the generator events failed (build/test_evnt_round_trip.log)"
fi

# The same events, simulated by Athena with the configuration of the reference and by lorentzet.
scripts/simulate_athena.sh "${evnt}" "${events}" build/test_evnt_athena.root \
    >build/test_evnt_athena.log 2>&1
scripts/run.sh build/lorentzet-simulate --evnt "${evnt}" --events "${events}" \
    --output build/test_evnt.root >build/test_evnt.log 2>&1

# Every hit of the events finds its cell in the identifier tables.
if grep -q "^LAr fields without a cell in the identifier tables: 0$" build/test_evnt.log \
    && grep -q "^Tile fields without a cell in the lookup: 0$" build/test_evnt.log; then
    echo "ok: every hit of the generator events has an identifier"
else
    fail "hits without an identifier (build/test_evnt.log)"
fi

# The reference requests the alignment of the ITk and never retrieves it, while it retrieves that of
# the LAr, the only one lorentzet applies (docs/reproduce.md, D57).
readonly reference_log=build/simulate_athena/test_evnt_athena.root/log.EVNTtoHITS
if grep -q 'Folder /Indet/Align is requested but no data retrieved' "${reference_log}" \
    && grep -q 'Folder /LAR/Align ' "${reference_log}" \
    && ! grep -q 'Folder /LAR/Align is requested but no data retrieved' "${reference_log}"; then
    echo "ok: the reference retrieves the LAr alignment and not that of the ITk"
else
    fail "the reference does not align only the LAr (${reference_log})"
fi

# Geant4 is seeded for each event from its event and run numbers (docs/reproduce.md, D59): the last
# event simulated on its own leaves the hits that it leaves after the others, and another seed gives
# other hits.
hits_of() { sed -n "s/^event $2: //p" "$1"; }
scripts/run.sh build/lorentzet-simulate --evnt "${evnt}" --skip-events $((events - 1)) \
    --output build/test_evnt_alone.root >build/test_evnt_alone.log 2>&1
scripts/run.sh build/lorentzet-simulate --evnt "${evnt}" --skip-events $((events - 1)) --seed 1 \
    >build/test_evnt_seed.log 2>&1
hits_of build/test_evnt.log $((events - 1)) >build/test_evnt_last.hits
hits_of build/test_evnt_alone.log 0 >build/test_evnt_alone.hits
hits_of build/test_evnt_seed.log 0 >build/test_evnt_seed.hits
lines=$(wc -l <build/test_evnt_last.hits)
if [[ ${lines} -eq 5 ]] \
    && cmp -s build/test_evnt_last.hits build/test_evnt_alone.hits \
    && ! cmp -s build/test_evnt_last.hits build/test_evnt_seed.hits; then
    echo "ok: the hits of an event depend on its numbers and the seed, not on the events before it"
else
    fail "an event simulated on its own has other hits, or the seed changes nothing" \
        "(build/test_evnt_last.hits, build/test_evnt_alone.hits, build/test_evnt_seed.hits)"
fi

# What the truth record of the Athena file holds, read with the Athena converter, and what the
# lorentzet file holds, read with uproot, without ROOT or Athena. Sorted, since the two readers
# print the lines in another order.
scripts/run.sh build/lorentzet-read-evnt --truth --vertices --event-info --particles \
    build/test_evnt_athena.root 2>build/test_evnt_athena.read.err \
    | grep -E '^(info |particle |event [0-9]+: first vertex)' \
    | LC_ALL=C sort >build/test_evnt_athena.input
scripts/run_python.sh python scripts/read_hits.py --truth build/test_evnt.root \
    2>build/test_evnt.input.err | LC_ALL=C sort >build/test_evnt.input

particles=$(grep -c '^particle ' build/test_evnt_athena.input || true)
lines=$(wc -l <build/test_evnt.input)
if [[ ${particles} -gt 0 ]] && diff -u build/test_evnt_athena.input build/test_evnt.input; then
    echo "ok: lorentzet records the event information, the vertices and the generator particles"
    echo "    of Athena: ${lines} identical lines"
else
    fail "the input recorded by lorentzet differs from that of Athena (diff above)"
fi

# Both simulations add the interactions of the MC15aPlus truth strategy to the truth record (issue
# #21), numbered as the legacy barcode service of the reference numbers them: in each event the
# particles of the simulation from 200001 and its vertices from -200001, one after the other. The
# particles of an interaction that the parent survives take its barcode plus 1000000 and are not
# counted. Which interactions are recorded depends on the random numbers of Geant4, so the two files
# are not compared line by line.
scripts/run.sh build/lorentzet-read-evnt --truth --simulation build/test_evnt_athena.root \
    2>build/test_evnt_athena.simulation.err | grep '^simulation ' >build/test_evnt_athena.simulation
scripts/run_python.sh python scripts/read_hits.py --simulation build/test_evnt.root \
    2>build/test_evnt.simulation.err >build/test_evnt.simulation
# shellcheck disable=SC2016 # an awk program, expanded by awk
numbering='
    $2 == "vertex" { vertices[$3]++; if ($4 != -200000 - vertices[$3]) bad = 1 }
    $2 == "particle" && $4 < 1000000 {
        particles[$3]++
        if ($4 != 200000 + particles[$3]) bad = 1
    }
    END {
        for (event = 0; event < events; event++) {
            if (vertices[event] == 0 || particles[event] == 0) bad = 1
        }
        exit bad
    }'
if awk -v events="${events}" "${numbering}" build/test_evnt_athena.simulation \
    && awk -v events="${events}" "${numbering}" build/test_evnt.simulation; then
    vertices=$(grep -c '^simulation vertex ' build/test_evnt.simulation)
    particles=$(grep -c '^simulation particle ' build/test_evnt.simulation)
    athena_vertices=$(grep -c '^simulation vertex ' build/test_evnt_athena.simulation)
    athena_particles=$(grep -c '^simulation particle ' build/test_evnt_athena.simulation)
    echo "ok: lorentzet adds the simulation to the truth record, numbered as Athena does:"
    echo "    ${vertices} vertices and ${particles} particles" \
        "(Athena ${athena_vertices} and ${athena_particles})"
else
    fail "the simulation part of the truth record is missing or misnumbered" \
        "(build/test_evnt.simulation, build/test_evnt_athena.simulation)"
fi

# The classes of the hits and of the truth record have the version and the checksum that they have
# in the Athena file.
for file in test_evnt_athena test_evnt; do
    scripts/run_python.sh python scripts/read_hits.py --layout "build/${file}.root" \
        2>"build/${file}.layout.err" | grep -A1 '^class ' >"build/${file}.classes"
done
classes=$(grep -c '^class ' build/test_evnt.classes || true)
if [[ ${classes} -eq 7 ]] && diff -u build/test_evnt_athena.classes build/test_evnt.classes; then
    echo "ok: the classes of the hits and of the truth record are those of the Athena file"
else
    fail "the classes of the file differ from those of the Athena file (diff above)"
fi

# scripts/validate.py compares the hits of the two files in distribution (issue #9); on three events
# this checks that it reads both, finds a cell for every Tile hit of lorentzet and writes its
# result, not that the hits agree.
if scripts/run.sh python scripts/validate.py --output build/test_evnt_validation \
    build/test_evnt_athena.root build/test_evnt.root >build/test_evnt.validation 2>&1 \
    && grep -q "^events: reference ${events}, candidate ${events}$" build/test_evnt.validation \
    && grep -q '^Tile hits without a cell.*, candidate 0$' build/test_evnt.validation \
    && grep -q '^  not applied: fewer than 1000 paired events$' build/test_evnt.validation \
    && [[ -s build/test_evnt_validation/calo_hit_analysis.png ]]; then
    echo "ok: scripts/validate.py compares the hits of the two files"
else
    fail "scripts/validate.py failed (build/test_evnt.validation)"
fi

# It refuses to pair two files whose events are not the same.
if ! scripts/run.sh python scripts/validate.py --output build/test_evnt_validation --events 1 \
    build/test_evnt_athena.root build/test_evnt_alone.root >build/test_evnt.pairing 2>&1 \
    && grep -q '^error: event 0 is not the same in the two files' build/test_evnt.pairing; then
    echo "ok: scripts/validate.py stops on files of other events"
else
    fail "scripts/validate.py paired two different events (build/test_evnt.pairing)"
fi

# lorentzet-read-hits reads the file with its truth record.
scripts/run.sh build/lorentzet-read-hits build/test_evnt.root >build/test_evnt.read \
    2>build/test_evnt.read.err || true
truths=$(grep -c '^truth ' build/test_evnt.read || true)
if [[ ${truths} -eq ${events} ]]; then
    echo "ok: lorentzet-read-hits reads the truth record of each event"
else
    fail "lorentzet-read-hits does not read the truth record (build/test_evnt.read)"
fi
exit "${status}"
