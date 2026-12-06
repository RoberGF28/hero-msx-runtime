#!/usr/bin/env bash
# Stop hook: commit any changes in this repository at the end of each Claude turn.
# Local commit only; pushing to GitHub stays a deliberate step.
cd "${CLAUDE_PROJECT_DIR:-$(dirname "$0")/../..}" || exit 0
git rev-parse --is-inside-work-tree >/dev/null 2>&1 || exit 0

git add -A
git diff --cached --quiet && exit 0   # nothing changed

files=$(git diff --cached --name-only | head -8 | tr '\n' ' ')
git commit -q \
    -m "Auto-commit $(date '+%Y-%m-%d %H:%M')" \
    -m "Changed: $files" \
    -m "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>" || exit 0

echo "{\"systemMessage\": \"Auto-committed: $(git log -1 --format=%h)\"}"
