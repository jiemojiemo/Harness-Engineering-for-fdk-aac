#!/usr/bin/env bash

set -euo pipefail

usage() {
  cat <<'EOF'
Usage: script/run_codex_once_with_prompt.sh [options]

Run one non-interactive Codex turn with a prompt loaded from file.

Options:
  --prompt-file PATH   Prompt text file to send. Required.
  --output-file PATH   Write Codex's last message to this file.
  --json-file PATH     Write full Codex JSONL event stream to this file.
  --model MODEL        Codex model override.
  --profile NAME       Codex profile override.
  --cd PATH            Working directory passed to Codex.
                       Default: repo root.
  --sandbox MODE       Codex sandbox mode.
                       Default: workspace-write
  --full-auto          Pass --full-auto to Codex.
  --bypass             Pass --dangerously-bypass-approvals-and-sandbox.
  --skip-git-check     Pass --skip-git-repo-check.
  --stream             Stream Codex logs live to stderr.
  -h, --help           Show this help.

Environment:
  CODEX_BIN            Codex executable. Default: codex

Examples:
  script/run_codex_once_with_prompt.sh \
    --prompt-file docs/exec-plans/active/add_unit_tests_v2.md \
    --output-file build/codex-last-run.txt

  script/run_codex_once_with_prompt.sh \
    --prompt-file /tmp/loop-prompt.txt \
    --model gpt-5.4 \
    --bypass \
    --stream
EOF
}

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
CODEX_BIN="${CODEX_BIN:-codex}"
PROMPT_FILE=""
OUTPUT_FILE=""
JSON_FILE=""
MODEL=""
PROFILE=""
WORK_DIR="$ROOT_DIR"
SANDBOX_MODE="workspace-write"
FULL_AUTO=0
BYPASS=0
SKIP_GIT_CHECK=0
STREAM_OUTPUT=0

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
    --sandbox)
      SANDBOX_MODE="$2"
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
    --stream)
      STREAM_OUTPUT=1
      shift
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

if [[ -z "$PROMPT_FILE" ]]; then
  printf '%s\n' '--prompt-file is required' >&2
  usage >&2
  exit 2
fi

if [[ "$PROMPT_FILE" != /* ]]; then
  PROMPT_FILE="$ROOT_DIR/$PROMPT_FILE"
fi
if [[ -n "$OUTPUT_FILE" && "$OUTPUT_FILE" != /* ]]; then
  OUTPUT_FILE="$ROOT_DIR/$OUTPUT_FILE"
fi
if [[ -n "$JSON_FILE" && "$JSON_FILE" != /* ]]; then
  JSON_FILE="$ROOT_DIR/$JSON_FILE"
fi
if [[ "$WORK_DIR" != /* ]]; then
  WORK_DIR="$ROOT_DIR/$WORK_DIR"
fi

if [[ ! -f "$PROMPT_FILE" ]]; then
  printf 'prompt file not found: %s\n' "$PROMPT_FILE" >&2
  exit 1
fi

if [[ ! -d "$WORK_DIR" ]]; then
  printf 'work directory not found: %s\n' "$WORK_DIR" >&2
  exit 1
fi

if [[ -n "$OUTPUT_FILE" ]]; then
  mkdir -p "$(dirname "$OUTPUT_FILE")"
fi
if [[ -n "$JSON_FILE" ]]; then
  mkdir -p "$(dirname "$JSON_FILE")"
fi

prompt_text="$(<"$PROMPT_FILE")"

cmd=("$CODEX_BIN" exec --cd "$WORK_DIR" --sandbox "$SANDBOX_MODE" --color never)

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
  cmd+=(--dangerously-bypass-approvals-and-sandbox)
fi
if (( SKIP_GIT_CHECK )); then
  cmd+=(--skip-git-repo-check)
fi
if [[ -n "$OUTPUT_FILE" ]]; then
  cmd+=(--output-last-message "$OUTPUT_FILE")
fi
if [[ -n "$JSON_FILE" ]]; then
  cmd+=(--json)
fi

tmp_stdout="$(mktemp /tmp/codex-run-once.stdout.XXXXXX)"
tmp_stderr="$(mktemp /tmp/codex-run-once.stderr.XXXXXX)"
trap 'rm -f "$tmp_stdout" "$tmp_stderr"' EXIT

is_signal_exit_status() {
  local status="$1"
  [[ "$status" == "130" || "$status" == "143" ]]
}

replay_quiet_failure() {
  local status="$1"

  if is_signal_exit_status "$status"; then
    exit "$status"
  fi

  cat "$tmp_stderr" >&2
  if [[ -s "$tmp_stdout" ]]; then
    cat "$tmp_stdout"
  fi
  exit "$status"
}

if (( STREAM_OUTPUT )); then
  printf '[run_codex_once_with_prompt] cwd=%s\n' "$WORK_DIR" >&2
  printf '[run_codex_once_with_prompt] prompt_file=%s\n' "$PROMPT_FILE" >&2
  if [[ -n "$OUTPUT_FILE" ]]; then
    printf '[run_codex_once_with_prompt] output_file=%s\n' "$OUTPUT_FILE" >&2
  fi
  if [[ -n "$JSON_FILE" ]]; then
    printf '[run_codex_once_with_prompt] json_file=%s\n' "$JSON_FILE" >&2
  fi
  printf '[run_codex_once_with_prompt] starting codex exec\n' >&2
fi

if [[ -n "$JSON_FILE" ]]; then
  if (( STREAM_OUTPUT )); then
    if ! printf '%s' "$prompt_text" | "${cmd[@]}" - > >(tee "$tmp_stdout" | tee "$JSON_FILE") 2> >(tee "$tmp_stderr" >&2); then
      exit 1
    fi
  else
    if printf '%s' "$prompt_text" | "${cmd[@]}" - >"$tmp_stdout" 2>"$tmp_stderr"; then
      :
    else
      replay_quiet_failure "$?"
    fi
    cp "$tmp_stdout" "$JSON_FILE"
  fi
else
  if (( STREAM_OUTPUT )); then
    if ! printf '%s' "$prompt_text" | "${cmd[@]}" - > >(tee "$tmp_stdout") 2> >(tee "$tmp_stderr" >&2); then
      exit 1
    fi
  else
    if printf '%s' "$prompt_text" | "${cmd[@]}" - >"$tmp_stdout" 2>"$tmp_stderr"; then
      :
    else
      replay_quiet_failure "$?"
    fi
  fi
fi

if (( STREAM_OUTPUT )); then
  printf '[run_codex_once_with_prompt] finished codex exec\n' >&2
fi

cat "$tmp_stdout"
