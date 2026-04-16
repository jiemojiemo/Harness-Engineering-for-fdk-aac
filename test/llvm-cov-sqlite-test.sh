#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SCRIPT_PATH="$ROOT_DIR/script/llvm-cov-sqlite.sh"
TMP_DIR="$(mktemp -d /tmp/fdk-aac-llvm-cov-sqlite-test.XXXXXX)"
BUILD_DIR="$TMP_DIR/build"
TOOLS_DIR="$TMP_DIR/tools"
DB_FILE="$TMP_DIR/coverage.sqlite3"
EXPORT_JSON="$TMP_DIR/export.json"
FAKE_LLVM_COV="$TOOLS_DIR/llvm-cov"
TEST_BINARY="$BUILD_DIR/tests/unit_tests/fdk-aac_unit_tests"
PROFDATA_FILE="$BUILD_DIR/coverage.profdata"

cleanup() {
  rm -rf "$TMP_DIR"
}

trap cleanup EXIT

mkdir -p "$(dirname "$TEST_BINARY")" "$TOOLS_DIR"

cat > "$EXPORT_JSON" <<JSON
{
  "data": [
    {
      "files": [
        {
          "filename": "$ROOT_DIR/libAACdec/src/aacdecoder.cpp",
          "summary": {
            "branches": {"count": 20, "covered": 5, "notcovered": 15, "percent": 25.0},
            "functions": {"count": 10, "covered": 3, "percent": 30.0},
            "instantiations": {"count": 11, "covered": 4, "percent": 36.363636},
            "lines": {"count": 100, "covered": 40, "percent": 40.0},
            "mcdc": {"count": 0, "covered": 0, "notcovered": 0, "percent": 0.0},
            "regions": {"count": 80, "covered": 20, "notcovered": 60, "percent": 25.0}
          }
        },
        {
          "filename": "$ROOT_DIR/libAACenc/src/aacenc.cpp",
          "summary": {
            "branches": {"count": 8, "covered": 2, "notcovered": 6, "percent": 25.0},
            "functions": {"count": 4, "covered": 1, "percent": 25.0},
            "instantiations": {"count": 4, "covered": 1, "percent": 25.0},
            "lines": {"count": 50, "covered": 10, "percent": 20.0},
            "mcdc": {"count": 0, "covered": 0, "notcovered": 0, "percent": 0.0},
            "regions": {"count": 40, "covered": 8, "notcovered": 32, "percent": 20.0}
          }
        }
      ],
      "totals": {
        "branches": {"count": 28, "covered": 7, "notcovered": 21, "percent": 25.0},
        "functions": {"count": 14, "covered": 4, "percent": 28.571429},
        "instantiations": {"count": 15, "covered": 5, "percent": 33.333333},
        "lines": {"count": 150, "covered": 50, "percent": 33.333333},
        "mcdc": {"count": 0, "covered": 0, "notcovered": 0, "percent": 0.0},
        "regions": {"count": 120, "covered": 28, "notcovered": 92, "percent": 23.333333}
      }
    }
  ]
}
JSON

cat > "$FAKE_LLVM_COV" <<EOF
#!/usr/bin/env bash
set -euo pipefail
cat "$EXPORT_JSON"
EOF
chmod +x "$FAKE_LLVM_COV"

touch "$PROFDATA_FILE"
cat > "$TEST_BINARY" <<'EOF'
#!/usr/bin/env bash
exit 0
EOF
chmod +x "$TEST_BINARY"

BUILD_DIR="$BUILD_DIR" \
LLVM_COV_BIN="$FAKE_LLVM_COV" \
DB_FILE="$DB_FILE" \
"$SCRIPT_PATH"

sqlite3 "$DB_FILE" \
  "UPDATE file_coverage
   SET status = 'done',
       descroption = 'covered by previous pass'
   WHERE path = 'libAACdec/src/aacdecoder.cpp';"

BUILD_DIR="$BUILD_DIR" \
LLVM_COV_BIN="$FAKE_LLVM_COV" \
DB_FILE="$DB_FILE" \
"$SCRIPT_PATH"

python3 - "$DB_FILE" <<'PY'
import sqlite3
import sys

db_path = sys.argv[1]
conn = sqlite3.connect(db_path)
rows = conn.execute(
    "SELECT path, status, descroption, lines_count, lines_covered, lines_percent "
    "FROM file_coverage ORDER BY path"
).fetchall()
assert rows == [
    (
        "libAACdec/src/aacdecoder.cpp",
        "done",
        "covered by previous pass",
        100,
        40,
        40.0,
    ),
    ("libAACenc/src/aacenc.cpp", "", "", 50, 10, 20.0),
], rows

totals = conn.execute(
    "SELECT lines_count, lines_covered, lines_percent, branches_notcovered "
    "FROM coverage_totals"
).fetchone()
assert totals == (150, 50, 33.333333, 21), totals

metadata = dict(conn.execute("SELECT key, value FROM coverage_metadata"))
assert metadata["db_schema_version"] == "2", metadata
assert metadata["file_count"] == "2", metadata
PY

printf 'ok\n'
