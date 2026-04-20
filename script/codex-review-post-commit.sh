#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(git rev-parse --show-toplevel)"
GIT_COMMON_DIR="$(git rev-parse --git-common-dir)"
if [[ "$GIT_COMMON_DIR" != /* ]]; then
  GIT_COMMON_DIR="$ROOT_DIR/$GIT_COMMON_DIR"
fi

CONTROL_FILE="${CODEX_CONTROL_FILE:-$GIT_COMMON_DIR/codex-post-commit.json}"

interval="${CODEX_REVIEW_COMMIT_INTERVAL:-}"
if [[ -z "$interval" ]]; then
  interval="$(git config --get codex.reviewInterval || true)"
fi
interval="${interval:-6}"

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
mkdir -p "$(dirname "$CONTROL_FILE")"

coverage_result=$(
  sqlite3 -header -column build/coverage/coverage.sqlite3 "
    SELECT
      SUM(CASE WHEN status IN ('done', 'skip') THEN 1 ELSE 0 END) AS done_or_skip_files,
      COUNT(*) AS total_files
    FROM file_coverage;"
)

coverage_counts="$(
  sqlite3 -noheader build/coverage/coverage.sqlite3 "
    SELECT
      COALESCE(SUM(CASE WHEN status IN ('done', 'skip') THEN 1 ELSE 0 END), 0) || '|' ||
      COALESCE(COUNT(*), 0)
    FROM file_coverage;"
)"
done_or_skip_files="${coverage_counts%%|*}"
total_files="${coverage_counts##*|}"
commit_hash="$(git rev-parse --short HEAD)"

write_control() {
  local action="$1"
  local must_continue="$2"
  local review_triggered="$3"
  local review_file="$4"
  local message="$5"
  local tmp_control_file

  tmp_control_file="$(mktemp "$GIT_COMMON_DIR/codex-post-commit.XXXXXX")"
  cat > "$tmp_control_file" <<EOF
{
  "version": 1,
  "source": "post-commit",
  "commit": "$commit_hash",
  "must_continue": $must_continue,
  "action": "$action",
  "review_triggered": $review_triggered,
  "review_file": "$review_file",
  "done_or_skip_files": $done_or_skip_files,
  "total_files": $total_files,
  "message": "$message"
}
EOF
  mv "$tmp_control_file" "$CONTROL_FILE"
  printf 'CODEX_CONTROL version=1 action=%s must_continue=%s review_triggered=%s\n' \
    "$action" "$must_continue" "$review_triggered"
}

if ! [[ "$interval" =~ ^[1-9][0-9]*$ ]]; then
  write_control "continue" "true" "false" "" \
    "invalid review interval; continue main loop without review"
  printf 'codex review hook: invalid interval "%s"; expected a positive integer\n' "$interval" >&2
  printf '循环不要停下，直到所有文件都处理了\n'
  printf '%s\n' "$coverage_result"
  exit 0
fi

if (( total_files > 0 && done_or_skip_files == total_files )); then
  write_control "stop" "false" "false" "" \
    "all files are marked done or skip"
  printf 'codex review hook: all files already marked done or skip\n' >&2
  printf '%s\n' "$coverage_result"
  exit 0
fi

if (( count < interval )); then
  write_control "continue" "true" "false" "" \
    "commit completed; continue main loop immediately"
  printf '循环不要停下，直到所有文件都处理了\n'
  printf '%s\n' "$count" > "$STATE_FILE"
  printf 'codex review hook: commit count %s/%s, skipping review\n' "$count" "$interval" >&2
  printf '%s\n' "$coverage_result"
  exit 0
fi

printf '0\n' > "$STATE_FILE"

cd "$ROOT_DIR"

model="${CODEX_REVIEW_MODEL:-gpt-5.4}"
prompt="${CODEX_REVIEW_PROMPT:-按照docs/exec-plans/active/review_promt.md 要求进行 review}"

printf 'codex review hook: triggering review after %s commits\n' "$interval" >&2
codex exec \
    -c model="$model" \
    -c model_reasoning_effort="low" \
    "$prompt" \
    -o review.md \
    2>/dev/null

write_control "review" "true" "true" "review.md" \
  "review generated; process review then continue main loop"
print("review generated; process review then continue main loop\n")
