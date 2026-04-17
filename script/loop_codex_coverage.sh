#!/usr/bin/env bash

set -euo pipefail

usage() {
  cat <<'EOF'
Usage: script/loop_codex_coverage.sh [options]

Run the coverage-improvement loop by repeatedly invoking `codex exec` until all
files in build/coverage/coverage.sqlite3 are marked done or skip.

Options:
  --prompt-file PATH   Prompt text file to send on each turn.
                       Default: docs/exec-plans/active/add_unit_tests_v2.md
  --output-file PATH   Write Codex's last message from each turn to this file.
                       Default: build/codex-last-run.txt
  --json-file PATH     Write the latest Codex JSONL event stream to this file.
                       Default: build/codex-last-run.jsonl
  --model MODEL        Codex model override.
  --profile NAME       Codex profile override.
  --cd PATH            Working directory passed to Codex.
                       Default: repo root.
  --db-file PATH       Coverage sqlite database path.
                       Default: build/coverage/coverage.sqlite3
  --sandbox MODE       Codex sandbox mode. Default: workspace-write
  --sleep SECONDS      Delay between Codex turns. Default: 1
  --full-auto          Pass --full-auto to Codex.
  --bypass             Pass --dangerously-bypass-approvals-and-sandbox.
  --skip-git-check     Pass --skip-git-repo-check.
  --quiet-codex        Do not stream Codex stdout/stderr live.
  --max-iterations N   Stop after N loop iterations.
  -h, --help           Show this help.

Environment:
  CODEX_BIN            Codex executable. Default: codex

Examples:
  bash script/loop_codex_coverage.sh --bypass

  bash script/loop_codex_coverage.sh \
    --model gpt-5.4 \
    --max-iterations 20 \
    --bypass
EOF
}

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RUN_ONCE_SCRIPT="$ROOT_DIR/script/run_codex_once_with_prompt.sh"
PROMPT_FILE="$ROOT_DIR/docs/exec-plans/active/add_unit_tests_v2.md"
OUTPUT_FILE="$ROOT_DIR/build/codex-last-run.txt"
JSON_FILE="$ROOT_DIR/build/codex-last-run.jsonl"
WORK_DIR="$ROOT_DIR"
DB_FILE="$ROOT_DIR/build/coverage/coverage.sqlite3"
MODEL=""
PROFILE=""
SANDBOX_MODE="workspace-write"
SLEEP_SECONDS=1
FULL_AUTO=0
BYPASS=0
SKIP_GIT_CHECK=0
QUIET_CODEX=0
MAX_ITERATIONS=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --prompt-file)
      PROMPT_FILE="$2"
      shift 2
      ;;
    --output-file)
      OUTPUT_FILE="$2"
      shift 2
      ;;
    --json-file)
      JSON_FILE="$2"
      shift 2
      ;;
    --model)
      MODEL="$2"
      shift 2
      ;;
    --profile)
      PROFILE="$2"
      shift 2
      ;;
    --cd)
      WORK_DIR="$2"
      shift 2
      ;;
    --db-file)
      DB_FILE="$2"
      shift 2
      ;;
    --sandbox)
      SANDBOX_MODE="$2"
      shift 2
      ;;
    --sleep)
      SLEEP_SECONDS="$2"
      shift 2
      ;;
    --full-auto)
      FULL_AUTO=1
      shift
      ;;
    --bypass)
      BYPASS=1
      shift
      ;;
    --skip-git-check)
      SKIP_GIT_CHECK=1
      shift
      ;;
    --quiet-codex)
      QUIET_CODEX=1
      shift
      ;;
    --max-iterations)
      MAX_ITERATIONS="$2"
      shift 2
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      printf 'unknown argument: %s\n' "$1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

if [[ "$PROMPT_FILE" != /* ]]; then
  PROMPT_FILE="$ROOT_DIR/$PROMPT_FILE"
fi
if [[ "$OUTPUT_FILE" != /* ]]; then
  OUTPUT_FILE="$ROOT_DIR/$OUTPUT_FILE"
fi
if [[ "$JSON_FILE" != /* ]]; then
  JSON_FILE="$ROOT_DIR/$JSON_FILE"
fi
if [[ "$WORK_DIR" != /* ]]; then
  WORK_DIR="$ROOT_DIR/$WORK_DIR"
fi
if [[ "$DB_FILE" != /* ]]; then
  DB_FILE="$ROOT_DIR/$DB_FILE"
fi

if [[ ! -x "$RUN_ONCE_SCRIPT" ]]; then
  printf 'runner script not executable or missing: %s\n' "$RUN_ONCE_SCRIPT" >&2
  exit 1
fi
if [[ ! -f "$PROMPT_FILE" ]]; then
  printf 'prompt file not found: %s\n' "$PROMPT_FILE" >&2
  exit 1
fi
if [[ ! -f "$DB_FILE" ]]; then
  printf 'coverage database not found: %s\n' "$DB_FILE" >&2
  printf 'run `bash script/llvm-cov-unit-tests.sh` and `bash script/llvm-cov-sqlite.sh` first.\n' >&2
  exit 1
fi
if ! [[ "$SLEEP_SECONDS" =~ ^[0-9]+([.][0-9]+)?$ ]]; then
  printf 'invalid --sleep value: %s\n' "$SLEEP_SECONDS" >&2
  exit 2
fi
if ! [[ "$MAX_ITERATIONS" =~ ^[0-9]+$ ]]; then
  printf 'invalid --max-iterations value: %s\n' "$MAX_ITERATIONS" >&2
  exit 2
fi

iteration=0

while true; do
  iteration=$((iteration + 1))
  printf '[loop_codex_coverage] iteration=%d started_at=%s\n' "$iteration" "$(date '+%Y-%m-%d %H:%M:%S')"
  printf '[loop_codex_coverage] prompt=%s\n' "$PROMPT_FILE"
  printf '[loop_codex_coverage] output=%s\n' "$OUTPUT_FILE"
  printf '[loop_codex_coverage] json=%s\n' "$JSON_FILE"
  if [[ -n "$MODEL" ]]; then
    printf '[loop_codex_coverage] model=%s\n' "$MODEL"
  fi
  if [[ -n "$PROFILE" ]]; then
    printf '[loop_codex_coverage] profile=%s\n' "$PROFILE"
  fi
  printf '[loop_codex_coverage] sandbox=%s\n' "$SANDBOX_MODE"

  cmd=(bash "$RUN_ONCE_SCRIPT"
    --prompt-file "$PROMPT_FILE"
    --output-file "$OUTPUT_FILE"
    --json-file "$JSON_FILE"
    --cd "$WORK_DIR"
    --sandbox "$SANDBOX_MODE")

  if [[ -n "$MODEL" ]]; then
    cmd+=(--model "$MODEL")
  fi
  if [[ -n "$PROFILE" ]]; then
    cmd+=(--profile "$PROFILE")
  fi
  if (( FULL_AUTO )); then
    cmd+=(--full-auto)
  fi
  if (( BYPASS )); then
    cmd+=(--bypass)
  fi
  if (( SKIP_GIT_CHECK )); then
    cmd+=(--skip-git-check)
  fi
  if (( ! QUIET_CODEX )); then
    cmd+=(--stream)
  fi

  printf '[loop_codex_coverage] invoking codex runner\n'
  "${cmd[@]}"
  printf '[loop_codex_coverage] codex runner finished at=%s\n' "$(date '+%Y-%m-%d %H:%M:%S')"

  status="$(sqlite3 "$DB_FILE" "SELECT CASE WHEN COALESCE(SUM(CASE WHEN status IN ('done','skip') THEN 1 ELSE 0 END), 0)=COUNT(*) THEN 'done' ELSE 'continue' END FROM file_coverage;")"
  counts="$(sqlite3 "$DB_FILE" "SELECT COALESCE(SUM(CASE WHEN status IN ('done','skip') THEN 1 ELSE 0 END), 0) || '/' || COUNT(*) FROM file_coverage;")"
  printf '[loop_codex_coverage] progress=%s status=%s\n' "$counts" "$status"

  if [[ "$status" == "done" ]]; then
    break
  fi

  if (( MAX_ITERATIONS > 0 && iteration >= MAX_ITERATIONS )); then
    printf '[loop_codex_coverage] reached max iterations=%d\n' "$MAX_ITERATIONS" >&2
    exit 3
  fi

  printf '[loop_codex_coverage] sleeping=%s seconds\n' "$SLEEP_SECONDS"
  sleep "$SLEEP_SECONDS"
done
