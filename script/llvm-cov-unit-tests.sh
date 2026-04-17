#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build/coverage}"
PROFILE_DIR="${PROFILE_DIR:-$BUILD_DIR/profiles}"
RAW_PROFILE_PATTERN="${RAW_PROFILE_PATTERN:-$PROFILE_DIR/fdk-aac_unit_tests-%p.profraw}"
PROFDATA_FILE="${PROFDATA_FILE:-$BUILD_DIR/coverage.profdata}"
REPORT_FILE="${REPORT_FILE:-$BUILD_DIR/coverage-report.txt}"
SHOW_FILE="${SHOW_FILE:-$BUILD_DIR/coverage-show.txt}"
TEST_BINARY="$BUILD_DIR/tests/unit_tests/fdk-aac_unit_tests"
RUN_UNIT_TESTS_SCRIPT="$ROOT_DIR/script/run-unit-tests.sh"
IGNORE_REGEX='(3rdparty|tests/unit_tests|/Applications/Xcode|/Library/Developer/CommandLineTools|/usr/include|googletest)'
TMP_PROFDATA_FILE="$(mktemp "${TMPDIR:-/tmp}/fdk-aac-coverage.XXXXXX")"

mkdir -p "$PROFILE_DIR"
trap 'rm -f "$TMP_PROFDATA_FILE"' EXIT

LLVM_COV_BIN="${LLVM_COV_BIN:-$(xcrun --find llvm-cov)}"
LLVM_PROFDATA_BIN="${LLVM_PROFDATA_BIN:-$(xcrun --find llvm-profdata)}"

rm -f "$PROFILE_DIR"/*.profraw "$PROFDATA_FILE" "$REPORT_FILE" "$SHOW_FILE"

BUILD_DIR="$BUILD_DIR" \
  CMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Debug}" \
  BUILD_SHARED_LIBS="${BUILD_SHARED_LIBS:-OFF}" \
  ENABLE_CODE_COVERAGE=ON \
  LLVM_PROFILE_FILE="$RAW_PROFILE_PATTERN" \
  "$RUN_UNIT_TESTS_SCRIPT"

"$LLVM_PROFDATA_BIN" merge -sparse "$PROFILE_DIR"/*.profraw -o "$TMP_PROFDATA_FILE"
mv "$TMP_PROFDATA_FILE" "$PROFDATA_FILE"

"$LLVM_COV_BIN" report "$TEST_BINARY" \
  -instr-profile="$PROFDATA_FILE" \
  -ignore-filename-regex="$IGNORE_REGEX" | tee "$REPORT_FILE"

"$LLVM_COV_BIN" show "$TEST_BINARY" \
  -instr-profile="$PROFDATA_FILE" \
  -ignore-filename-regex="$IGNORE_REGEX" \
  -format=text > "$SHOW_FILE"

printf '\nreport: %s\nshow: %s\nprofdata: %s\n' "$REPORT_FILE" "$SHOW_FILE" "$PROFDATA_FILE"
