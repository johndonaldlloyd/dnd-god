# Beyond the Grain Road
Continue with [the chronicle, court and model selector](REALM.md).

Finish or decline the [camp contract](CAMP.md). Finish recruitment before pressing U to leave. The council and vault use the same keyboard commands on the Unreal board and in the portable build.

## Play the connected route

From Unreal/ run

```sh
g++ -std=c++17 -Wall -Wextra -Werror Examples/FirstJourney.cpp -o first
echo '2 5 6 9 Q G R H N X V V V P M A Y E U 4 5 3 1 6 2 G 3 G 6 G 9 G 7 8' | ./first
```

The example uses seed 42 and simulated guest help. It settles the grain claim, recruits both siblings, hears their ambitions and secures a truce. The party spends supplies to pass the keeper. Expect one vault cleared, renown 1, blade 1, mail 1, two ore and eight gold. Other seeds have different exits and encounters.

## Council

Each day three factions draw supplies from their holdings. Initiative rotates. Each banner can assault one adjacent outpost, prioritizing valuable sites with neighboring allies and few guards. A captured site changes hands with three guards. The three capitals are permanent. The map displays banner and guard count.

| Key | Order |
|---|---|
| 1 | Wait a day |
| 2 | Fortify your weakest eligible outpost and advance a day |
| 3 | Buy a three-day truce including this day |
| 4 or 5 | Hear Miri or Finch once if recruited. Time stands still |
| 6 | Start a new vault with fresh health and equipped gear |
| 7 or 8 | Forge blade or mail. Each tier costs two ore and one gold plus the current tier, up to tier three |
| 9 or Q | Sell or buy one ore at the displayed price |

Miri wants two peaceful nights. Finch wants two fortifications. Their bond can improve through cooperation and suffer during territorial upheaval. A loyal confidant reduces the price of the corresponding order. Losing favor can remove that benefit. The merchant has finite stock and cash. Keeper victories build renown and reduce purchase prices after three wins.

## Vault

Follow the lines between rooms with 1 through 9. Q takes the displayed d20 risk. G pays for safe passage. T retreats with salvaged materials. A miss costs the shown HP and another attempt is possible if alive. Zero HP permanently ends this expedition campaign. Successful danger resolution earns salvage once per room, including negotiated or stealthy bypasses. Springs heal once. Reaching and clearing room 9 wins. Movement, attempts and retreats advance the war. The board represents rooms and encounters, with no 3D dungeon map yet.

## Direction and persistence

The offline director scores authored beats after an accepted action. It uses known facts, scene history, companion disclosures and tension. Death, an imminent lethal roll, victory and private conversations constrain narration before scoring. The simulation owns rolls, prices and outcomes. The director can rank permitted cues locally without a network connection. There is no external language model or free-text parsing.

SW5 records up to 2,048 border orders after the original encounter and camp logs. Replay reconstructs territory, trust, equipment, dungeon generation and the director. Entering the council upgrades a slot. Back up first. SW1 through SW4 load without forced conversion. Guests observe the council. Only the host can commit orders.

## Verification

Run sh test-local.sh and sh Benchmarks/expedition.sh. The [development samples](Benchmarks/frontier-linux.csv) cover 50,000 residents and 100 districts over 120 days with one separate active campaign per benchmark day. Stages 17 to 21 add twelve war days, companion dialogue, vault exploration, merchant trading and directed replay. Each build includes its integrated code in earlier stages, so these are workloads, not isolated feature costs. Timings exclude Unreal, networking and disk.

In Unreal, check board text at 720p and 1080p, linked-room highlighting, guest rejection, save and resume during danger, and terminal death. Compare the keeper outcome, gear and day with the portable run using the same seed. Editor and packaged builds are still pending.
