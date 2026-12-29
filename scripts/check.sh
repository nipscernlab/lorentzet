#!/usr/bin/env bash
# Runs locally what CI runs, in the same order (AGENTS.md, "The one command").
# The formatters and linters are those of the code style workflow of the organisation
# (nipscernlab/.github, code-style.yml), in the versions it pins; a tool on the path in another
# version stops the check.
set -euo pipefail

top=$(git rev-parse --show-toplevel)
cd "${top}"

require() {
    if ! command -v "${1}" >/dev/null 2>&1; then
        echo "check.sh: ${1} is not installed; see AGENTS.md" >&2
        exit 1
    fi
}

# pinned TOOL VERSION: TOOL is on the path and reports VERSION.
pinned() {
    require "${1}"
    local reported
    reported=$("${1}" --version 2>&1) || true
    if [[ "${reported}" != *"${2}"* ]]; then
        echo "check.sh: ${1} ${2} is needed, the one on the path is not; see AGENTS.md" >&2
        exit 1
    fi
}

echo "== Markdown"
npx --yes markdownlint-cli2@0.24.2

echo "== JSON"
json_files=$(git ls-files '*.json' '*.jsonc')
# shellcheck disable=SC2086 # the list is split on purpose, one file per word
npx --yes prettier@3.10.3 --check ${json_files}

echo "== Spelling"
npx --yes cspell@9.2.0 lint --no-progress "**/*.md"

echo "== Shell"
pinned shellcheck 0.12.0
pinned shfmt 3.15.0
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

echo "== C++ format"
# clang-format skips what .clang-format-ignore lists, the Athena code.
pinned clang-format 23.1.8
cxx_files=$(git ls-files '*.cxx' '*.h' '*.cc' '*.hh' '*.icc')
# shellcheck disable=SC2086 # one file per word
clang-format --dry-run --Werror ${cxx_files}

# clang-tidy needs the build, so it is not in the workflow of the organisation; it is the one of
# the LCG releases on CVMFS, run in the container of the build.
clang=/cvmfs/sft.cern.ch/lcg/releases/clang/22.1.5-9c029/x86_64-el9/bin
cxx_sources=$(git ls-files 'src/*.cxx')
echo "== C++ lint"
# shellcheck disable=SC2086
scripts/run.sh "${clang}/clang-tidy" -p build --quiet ${cxx_sources}

echo "== Python"
pinned ruff 0.17.7
ruff format --check
ruff check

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
# Dependabot writes the body of its commits itself, with the links of the release notes on one
# line each, so its commits are held to every rule but the length of the body lines. The
# guidelines of the organisation do not yet say how to treat them (nipscernlab/.github issue
# #36).
commits=$(git rev-list --reverse "${base}..HEAD")
for commit in ${commits}; do
    author=$(git log -1 --format=%an "${commit}")
    rules=.commitlintrc.json
    if [[ "${author}" == "dependabot[bot]" ]]; then
        rules=.commitlintrc.dependabot.json
    fi
    git log -1 --format=%B "${commit}" | npx --no-install commitlint --config "${rules}"
done

echo "All checks passed."
