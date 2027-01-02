#!/bin/sh
set -eu
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
for test in Tests/*.cpp; do
    "${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror "$test" -o "$tmp/check"
    if [ "$test" = Tests/VillageProps.cpp ]; then
        node Validation/import-props.js Validation/village-props.json --stdout > "$tmp/props"
        "$tmp/check" "$tmp/props"
    else
        "$tmp/check"
    fi
    echo "Passed $test"
done

python3 Narration/test_bridge.py
"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror Examples/FirstJourney.cpp -o "$tmp/journey"
echo '2 5 6 9 Q G R H N X V V V P M A Y E U G 2 G T F G T 3 1 2 3 1 4 2 5 7' | "$tmp/journey" > "$tmp/log"
grep -q 'Seat of' "$tmp/log"
grep -q 'Outpost captured' "$tmp/log"
grep -q 'Treasury 19   Approval 62' "$tmp/log"
python3 Narration/playtest.py "$tmp/journey"

"${CXX:-g++}" -std=c++17 -Wall -Wextra -Werror Server/engine.cpp -o "$tmp/engine"
cp Server/chapter.py Server/engine.py Server/store.py Server/settlements.py Server/regions.py Server/society.py Server/test_store.py "$tmp/"
(cd "$tmp" && unset TEST_DATABASE_URL && python3 -m unittest test_store)
