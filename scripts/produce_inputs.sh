#!/usr/bin/env bash
# Produces the inputs of the tests that are missing in inputs/, from CVMFS and the public
# conditions. CI always starts with none; delete inputs/ to produce them again after a change of
# the scripts called here.
#
# Usage: scripts/produce_inputs.sh
set -euo pipefail

top=$(git rev-parse --show-toplevel)
cd "${top}"

[[ -s inputs/geometry-ATLAS-P2-RUN4-05-00-00-sim.db ]] || scripts/dump_geometry.sh
[[ -s inputs/lar_alignment.txt ]] || scripts/export_lar_alignment.sh
[[ -s inputs/emec_data.txt ]] || scripts/export_emec_data.sh
[[ -s inputs/tile_lookup.txt ]] || scripts/export_tile_lookup.sh
[[ -s inputs/lar_cells.txt && -s inputs/lar_geometry.txt ]] || scripts/export_lar_tables.sh
[[ -s inputs/extra_particles.txt && -s inputs/envelopes.txt ]] || scripts/export_simulation_input.sh
[[ -s inputs/epos900311_3.EVNT.root ]] || scripts/generate_evnt.sh 3 3
[[ -s inputs/cell_positions.txt ]] || scripts/export_cell_positions.sh
