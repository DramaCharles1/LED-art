#!/usr/bin/env bash
# Compile and run both required example applications in the simulator, and validate a freshly
# generated image app the same way (SC-003); exit non-zero on any error. This is the
# `example-validation` gate for the v1 done-gate.
#
# Usage:
#   scripts/validation/validate_examples_simulator.sh [build-dir]   (default: build)
#
# Environment:
#   LEDART_VALIDATION_FRAMES  frames to run per example (default: 30)
#
# Without a display (no DISPLAY or WAYLAND_DISPLAY) SDL is switched to its dummy video driver.
# The generated sample app is written to <build-dir>/generated-app.
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
build_dir="${1:-build}"
frames="${LEDART_VALIDATION_FRAMES:-30}"
examples=(example1 example2)

case "${build_dir}" in
    /*) ;;
    *) build_dir="${repo_root}/${build_dir}" ;;
esac

ledart="${build_dir}/bin/ledart"
if [[ ! -x "${ledart}" ]]; then
    echo "error: ${ledart} not found. Build first: cmake -S . -B build && cmake --build build" >&2
    exit 2
fi

if ! [[ "${frames}" =~ ^[1-9][0-9]*$ ]]; then
    echo "error: LEDART_VALIDATION_FRAMES must be a positive integer (got '${frames}')." >&2
    exit 2
fi

if [[ -z "${DISPLAY:-}" && -z "${WAYLAND_DISPLAY:-}" ]]; then
    export SDL_VIDEODRIVER=dummy
fi

failed=()
for example in "${examples[@]}"; do
    source_dir="${repo_root}/apps/examples/${example}"
    echo "==> ${example}: compile and run in simulator (${frames} frames)"
    if "${ledart}" run --target simulator --source "${source_dir}" --entry main.cpp \
        --profile v1-baseline --frames "${frames}"; then
        echo "    PASS ${example}"
    else
        echo "    FAIL ${example}" >&2
        failed+=("${example}")
    fi
done

# SC-003: every generated application passes the same gate. Generate a sample app from the
# fixture image into a known location and run it unmodified in the simulator.
generated_dir="${build_dir}/generated-app"
echo "==> generated-app: generate from sample.png and run in simulator (${frames} frames)"
if "${ledart}" generate --image "${repo_root}/tests/fixtures/images/sample.png" \
        --out "${generated_dir}" --profile v1-baseline \
    && "${ledart}" run --target simulator --source "${generated_dir}" --entry main.cpp \
        --profile v1-baseline --frames "${frames}"; then
    echo "    PASS generated-app"
else
    echo "    FAIL generated-app" >&2
    failed+=("generated-app")
fi

if [[ ${#failed[@]} -gt 0 ]]; then
    echo "example-validation FAILED: ${failed[*]}" >&2
    exit 1
fi
echo "example-validation passed: ${examples[*]} generated-app"
