#!/usr/bin/env bash
# Checks the acceptance rule of scripts/validate.py on invented hits (tests/README.md): it must pass
# two equal simulations and fail one that loses a sampling, gains one or shifts an energy.
# Needs the build of scripts/build.sh.
#
# Usage: tests/test_validate.sh
set -euo pipefail

# shellcheck source=tests/common.sh
source "${BASH_SOURCE[0]%/*}/common.sh"

if scripts/run.sh python tests/validate_rule.py; then
    echo "ok: the acceptance rule passes equal simulations and fails different ones"
else
    fail "the acceptance rule does not judge as it should (above)"
fi
exit "${status}"
