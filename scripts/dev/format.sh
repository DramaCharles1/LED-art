#!/usr/bin/env bash
# Format (or check formatting of) all C++ sources with clang-format.
#
# Usage:
#   scripts/dev/format.sh           Rewrite files in place.
#   scripts/dev/format.sh --check   Exit non-zero if any file needs formatting (CI gate).
#
# Set CLANG_FORMAT to use a specific binary (default: clang-format).
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${repo_root}"

mode="fix"
case "${1:-}" in
    "") ;;
    --check) mode="check" ;;
    *)
        echo "Usage: $0 [--check]" >&2
        exit 2
        ;;
esac

clang_format="${CLANG_FORMAT:-clang-format}"
if ! command -v "${clang_format}" >/dev/null 2>&1; then
    echo "error: '${clang_format}' not found. Install clang-format or set CLANG_FORMAT." >&2
    exit 127
fi

mapfile -d '' files < <(
    find apps core platform src tests -type f \
        \( -name '*.cpp' -o -name '*.cc' -o -name '*.hpp' -o -name '*.h' \) \
        -print0 | sort -z
)

if [[ ${#files[@]} -eq 0 ]]; then
    echo "No C++ sources found; nothing to format."
    exit 0
fi

if [[ "${mode}" == "check" ]]; then
    "${clang_format}" --dry-run --Werror "${files[@]}"
    echo "Formatting check passed (${#files[@]} files)."
else
    "${clang_format}" -i "${files[@]}"
    echo "Formatted ${#files[@]} files."
fi
