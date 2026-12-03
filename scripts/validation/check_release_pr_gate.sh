#!/usr/bin/env bash
# Merge-gate check for pull requests: every required CI quality gate must be present and passing.
# Implements contracts/release-gate-contract.md; core/src/release_pr_gate_evaluator.cpp holds the
# same rules and the unit tests that pin them.
#
# Usage:
#   scripts/validation/check_release_pr_gate.sh --pr <id> [<gate>=<state> ...]
#
# Gates (a gate that is not given is `missing`):
#   example-validation  formatting-check  static-analysis-check
#   simulator-build-test  controller-board-build-test
# States: missing | failing | passing
#
# Prints the pull request identifier, each gate's state, and the verdict.
# Exit status: 0 = merge-eligible (all gates passing), 1 = merge blocked, 2 = bad usage.
set -euo pipefail

required_gates=(
    example-validation
    formatting-check
    static-analysis-check
    simulator-build-test
    controller-board-build-test
)

usage() {
    echo "Usage: $0 --pr <id> [<gate>=<state> ...]" >&2
    echo "  gates:  ${required_gates[*]}" >&2
    echo "  states: missing | failing | passing" >&2
}

is_required_gate() {
    local candidate="$1" gate
    for gate in "${required_gates[@]}"; do
        [[ "${gate}" == "${candidate}" ]] && return 0
    done
    return 1
}

pr_id=""
declare -A reported=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        --pr)
            if [[ $# -lt 2 || -z "$2" ]]; then
                echo "error: --pr requires a pull request identifier." >&2
                usage
                exit 2
            fi
            pr_id="$2"
            shift 2
            ;;
        -h | --help)
            usage
            exit 0
            ;;
        *=*)
            gate="${1%%=*}"
            state="${1#*=}"
            if ! is_required_gate "${gate}"; then
                echo "error: '${gate}' is not a required gate (expected one of: ${required_gates[*]})." >&2
                exit 2
            fi
            case "${state}" in
                missing | failing | passing) ;;
                *)
                    echo "error: state '${state}' for '${gate}' must be missing, failing, or passing." >&2
                    exit 2
                    ;;
            esac
            if [[ -n "${reported[${gate}]:-}" ]]; then
                echo "error: gate '${gate}' was given more than once." >&2
                exit 2
            fi
            reported["${gate}"]="${state}"
            shift
            ;;
        *)
            echo "error: unexpected argument '$1'." >&2
            usage
            exit 2
            ;;
    esac
done

if [[ -z "${pr_id}" ]]; then
    echo "error: --pr is required." >&2
    usage
    exit 2
fi

any_failing=0
any_missing=0
echo "Pull request ${pr_id}"
for gate in "${required_gates[@]}"; do
    state="${reported[${gate}]:-missing}"
    echo "  ${gate}: ${state}"
    [[ "${state}" == "failing" ]] && any_failing=1
    [[ "${state}" == "missing" ]] && any_missing=1
done

if [[ ${any_failing} -eq 1 ]]; then
    echo "Overall: failing"
elif [[ ${any_missing} -eq 1 ]]; then
    echo "Overall: missing"
else
    echo "Overall: passing"
    echo "Merge: eligible"
    exit 0
fi

echo "Merge: blocked"
exit 1
