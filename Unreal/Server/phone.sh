#!/bin/sh
# Run from the repo root in an existing private development workspace.
set -eu
cd "$(dirname "$0")"
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror engine.cpp -o engine
unset TEST_DATABASE_URL DATABASE_URL
python -m unittest
if [ -n "${CODESPACE_NAME:-}" ] && [ -n "${GITHUB_CODESPACES_PORT_FORWARDING_DOMAIN:-}" ]; then
    export STILLWATER_ORIGIN="https://${CODESPACE_NAME}-8787.${GITHUB_CODESPACES_PORT_FORWARDING_DOMAIN}"
    printf 'Keep port 8787 private. Open %s after startup.\n' "$STILLWATER_ORIGIN"
fi
export DATABASE_URL="$PWD/phone.sqlite"
exec python server.py
