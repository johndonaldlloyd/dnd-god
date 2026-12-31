#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for test in Tests/*.cpp; do
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror "$test" -o "$tmp/check"
    "$tmp/check"
    echo "Passed $test"
done
