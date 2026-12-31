#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-g++}" -std=c++17 -O2 -Wall -Wextra -Werror Expedition.cpp -o "$tmp/bench"
echo 'stage,elapsed_s,checksum,world_layer,work,world_cpu_s,world_wall_s,p95_us,p99_us,max_us,foraged,sheltered,meals,jobs,gifts,lessons,trades,raids,opened,closed'
for stage in 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24 25 26 27 28 29 30 31; do "$tmp/bench" "$stage"; done
