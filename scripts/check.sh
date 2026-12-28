#!/usr/bin/env bash
# Runs locally what CI runs, in the same order (AGENTS.md, "The one command").
# Each tool is pinned to the version CI uses.
set -euo pipefail

top=$(git rev-parse --show-toplevel)
cd "${top}"

require() {
    if ! command -v "${1}" >/dev/null 2>&1; then
        echo "check.sh: ${1} is not installed; see AGENTS.md" >&2
        exit 1
    fi
}

echo "== Markdown"
npx --yes markdownlint-cli2@0.18.1

echo "== Spelling"
npx --yes cspell@9.2.0 lint --no-progress "**/*.md"

echo "== Shell"
require shellcheck
require shfmt
shell_files=$(git ls-files '*.sh')
# shellcheck disable=SC2086 # the list is split on purpose, one file per word
shellcheck ${shell_files}
# shellcheck disable=SC2086
shfmt --diff ${shell_files}

echo "== Public sources"
scripts/check_sources.sh

echo "== Athena code"
# third_party/athena must be exactly what the import script produces from the public Athena
# repository and the patches; this also checks that every file still downloads anonymously.
scripts/import_athena.sh
git diff --exit-code -- third_party/athena

echo "== C++ build"
scripts/build.sh

clang=/cvmfs/sft.cern.ch/lcg/releases/clang/22.1.5-9c029/x86_64-el9/bin
cxx_files=$(git ls-files 'src/*.cxx' 'src/*.h')
cxx_sources=$(git ls-files 'src/*.cxx')
echo "== C++ format"
# shellcheck disable=SC2086 # one file per word
scripts/run.sh "${clang}/clang-format" --dry-run --Werror ${cxx_files}
echo "== C++ lint"
# shellcheck disable=SC2086
scripts/run.sh "${clang}/clang-tidy" -p build --quiet ${cxx_sources}

echo "== Python"
# Ruff of the public LCG view on CVMFS (scripts/run_python.sh), with ruff.toml.
python_files=$(git ls-files '*.py')
# shellcheck disable=SC2086 # one file per word
scripts/run_python.sh ruff format --check ${python_files}
# shellcheck disable=SC2086
scripts/run_python.sh ruff check ${python_files}

echo "== Geometry"
# Inputs that are missing are produced from CVMFS and the public conditions, as in CI, where they
# are always produced; delete inputs/ to produce them again after a change of these scripts.
[[ -s inputs/geometry-ATLAS-P2-RUN4-05-00-00-sim.db ]] || scripts/dump_geometry.sh
[[ -s inputs/lar_alignment.txt ]] || scripts/export_lar_alignment.sh
[[ -s inputs/emec_data.txt ]] || scripts/export_emec_data.sh
[[ -s inputs/tile_lookup.txt ]] || scripts/export_tile_lookup.sh
[[ -s inputs/lar_cells.txt && -s inputs/lar_geometry.txt ]] || scripts/export_lar_tables.sh
[[ -s inputs/extra_particles.txt && -s inputs/envelopes.txt ]] || scripts/export_simulation_input.sh
[[ -s inputs/epos900311_3.EVNT.root ]] || scripts/generate_evnt.sh 3 3
[[ -s inputs/cell_positions.txt ]] || scripts/export_cell_positions.sh
scripts/test_geometry.sh

echo "== LAr hits"
scripts/test_lar.sh

echo "== Tile hits"
scripts/test_tile.sh

echo "== Hits file"
scripts/test_hits_file.sh

echo "== EVNT input"
scripts/test_evnt.sh

echo "== Looper killer"
scripts/test_looper.sh

echo "== Commit messages"
base=$(git merge-base origin/main HEAD)
# commitlint resolves its configuration from the working tree, so it is
# installed there (node_modules is ignored by git), as the organization CI does.
npm install --no-save --no-package-lock --silent \
    @commitlint/cli@19.8.1 @commitlint/config-conventional@19.8.1
npx --no-install commitlint --extends @commitlint/config-conventional \
    --from "${base}" --to HEAD

echo "All checks passed."
