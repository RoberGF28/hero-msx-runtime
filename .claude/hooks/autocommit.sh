#!/usr/bin/env bash
# Stop hook: at the end of each Claude turn, commit any changes in this
# repository with a Conventional Commits message and push them to GitHub.
#
# Message source, in order:
#   1. .git/CLAUDE_COMMIT_MSG  - written by Claude during the turn
#      (first line "type(scope): summary", optional body). Used once, then removed.
#   2. A message inferred from the changed files.
cd "${CLAUDE_PROJECT_DIR:-$(dirname "$0")/../..}" || exit 0
git rev-parse --is-inside-work-tree >/dev/null 2>&1 || exit 0

TRAILER="Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>"
MSGFILE="$(git rev-parse --git-dir)/CLAUDE_COMMIT_MSG"
CC_RE='^(feat|fix|docs|style|refactor|perf|test|build|ci|chore|revert)(\([a-z0-9._/-]+\))?!?: .+'

# Map a changed path to a commit scope.
scope_of() {
    case "$1" in
        src/z80.*)  echo cpu ;;
        src/vdp.*)  echo vdp ;;
        src/psg.*)  echo audio ;;
        src/msx.*)  echo machine ;;
        src/menu.*) echo menu ;;
        src/main.*) echo frontend ;;
        .claude/*)  echo claude ;;
        build.ps1|CMakeLists.txt) echo build ;;
        release/*)  echo release ;;
        *.md)       echo readme ;;
        *)          echo "" ;;
    esac
}

infer_message() {
    local files added type scope scopes n
    files=$(git diff --cached --name-only)
    added=$(git diff --cached --name-only --diff-filter=A)
    n=$(echo "$files" | wc -l | tr -d ' ')

    if ! echo "$files" | grep -qvE '\.(md|txt)$'; then
        type=docs
    elif ! echo "$files" | grep -qvE '^(\.claude/|\.gitignore$)'; then
        type=chore
    elif ! echo "$files" | grep -qvE '^(build\.ps1|CMakeLists\.txt|\.gitignore)$'; then
        type=build
    elif echo "$added" | grep -q '^src/'; then
        type=feat
    else
        type=chore
    fi

    scopes=$(echo "$files" | while read -r f; do scope_of "$f"; done | sort -u | grep -v '^$')
    if [ "$(echo "$scopes" | grep -c .)" = "1" ] && [ "$scopes" != "$type" ]; then scope="($scopes)"; else scope=""; fi

    if [ "$n" = "1" ]; then
        echo "$type$scope: update $files"
    else
        echo "$type$scope: update $n files"
    fi
}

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

    subject=""; body=""
    if [ -s "$MSGFILE" ]; then
        subject=$(head -n1 "$MSGFILE" | tr -d '\r')
        body=$(tail -n +2 "$MSGFILE" | tr -d '\r' | sed '/./,$!d')
        echo "$subject" | grep -qE "$CC_RE" || { subject=""; body=""; }
    fi
    [ -z "$subject" ] && subject=$(infer_message)
    files=$(git diff --cached --name-only | head -8 | tr '\n' ' ')
    [ -z "$body" ] && body="Changed: $files"

    git commit -q -m "$subject" -m "$body" -m "$TRAILER" || exit 0
    rm -f "$MSGFILE"
    msg="Committed $(git log -1 --format=%h): $subject"
fi

# Push whatever is not on GitHub yet (including commits made earlier).
if git remote get-url origin >/dev/null 2>&1; then
    git fetch -q origin 2>/dev/null
    ahead=$(git rev-list --count '@{u}..HEAD' 2>/dev/null || echo 1)
    if [ "$ahead" != "0" ]; then
        if git push -q origin HEAD 2>/dev/null; then
            msg="${msg:+$msg; }pushed $ahead commit(s)"
        else
            msg="${msg:+$msg; }push FAILED (commits kept locally)"
        fi
    fi
fi

[ -n "$msg" ] && printf '{"systemMessage": "%s"}\n' "$(echo "$msg" | sed 's/"/\\"/g')"
exit 0
