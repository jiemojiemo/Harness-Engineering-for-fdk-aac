#!/usr/bin/env bash

set -euo pipefail

usage() {
  cat <<'EOF'
Usage: script/llvm-cov-sqlite.sh [output-db]

Export per-file LLVM coverage summaries into a SQLite database.

Environment:
  BUILD_DIR        Coverage build directory. Default: <repo>/build/coverage
  DB_FILE          SQLite database path override.
  IGNORE_REGEX     llvm-cov ignore filename regex.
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

if [[ "${1:-}" == "-h" || "${1:-}" == "--help" ]]; then
  usage
  exit 0
fi

if [[ $# -gt 1 ]]; then
  usage >&2
  exit 2
fi

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${BUILD_DIR:-$ROOT_DIR/build/coverage}"
TEST_BINARY="$BUILD_DIR/tests/unit_tests/fdk-aac_unit_tests"
PROFDATA_FILE="$BUILD_DIR/coverage.profdata"
PYTHON_BIN="${PYTHON_BIN:-python3}"
LLVM_COV_BIN="${LLVM_COV_BIN:-$(find_llvm_cov)}"
IGNORE_REGEX="${IGNORE_REGEX:-(3rdparty|tests/unit_tests|/Applications/Xcode|/Library/Developer/CommandLineTools|/usr/include|googletest)}"
DB_FILE="${DB_FILE:-${1:-$BUILD_DIR/coverage.sqlite3}}"
EXPORT_JSON="$(mktemp "${TMPDIR:-/tmp}/fdk-aac-coverage-export.XXXXXX")"

trap 'rm -f "$EXPORT_JSON"' EXIT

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

mkdir -p "$(dirname "$DB_FILE")"

"$LLVM_COV_BIN" export "$TEST_BINARY" \
  -instr-profile="$PROFDATA_FILE" \
  -ignore-filename-regex="$IGNORE_REGEX" > "$EXPORT_JSON"

"$PYTHON_BIN" - "$EXPORT_JSON" "$DB_FILE" "$ROOT_DIR" "$TEST_BINARY" "$PROFDATA_FILE" "$IGNORE_REGEX" <<'PY'
import json
import sqlite3
import sys
from datetime import datetime, timezone
from pathlib import Path


def metric_values(summary, name):
    metric = summary.get(name, {})
    count = int(metric.get("count", 0))
    covered = int(metric.get("covered", 0))
    notcovered = int(metric.get("notcovered", count - covered))
    percent = float(metric.get("percent", 0.0))
    return count, covered, notcovered, percent


def normalize_path(filename, root_dir):
    absolute_path = Path(filename).resolve(strict=False)
    try:
        relative_path = absolute_path.relative_to(root_dir)
        return str(relative_path), str(absolute_path)
    except ValueError:
        return str(absolute_path), str(absolute_path)


def resolve_status(existing_status, branches_percent):
    if branches_percent >= 90.0:
        return "done"
    return existing_status


def load_existing_annotations(conn):
    table_exists = conn.execute(
        """
        SELECT 1
        FROM sqlite_master
        WHERE type = 'table' AND name = 'file_coverage'
        """
    ).fetchone()
    if table_exists is None:
        return {}

    return {
        path: (status, descroption)
        for path, status, descroption in conn.execute(
            "SELECT path, status, descroption FROM file_coverage"
        )
    }


export_json, db_file, root_dir_arg, test_binary, profdata_file, ignore_regex = sys.argv[1:7]
root_dir = Path(root_dir_arg).resolve(strict=False)

with open(export_json, "r", encoding="utf-8") as handle:
    payload = json.load(handle)

data = payload.get("data", [])
if not data:
    raise SystemExit("llvm-cov export did not return any coverage data")

coverage_data = data[0]
files = coverage_data.get("files", [])
totals = coverage_data.get("totals", {})

conn = sqlite3.connect(db_file)
try:
    existing_annotations = load_existing_annotations(conn)

    conn.executescript(
        """
        DROP TABLE IF EXISTS coverage_metadata;
        DROP TABLE IF EXISTS file_coverage;
        DROP TABLE IF EXISTS coverage_totals;

        CREATE TABLE coverage_metadata (
          key TEXT PRIMARY KEY,
          value TEXT NOT NULL
        );

        CREATE TABLE file_coverage (
          path TEXT PRIMARY KEY,
          absolute_path TEXT NOT NULL UNIQUE,
          status TEXT NOT NULL,
          descroption TEXT NOT NULL,
          branches_count INTEGER NOT NULL,
          branches_covered INTEGER NOT NULL,
          branches_notcovered INTEGER NOT NULL,
          branches_percent REAL NOT NULL,
          functions_count INTEGER NOT NULL,
          functions_covered INTEGER NOT NULL,
          functions_notcovered INTEGER NOT NULL,
          functions_percent REAL NOT NULL,
          instantiations_count INTEGER NOT NULL,
          instantiations_covered INTEGER NOT NULL,
          instantiations_notcovered INTEGER NOT NULL,
          instantiations_percent REAL NOT NULL,
          lines_count INTEGER NOT NULL,
          lines_covered INTEGER NOT NULL,
          lines_notcovered INTEGER NOT NULL,
          lines_percent REAL NOT NULL,
          mcdc_count INTEGER NOT NULL,
          mcdc_covered INTEGER NOT NULL,
          mcdc_notcovered INTEGER NOT NULL,
          mcdc_percent REAL NOT NULL,
          regions_count INTEGER NOT NULL,
          regions_covered INTEGER NOT NULL,
          regions_notcovered INTEGER NOT NULL,
          regions_percent REAL NOT NULL
        );

        CREATE TABLE coverage_totals (
          id INTEGER PRIMARY KEY CHECK (id = 1),
          branches_count INTEGER NOT NULL,
          branches_covered INTEGER NOT NULL,
          branches_notcovered INTEGER NOT NULL,
          branches_percent REAL NOT NULL,
          functions_count INTEGER NOT NULL,
          functions_covered INTEGER NOT NULL,
          functions_notcovered INTEGER NOT NULL,
          functions_percent REAL NOT NULL,
          instantiations_count INTEGER NOT NULL,
          instantiations_covered INTEGER NOT NULL,
          instantiations_notcovered INTEGER NOT NULL,
          instantiations_percent REAL NOT NULL,
          lines_count INTEGER NOT NULL,
          lines_covered INTEGER NOT NULL,
          lines_notcovered INTEGER NOT NULL,
          lines_percent REAL NOT NULL,
          mcdc_count INTEGER NOT NULL,
          mcdc_covered INTEGER NOT NULL,
          mcdc_notcovered INTEGER NOT NULL,
          mcdc_percent REAL NOT NULL,
          regions_count INTEGER NOT NULL,
          regions_covered INTEGER NOT NULL,
          regions_notcovered INTEGER NOT NULL,
          regions_percent REAL NOT NULL
        );
        """
    )

    file_rows = []
    for entry in files:
        path, absolute_path = normalize_path(entry.get("filename", ""), root_dir)
        summary = entry.get("summary", {})
        branches = metric_values(summary, "branches")
        if branches[0] == 0:
            continue
        existing_status, descroption = existing_annotations.get(path, ("", ""))
        status = resolve_status(existing_status, branches[3])
        functions = metric_values(summary, "functions")
        instantiations = metric_values(summary, "instantiations")
        lines = metric_values(summary, "lines")
        mcdc = metric_values(summary, "mcdc")
        regions = metric_values(summary, "regions")
        file_rows.append(
            (
                path,
                absolute_path,
                status,
                descroption,
                *branches,
                *functions,
                *instantiations,
                *lines,
                *mcdc,
                *regions,
            )
        )

    conn.executemany(
        """
        INSERT INTO file_coverage (
          path,
          absolute_path,
          status,
          descroption,
          branches_count,
          branches_covered,
          branches_notcovered,
          branches_percent,
          functions_count,
          functions_covered,
          functions_notcovered,
          functions_percent,
          instantiations_count,
          instantiations_covered,
          instantiations_notcovered,
          instantiations_percent,
          lines_count,
          lines_covered,
          lines_notcovered,
          lines_percent,
          mcdc_count,
          mcdc_covered,
          mcdc_notcovered,
          mcdc_percent,
          regions_count,
          regions_covered,
          regions_notcovered,
          regions_percent
        ) VALUES (
          ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?
        )
        """,
        sorted(file_rows, key=lambda row: row[0]),
    )

    totals_row = (
        1,
        *metric_values(totals, "branches"),
        *metric_values(totals, "functions"),
        *metric_values(totals, "instantiations"),
        *metric_values(totals, "lines"),
        *metric_values(totals, "mcdc"),
        *metric_values(totals, "regions"),
    )
    conn.execute(
        """
        INSERT INTO coverage_totals (
          id,
          branches_count,
          branches_covered,
          branches_notcovered,
          branches_percent,
          functions_count,
          functions_covered,
          functions_notcovered,
          functions_percent,
          instantiations_count,
          instantiations_covered,
          instantiations_notcovered,
          instantiations_percent,
          lines_count,
          lines_covered,
          lines_notcovered,
          lines_percent,
          mcdc_count,
          mcdc_covered,
          mcdc_notcovered,
          mcdc_percent,
          regions_count,
          regions_covered,
          regions_notcovered,
          regions_percent
        ) VALUES (
          ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?
        )
        """,
        totals_row,
    )

    metadata_rows = [
        ("db_schema_version", "2"),
        ("generated_at_utc", datetime.now(timezone.utc).isoformat()),
        ("root_dir", str(root_dir)),
        ("test_binary", test_binary),
        ("profdata_file", profdata_file),
        ("ignore_regex", ignore_regex),
        ("file_count", str(len(file_rows))),
    ]
    conn.executemany(
        "INSERT INTO coverage_metadata (key, value) VALUES (?, ?)",
        metadata_rows,
    )
    conn.commit()
finally:
    conn.close()
PY

printf 'wrote coverage for %s files to %s\n' \
  "$("$PYTHON_BIN" - "$DB_FILE" <<'PY'
import sqlite3
import sys

conn = sqlite3.connect(sys.argv[1])
try:
    value = conn.execute("SELECT COUNT(*) FROM file_coverage").fetchone()[0]
finally:
    conn.close()
print(value)
PY
)" \
  "$DB_FILE"
