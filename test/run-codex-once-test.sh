#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SCRIPT_PATH="$ROOT_DIR/script/run_codex_once_with_prompt.sh"
TMP_DIR="$(mktemp -d /tmp/fdk-aac-run-codex-once-test.XXXXXX)"
TOOLS_DIR="$TMP_DIR/tools"
PROMPT_FILE="$TMP_DIR/prompt.txt"
FAKE_CODEX="$TOOLS_DIR/codex"

cleanup() {
  rm -rf "$TMP_DIR"
}

trap cleanup EXIT

mkdir -p "$TOOLS_DIR"
printf 'prompt\n' > "$PROMPT_FILE"

cat > "$FAKE_CODEX" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
cat >/dev/null
printf 'fake stdout\n'
printf 'fake stderr\n' >&2
exit "${FAKE_CODEX_EXIT:-0}"
EOF
chmod +x "$FAKE_CODEX"

run_and_capture() {
  local exit_code="$1"
  local stdout_file="$2"
  local stderr_file="$3"
  local status

  set +e
  CODEX_BIN="$FAKE_CODEX" \
  FAKE_CODEX_EXIT="$exit_code" \
    "$SCRIPT_PATH" \
      --prompt-file "$PROMPT_FILE" \
      --cd "$ROOT_DIR" \
      >"$stdout_file" \
      2>"$stderr_file"
  status=$?
  set -e

  printf '%s\n' "$status"
}

quiet_interrupt_stdout="$TMP_DIR/quiet-interrupt.stdout"
quiet_interrupt_stderr="$TMP_DIR/quiet-interrupt.stderr"
status="$(run_and_capture 130 "$quiet_interrupt_stdout" "$quiet_interrupt_stderr")"
[[ "$status" == "130" ]]
[[ ! -s "$quiet_interrupt_stdout" ]]
[[ ! -s "$quiet_interrupt_stderr" ]]

quiet_failure_stdout="$TMP_DIR/quiet-failure.stdout"
quiet_failure_stderr="$TMP_DIR/quiet-failure.stderr"
status="$(run_and_capture 7 "$quiet_failure_stdout" "$quiet_failure_stderr")"
[[ "$status" == "7" ]]
grep -Fx 'fake stdout' "$quiet_failure_stdout" >/dev/null
grep -Fx 'fake stderr' "$quiet_failure_stderr" >/dev/null

printf 'ok\n'
