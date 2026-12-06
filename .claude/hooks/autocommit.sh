#!/usr/bin/env bash
# Stop hook: at the end of each Claude turn, commit any changes in this
# repository and push them to GitHub (origin).
cd "${CLAUDE_PROJECT_DIR:-$(dirname "$0")/../..}" || exit 0
git rev-parse --is-inside-work-tree >/dev/null 2>&1 || exit 0

msg=""
git add -A
if ! git diff --cached --quiet; then
    # Safety net: never let a game ROM or save state into a commit, even if .gitignore changes.
    blocked=$(git diff --cached --name-only | grep -Ei '\.(rom|mx1|mx2|state)$')
    if [ -n "$blocked" ]; then
        git reset -q
        echo "{\"systemMessage\": \"Auto-commit skipped: ROM/state files staged ($blocked)\"}"
        exit 0
    fi
    files=$(git diff --cached --name-only | head -8 | tr '\n' ' ')
    git commit -q \
        -m "Auto-commit $(date '+%Y-%m-%d %H:%M')" \
        -m "Changed: $files" \
        -m "Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>" || exit 0
    msg="Auto-committed $(git log -1 --format=%h)"
fi

# Push whatever is not on GitHub yet (including commits made earlier).
if git remote get-url origin >/dev/null 2>&1; then
    git fetch -q origin 2>/dev/null
    ahead=$(git rev-list --count '@{u}..HEAD' 2>/dev/null || echo 1)
    if [ "$ahead" != "0" ]; then
        if git push -q origin HEAD 2>/dev/null; then
            msg="${msg:+$msg, }pushed $ahead commit(s) to GitHub"
        else
            msg="${msg:+$msg, }push FAILED (commits kept locally)"
        fi
    fi
fi

[ -n "$msg" ] && echo "{\"systemMessage\": \"$msg\"}"
exit 0
