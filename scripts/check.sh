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

echo "== Commit messages"
base=$(git merge-base origin/main HEAD)
# commitlint resolves its configuration from the working tree, so it is
# installed there (node_modules is ignored by git), as the organization CI does.
npm install --no-save --no-package-lock --silent \
    @commitlint/cli@19.8.1 @commitlint/config-conventional@19.8.1
npx --no-install commitlint --extends @commitlint/config-conventional \
    --from "${base}" --to HEAD

echo "All checks passed."
