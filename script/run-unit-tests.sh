#!/usr/bin/env bash

set -euo pipefail

usage() {
  cat <<'EOF'
Usage: script/run-unit-tests.sh

Configure, build, and run the GoogleTest unit test target.

Environment:
  BUILD_DIR             Build directory. Default: <repo>/build/unit-tests
  CMAKE_BUILD_TYPE      CMake build type. Default: Debug
  BUILD_SHARED_LIBS     Build shared library. Default: ON
  ENABLE_CODE_COVERAGE  Enable LLVM coverage instrumentation. Default: OFF
  ENABLE_ADDRESS_SANITIZER  Enable AddressSanitizer. Default: ON
  BUILD_JOBS            Parallel build jobs. Default: CMake default
EOF
}

if [[ "${1:-}" == "-h" || "${1:-}" == "--help" ]]; then
  usage
  exit 0
fi

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build/unit-tests}"
CMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-Debug}"
BUILD_SHARED_LIBS="${BUILD_SHARED_LIBS:-ON}"
ENABLE_CODE_COVERAGE="${ENABLE_CODE_COVERAGE:-OFF}"
ENABLE_ADDRESS_SANITIZER="${ENABLE_ADDRESS_SANITIZER:-ON}"

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE="$CMAKE_BUILD_TYPE" \
  -DBUILD_SHARED_LIBS="$BUILD_SHARED_LIBS" \
  -DBUILD_UNIT_TESTS=ON \
  -DENABLE_CODE_COVERAGE="$ENABLE_CODE_COVERAGE" \
  -DENABLE_ADDRESS_SANITIZER="$ENABLE_ADDRESS_SANITIZER"

if [[ -n "${BUILD_JOBS:-}" ]]; then
  cmake --build "$BUILD_DIR" -j "$BUILD_JOBS"
else
  cmake --build "$BUILD_DIR" -j
fi

ctest --test-dir "$BUILD_DIR" --output-on-failure
