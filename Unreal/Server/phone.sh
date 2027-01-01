#!/bin/sh
# Fail closed on a stale, diverged or modified checkout. Never discard local edits.
set -eu
umask 077
cd "$(dirname "$0")"
if [ "${STILLWATER_LOCAL:-0}" != 1 ]; then
    [ "$(git branch --show-current)" = main ] || { echo 'Phone testing needs a checkout on main.' >&2; exit 1; }
    [ -z "$(git status --porcelain --untracked-files=no -- ..)" ] ||
        { echo 'Save local Unreal changes before updating.' >&2; exit 1; }
    git fetch origin main
    target=$(git rev-parse FETCH_HEAD)
    git merge --ff-only "$target"
    [ "$(git rev-parse HEAD)" = "$target" ] ||
        { echo 'Local main contains unpublished commits.' >&2; exit 1; }
    export STILLWATER_REVISION="$target"
    # Restart after fast-forward so changes to this launcher take effect too.
    if [ "${STILLWATER_LAUNCHED:-}" != "$target" ]; then
        export STILLWATER_LAUNCHED="$target"
        exec sh ./phone.sh
    fi
else
    export STILLWATER_REVISION=local
fi
export PYTHONDONTWRITEBYTECODE=1
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
python runtime3d.py || echo "3D runtime unavailable. Continuing in 2D."
tmp=$(mktemp -d ./.worker.XXXXXX)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror engine.cpp -o "$tmp/engine"
mv "$tmp/engine" engine
rmdir "$tmp"
unset TEST_DATABASE_URL DATABASE_URL
python -m unittest
python ../Narration/test_bridge.py
if [ -n "${CODESPACE_NAME:-}" ] && [ -n "${GITHUB_CODESPACES_PORT_FORWARDING_DOMAIN:-}" ]; then
    export STILLWATER_ORIGIN="https://${CODESPACE_NAME}-8787.${GITHUB_CODESPACES_PORT_FORWARDING_DOMAIN}"
    printf 'Keep port 8787 private. Open %s after startup.\n' "$STILLWATER_ORIGIN"
fi
export STILLWATER_CHATGPT="${STILLWATER_CHATGPT:-0}"
export DATABASE_URL="$PWD/phone.sqlite"
printf 'Phone build %s\n' "$STILLWATER_REVISION"
exec python server.py
