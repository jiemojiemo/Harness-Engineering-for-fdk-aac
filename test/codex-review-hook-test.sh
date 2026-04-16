#!/usr/bin/env bash

set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SCRIPT_PATH="$ROOT_DIR/script/codex-review-post-commit.sh"
TMP_DIR="$(mktemp -d /tmp/fdk-aac-codex-review-hook-test.XXXXXX)"
REPO_DIR="$TMP_DIR/repo"
TOOLS_DIR="$TMP_DIR/tools"
REVIEW_LOG="$TMP_DIR/codex-review.log"

cleanup() {
  rm -rf "$TMP_DIR"
}

trap cleanup EXIT

mkdir -p "$REPO_DIR" "$TOOLS_DIR"

cat > "$TOOLS_DIR/codex" <<'EOF'
#!/usr/bin/env bash
set -euo pipefail
printf '%s\n' "$*" | tr ' ' '|' >> "$CODEX_REVIEW_LOG"
EOF
chmod +x "$TOOLS_DIR/codex"

make_commit() {
  local index="$1"

  printf 'commit %s\n' "$index" > "$REPO_DIR/file.txt"
  git -C "$REPO_DIR" add file.txt
  git -C "$REPO_DIR" commit -m "commit $index" >/dev/null
}

run_hook() {
  PATH="$TOOLS_DIR:$PATH" \
    CODEX_REVIEW_LOG="$REVIEW_LOG" \
    "$SCRIPT_PATH"
}

git -C "$REPO_DIR" init -q
git -C "$REPO_DIR" config user.name "Hook Test"
git -C "$REPO_DIR" config user.email "hook-test@example.com"

for index in 1 2 3 4; do
  make_commit "$index"
  (cd "$REPO_DIR" && CODEX_REVIEW_COMMIT_INTERVAL=5 run_hook)
done

if [[ -e "$REVIEW_LOG" ]]; then
  echo "codex review ran before the fifth commit"
  exit 1
fi

make_commit 5
(cd "$REPO_DIR" && CODEX_REVIEW_COMMIT_INTERVAL=5 run_hook)

expected='exec|-c|model=gpt-5.2|按照docs/exec-plans/active/review_promt.md|要求进行|review'
actual="$(cat "$REVIEW_LOG")"
if [[ "$actual" != "$expected" ]]; then
  printf 'unexpected codex command:\n%s\n' "$actual"
  exit 1
fi

git -C "$REPO_DIR" config codex.reviewInterval 2

make_commit 6
(cd "$REPO_DIR" && run_hook)

line_count="$(wc -l < "$REVIEW_LOG" | tr -d ' ')"
if [[ "$line_count" != "1" ]]; then
  echo "codex review ignored the configured interval"
  exit 1
fi

make_commit 7
(cd "$REPO_DIR" && run_hook)

line_count="$(wc -l < "$REVIEW_LOG" | tr -d ' ')"
if [[ "$line_count" != "2" ]]; then
  echo "codex review did not run after the configured interval"
  exit 1
fi

printf 'ok\n'
