# River district playtest

This change covers the browser renderer, touch and keyboard controls, local presentation and browser regression tests. Native rules and saves keep their current formats.

The server owns party location, legal travel, encounters, costs, actions, HP and turn order. Walking within a location, camera framing and ambient characters are presentation. They spend no watches and reset on reload. Only a successful move response changes the party's location. The guest observes the lead's destination and can use the existing assist action in battle.

Try walking across the square, visiting the chapel, searching for the manifest and returning to the bridge. Compare a peaceful crossing with a challenge. Check the telegraph before moving. Open the road map for long-distance travel. Verify an old expedition and join from a second browser profile.

## Phone controls

Open a road-phase save or start Highvale. Tap the paving or use the arrow keys to walk. Tap Centre to return to the current landmark. The speech bubble opens the resident conversation. Select a named destination to spend a chapter move. Use the highlighted action beside Centre for dialogue, investigation or journal. Roads opens the nine settlements and the cost of each available trip. During a challenge, a gold outline marks a lane you can enter. Read the hit indicators before committing a step. The separate five-by-three encounter uses the native movement keys on the reachable tiles.

[District screenshot](playtest/district.jpg) · [Bridge screenshot](playtest/bridge.jpg)

These are local Chromium captures with a 390 × 810 touch viewport and invented characters. The same hand-painted river district is used across regions. Lighting and weather reflect campaign tone. The map uses a Canvas overlay with sprite miniatures and path waypoints. The resident is an entry point to the active settlement. Ambient walking does not run the population simulation on the phone.

## Regression results

Run node --test at the repository root. In Unreal/Server use python -m unittest against SQLite and a disposable PostgreSQL instance, python load.py with TEST_DATABASE_URL and python phone_check.py with the server on loopback. Compile Benchmarks/Expedition.cpp with C++17 and -O2 and run stage 31. Results are individual development-host samples. The native run excludes drawing and network requests. Client queue time is included in the HTTP p95. No device frame-rate or production capacity conclusion follows from these samples.

| Revision | 50k NPCs × 120 days (s) | 1k accounts p95 (ms) | 100 guest cycles (s) |
| --- | ---: | ---: | ---: |
| Baseline | 6.31 | 6208 | 4.47 |
| District | 4.29 | 6251 | 4.44 |
| Encounters | 3.12 | 5937 | 4.47 |
| Roads | 4.44 | 5943 | 4.71 |
| Final | 2.78 | 6166 | 4.99 |

All five runs returned checksum 61709334. The final guest loop took about 12% longer than baseline. Repeat under isolated load before assigning a cause. Each burst uses 1,000 game accounts, including 100 paired worlds. It does not simulate 1,000 rendered clients.
