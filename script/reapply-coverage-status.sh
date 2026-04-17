#!/usr/bin/env bash

set -euo pipefail

db_path="${1:-build/coverage/coverage.sqlite3}"
tsv_path="${2:-results.tsv}"

if [[ ! -f "${db_path}" ]]; then
  echo "missing sqlite db: ${db_path}" >&2
  exit 1
fi

if [[ ! -f "${tsv_path}" ]]; then
  echo "missing status log: ${tsv_path}" >&2
  exit 1
fi

tmp_sql="$(mktemp)"
trap 'rm -f "${tmp_sql}"' EXIT

awk -F '\t' '
  NR == 1 { next }
  {
    path = $2
    status = $3
    description = $6

    gsub(/\047/, "\047\047", path)
    gsub(/\047/, "\047\047", status)
    gsub(/\047/, "\047\047", description)

    updates[path] = sprintf("UPDATE file_coverage SET status = '\''%s'\'', descroption = '\''%s'\'' WHERE path = '\''%s'\'';", status, description, path)
  }
  END {
    for (path in updates) {
      print updates[path]
    }
  }
' "${tsv_path}" > "${tmp_sql}"

rtk sqlite3 "${db_path}" < "${tmp_sql}"
