#!/usr/bin/env bash

set -euo pipefail

usage() {
  cat <<'EOF'
Usage: script/llvm-cov-file.sh <source-file>

Environment:
  BUILD_DIR        Coverage build directory. Default: <repo>/build/coverage
  LLVM_COV_BIN     llvm-cov executable override.
  PYTHON_BIN       Python executable override. Default: python3

Run script/llvm-cov-unit-tests.sh first if coverage.profdata is missing.
EOF
}

find_llvm_cov() {
  if command -v llvm-cov >/dev/null 2>&1; then
    command -v llvm-cov
    return
  fi

  if command -v xcrun >/dev/null 2>&1; then
    xcrun --find llvm-cov
    return
  fi

  return 1
}

absolute_path() {
  local path="$1"
  local dir
  local base
  dir="$(dirname "$path")"
  base="$(basename "$path")"
  printf '%s/%s\n' "$(cd "$dir" && pwd -P)" "$base"
}

if [[ "${1:-}" == "-h" || "${1:-}" == "--help" ]]; then
  usage
  exit 0
fi

if [[ $# -ne 1 ]]; then
  usage >&2
  exit 2
fi

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build/coverage}"
TEST_BINARY="$BUILD_DIR/tests/unit_tests/fdk-aac_unit_tests"
PROFDATA_FILE="$BUILD_DIR/coverage.profdata"
PYTHON_BIN="${PYTHON_BIN:-python3}"
LLVM_COV_BIN="${LLVM_COV_BIN:-$(find_llvm_cov)}"
SOURCE_FILE="$(absolute_path "$1")"
EXPORT_JSON="$(mktemp "${TMPDIR:-/tmp}/fdk-aac-file-coverage.XXXXXX")"

trap 'rm -f "$EXPORT_JSON"' EXIT

if [[ ! -f "$SOURCE_FILE" ]]; then
  printf 'source file not found: %s\n' "$SOURCE_FILE" >&2
  exit 1
fi

if [[ ! -x "$TEST_BINARY" ]]; then
  printf 'coverage test binary not found: %s\n' "$TEST_BINARY" >&2
  printf 'run script/llvm-cov-unit-tests.sh first.\n' >&2
  exit 1
fi

if [[ ! -f "$PROFDATA_FILE" ]]; then
  printf 'coverage profile not found: %s\n' "$PROFDATA_FILE" >&2
  printf 'run script/llvm-cov-unit-tests.sh first.\n' >&2
  exit 1
fi

printf 'Coverage summary for %s\n\n' "$SOURCE_FILE"

"$LLVM_COV_BIN" report "$TEST_BINARY" \
  -instr-profile="$PROFDATA_FILE" \
  --sources "$SOURCE_FILE" \
  --show-branch-summary

"$LLVM_COV_BIN" export "$TEST_BINARY" \
  -instr-profile="$PROFDATA_FILE" \
  --sources "$SOURCE_FILE" > "$EXPORT_JSON"

"$PYTHON_BIN" - "$EXPORT_JSON" "$SOURCE_FILE" <<'PY'
import json
import sys

json_path = sys.argv[1]
source_file = sys.argv[2]

with open(json_path, "r", encoding="utf-8") as handle:
    payload = json.load(handle)

files = payload.get("data", [{}])[0].get("files", [])
if not files:
    print("\nNo coverage data found for this file.")
    sys.exit(0)

file_data = files[0]

def compact_ranges(values):
    values = sorted(set(values))
    if not values:
        return "none"

    ranges = []
    start = previous = values[0]
    for value in values[1:]:
        if value == previous + 1:
            previous = value
            continue

        ranges.append((start, previous))
        start = previous = value
    ranges.append((start, previous))

    return ", ".join(
        str(start) if start == end else f"{start}-{end}"
        for start, end in ranges
    )

line_counts = {}
for segment in file_data.get("segments", []):
    if len(segment) < 6:
        continue

    line, _column, count, has_count, _is_region_entry, is_gap_region = segment[:6]
    if has_count and not is_gap_region:
        line_counts.setdefault(line, []).append(count)

uncovered_lines = []
partially_covered_lines = []
for line, counts in sorted(line_counts.items()):
    if max(counts) == 0:
        uncovered_lines.append(line)
    elif min(counts) == 0:
        partially_covered_lines.append(line)

uncovered_branches = []
for branch in file_data.get("branches", []):
    if len(branch) < 6:
        continue

    line_start, column_start, line_end, column_end, true_count, false_count = branch[:6]
    missing = []
    if true_count == 0:
        missing.append("true")
    if false_count == 0:
        missing.append("false")

    if missing:
        uncovered_branches.append(
            (
                line_start,
                column_start,
                line_end,
                column_end,
                true_count,
                false_count,
                "/".join(missing),
            )
        )

print("\nUncovered lines:")
print(f"  {compact_ranges(uncovered_lines)}")

print("\nPartially covered lines:")
print(f"  {compact_ranges(partially_covered_lines)}")

print("\nUncovered branches:")
if not uncovered_branches:
    print("  none")
else:
    for item in uncovered_branches:
        line_start, column_start, line_end, column_end, true_count, false_count, missing = item
        print(
            "  "
            f"{line_start}:{column_start}-{line_end}:{column_end} "
            f"missing={missing} true={true_count} false={false_count}"
        )
PY
