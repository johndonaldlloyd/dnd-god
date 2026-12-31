# The court and the chronicle
See [Adventure journal](VOYAGE.md) for the new character, item, exploration, relationship and model-authored scenes.

Open the [frontier](FRONTIER.md), then press G at the border council. The host controls the court. Guests see the same published scenes. SW5 reconstructs new decisions from the border log. Keep a backup before using an older build.

| Key | What happens |
|---|---|
| 1 | Advance one 120-day year. Warfare and census updates continue. Up to 80 skips per campaign. |
| 2 | Fight on the ridge. Move one adjacent tile by number. Q shoots within two tiles. G casts rain, T casts lightning, F braces and restores mana, L withdraws. |
| 3 | Muster against a weak outpost for three supplies outside a truce. A loyal Finch serves as officer. |
| 4 | Govern your capital. G returns from the capital to court, then back to the border. |
| O | Cycle narrator profiles from the regional board. Offline is the default. |

The ridge enemy considers cover, height, distance and health. Rain strengthens the next lightning strike. Shots destroy cover and high ground adds damage. Withdrawal preserves the wounded combatants. Death ends the campaign. The field command screen shows enemy intent. Wall beats charge, flank beats wall, charge beats flank. Each round consumes one ration. Troop losses persist. Winning gives the player an outpost.

At the capital, set tax with 1, build a granary or highway with 2 or 3, grant a charter with 4 and negotiate a trade treaty with house B or C using 5 or 6. Press 7 to advance 30 days. Collection occurs every 30 frontier days after founding. Low approval halves income. Treaties expire at settlement after a ruler dies. Census aging applies to representative households across three houses. The hero and named companions keep their existing campaign ages. Adult children inherit first, then the oldest eligible adult. The chronicle records each succession.

## Play the connected test

Run from Unreal/ with C++17 and Python 3.10 or newer.

```sh
g++ -std=c++17 -Wall -Wextra -Werror Examples/FirstJourney.cpp -o first
echo '2 5 6 9 Q G R H N X V V V P M A Y E U G 2 G T F G T 3 1 2 3 1 4 2 5 7' | ./first
```

Seed 42 should end with Amberfall captured, 296 troops, a granary, a treaty, 19 in the treasury and 62 approval. Run sh test-local.sh for regressions.

## Choose or change a model

1. Copy Narration/models.example.json outside the repository. The names and protocol pairings are placeholders. Replace them with the display labels, full endpoint URLs, exact model IDs and formats available to you. Remove unused entries. Use environment variables for keys. Never put credentials in the JSON.
2. Run `python Narration/bridge.py /path/to/models.json --max-calls 20` from Unreal/. Keep the worker open. Use one worker per save directory. The terminal test and editor use the same Saved/Narration mailbox, so run one game at a time.
3. Launch the editor or run `./first --bridge`. Press O to cycle through the profiles in file order and back to Offline. The selected label is shown on the board. Switch again at any time on the board. To change the list, stop the worker with Ctrl+C and restart with the edited configuration. Cycle to the new selection. The terminal adapter waits up to nine seconds. The Unreal adapter polls asynchronously.
4. At the frontier, the selected provider ranks two or three authored lines. Local rules keep control of combat, death, critical warnings and all simulation results. Switching never changes save bytes. Model presentation is temporary and may differ after replay. The bridge supports chat completions, messages and Ollama-style JSON via chat, messages and ollama respectively. New model IDs work without recompiling if their wire format fits. Some providers require other fields or higher output limits and need a separate adapter.

Only configured endpoints receive the day, tension, truce, territory and vault counters, named companion trust, most recent succession and candidate lines. No full saves, private campaign documents or account keys appear in the prompt. The worker restricts plain HTTP to loopback and disables redirects. It limits calls per process, caches identical requests by alias and context and requests eight output tokens for ranking or 48 for dialogue and quest pitches. The cap counts attempts, not dollars. Switching profiles may bill another call. Invalid choices, stale responses, missing credentials and timeouts leave the local scene in place. A selected label alone does not prove provider availability. The worker logs request failures. Keep the mailbox private on a trusted development machine.

## Measurement and pending validation

[Development samples](Benchmarks/realm-linux.csv) use a 50k background simulation and a parallel census seeded with 50k records. They run for 120 days. Census births and deaths do not reassign the original background scheduler's fixed slots. Stages 22–26 add the census and campaign year, duel, provisioned field battle, capital and narrative selection. The last step validates a local fixture reply. It excludes real inference, disk, rendering, replication and networking. Run sh Benchmarks/expedition.sh for the full sweep.

On Windows verify the editor build, movement and HUD, host and observer behavior, model cycling during a pending request, worker shutdown, disk saves and replay. The tactical and army encounters are board simulations with aggregate formations. They do not spawn hundreds of Unreal actors.
