#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(git rev-parse --show-toplevel)"
GIT_COMMON_DIR="$(git rev-parse --git-common-dir)"
if [[ "$GIT_COMMON_DIR" != /* ]]; then
  GIT_COMMON_DIR="$ROOT_DIR/$GIT_COMMON_DIR"
fi

interval="${CODEX_REVIEW_COMMIT_INTERVAL:-}"
if [[ -z "$interval" ]]; then
  interval="$(git config --get codex.reviewInterval || true)"
fi
interval="${interval:-6}"

if ! [[ "$interval" =~ ^[1-9][0-9]*$ ]]; then
  printf 'codex review hook: invalid interval "%s"; expected a positive integer\n' "$interval" >&2
  exit 0
fi

STATE_FILE="${CODEX_REVIEW_STATE_FILE:-$GIT_COMMON_DIR/codex-review-post-commit-count}"
count=0
if [[ -r "$STATE_FILE" ]]; then
  read -r count < "$STATE_FILE" || count=0
fi
if ! [[ "$count" =~ ^[0-9]+$ ]]; then
  count=0
fi

count=$((count + 1))
mkdir -p "$(dirname "$STATE_FILE")"

coverage_result=$(
  sqlite3 -header -column build/coverage/coverage.sqlite3 "
    SELECT
      SUM(CASE WHEN status IN ('done', 'skip') THEN 1 ELSE 0 END) AS done_or_skip_files,
      COUNT(*) AS total_files
    FROM file_coverage;"
)

if (( count < interval )); then
  printf '%s\n' "$count" > "$STATE_FILE"
  printf 'codex review hook: commit count %s/%s, skipping review\n' "$count" "$interval" >&2
  printf '%s\n' "$coverage_result"
  printf '继续！继续！直到所有文件都处理了！不要停\n'
  exit 0
fi

printf '0\n' > "$STATE_FILE"

cd "$ROOT_DIR"

model="${CODEX_REVIEW_MODEL:-gpt-5.2}"
prompt="${CODEX_REVIEW_PROMPT:-按照docs/exec-plans/active/review_promt.md 要求进行 review}"

printf 'codex review hook: triggering review after %s commits\n' "$interval" >&2
codex exec \
    -c model="$model" \
    -c model_reasoning_effort="low" \
    "$prompt" \
    -o review.md \
    2>/dev/null

printf '%s\n' "$coverage_result"
printf '继续！继续！直到所有文件都处理了！不要停\n'

