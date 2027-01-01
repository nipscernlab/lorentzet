#!/usr/bin/env bash
# Produces the inputs of the tests that are missing or not complete in inputs/, from CVMFS and the
# public conditions. CI always starts with none; delete inputs/ to produce them again after a change
# of the scripts called here.
#
# Usage: scripts/produce_inputs.sh
set -euo pipefail

# shellcheck source=scripts/lib/reference.sh
source "${BASH_SOURCE[0]%/*}/lib/reference.sh"
cd "${top}"

# tables SCRIPT NAME...: runs SCRIPT unless every table NAME is complete.
tables() {
    local script=$1 name state
    shift
    for name in "$@"; do
        state=$(
            set -e
            table_state "inputs/${name}.txt"
        )
        if [[ "${state}" != complete ]]; then
            "scripts/${script}.sh"
            return
        fi
    done
}

[[ -s "inputs/geometry-${geometry}-sim.db" ]] || scripts/dump_geometry.sh
[[ -s inputs/G4particle_acceptlist_ExtraParticles.txt ]] || scripts/export_simulation_input.sh
tables export_lar_alignment lar_alignment
tables export_emec_data emec_data
tables export_tile_lookup tile_lookup
tables export_lar_tables lar_cells lar_geometry
tables export_simulation_input extra_particles envelopes
tables export_cell_positions cell_positions
[[ -s inputs/epos900311_3.EVNT.root ]] || scripts/generate_evnt.sh 3 3
