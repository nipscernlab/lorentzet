#!/usr/bin/env bash
# Checks that every input listed in SOURCES.md is reachable with no credentials
# (issue #3). A cvmfs row must exist under a CVMFS mount; a url row must answer
# an anonymous request.
set -euo pipefail

top=$(git rev-parse --show-toplevel)
cd "${top}"

rows=$(grep "^| " SOURCES.md)
failed=0
checked=0
while IFS="|" read -r _ name kind location _; do
    name=${name# }
    name=${name% }
    kind=${kind//[ \`]/}
    location=${location//[ \`]/}
    case "${kind}" in
        cvmfs)
            if [[ -e "${location}" ]]; then
                result=ok
            else
                result=MISSING
            fi
            ;;
        url)
            if curl --silent --fail --location --output /dev/null "${location}"; then
                result=ok
            else
                result=UNREACHABLE
            fi
            ;;
        *)
            continue
            ;;
    esac
    checked=$((checked + 1))
    echo "${result}: ${name} (${location})"
    if [[ "${result}" != ok ]]; then
        failed=$((failed + 1))
    fi
done <<<"${rows}"

echo "${checked} inputs checked, ${failed} not reachable."
if ((checked == 0 || failed > 0)); then
    exit 1
fi
