#!/usr/bin/env bash
# Aggregate v1 done-gate check: the v1 manual is present and covers its required topics, and both
# required example applications compile and run in the simulator. Exit non-zero if any check fails.
#
# Usage:
#   scripts/validation/check_release_done_gate.sh [build-dir]   (default: build)
#
# The build directory must already hold a built `ledart` (cmake -S . -B build && cmake --build build).
# Environment variables of scripts/validation/validate_examples_simulator.sh apply to the example run.
#
# Exit status: 0 = done-gate satisfied, 1 = one or more checks failed, 2 = bad usage or no build.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
build_dir="${1:-build}"
manual="${repo_root}/docs/manual/v1-user-manual.md"

# The manual must describe the project purpose, simulator usage, hardware deployment, and the
# release-gate policy (FR-012). Each entry is a section heading the manual must contain.
required_sections=(
    "## Purpose"
    "## Run in the simulator"
    "## Run on hardware"
    "## Release-gate policy"
)

failed=()

echo "==> v1 manual: ${manual#"${repo_root}"/}"
if [[ ! -s "${manual}" ]]; then
    echo "    FAIL manual is missing or empty" >&2
    failed+=("manual-present")
else
    manual_ok=1
    for section in "${required_sections[@]}"; do
        if ! grep -qxF "${section}" "${manual}"; then
            echo "    FAIL manual has no '${section}' section" >&2
            manual_ok=0
        fi
    done
    if [[ ${manual_ok} -eq 1 ]]; then
        echo "    PASS manual present with all required sections"
    else
        failed+=("manual-sections")
    fi
fi

echo "==> required examples: compile and run in simulator"
if "${repo_root}/scripts/validation/validate_examples_simulator.sh" "${build_dir}"; then
    :
else
    status=$?
    if [[ ${status} -eq 2 ]]; then
        echo "error: example validation could not start (see message above)." >&2
        exit 2
    fi
    failed+=("examples-compile-and-run")
fi

if [[ ${#failed[@]} -gt 0 ]]; then
    echo "done-gate FAILED: ${failed[*]}" >&2
    exit 1
fi
echo "done-gate passed: manual present, both examples compile and run in the simulator"
