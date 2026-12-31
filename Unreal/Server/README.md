# Stillwater campaign service

Play in two browser profiles on one machine. The server runs the same C++17 Draft, Run, Host and RoadView as the native campaign. No editor, hosted database, model key or cloud account is needed. This local turn-based development client does not stream Unreal.

## Start on Linux or WSL

From Unreal/Server with Python 3.12 and g++ installed

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
g++ -std=c++17 -O2 -Wall -Wextra -Werror engine.cpp -o engine
python -m unittest
python server.py
```

Open http://127.0.0.1:8787 and create an account. Save the private key in a password manager. It is the only way to sign back in. Pick Highvale, keep Sable, set forth and press 2 or tap a highlighted location. Numbered choices can change meaning in dialogue. Use the journal and the action row. In combat, use the displayed keys.

Under Party & checkpoints create an invitation. In another browser profile create a separate account and enter the invitation. It works once. The guest controls the ally in battle and can contribute Y on an accepted commission. Closing the tab preserves the seat. Leave or dismiss explicitly to return control to the simulation. The owner can restore an earlier turn as a new solo turn, clearing invitations and the guest. This preserves prior events. A checkpoint restored solo drops pending guest aid and may resolve unattended AI turns.

## Storage and protocol

SQLite WAL uses worlds.sqlite by default. Set DATABASE_URL to a dedicated PostgreSQL database URI before startup for per-world row locks and up to 12 pooled connections. The service creates its tables on startup. Use a separate, disposable TEST_DATABASE_URL for tests and load.py. They insert real rows. Never commit the database, credentials, model configuration or private saves.

POST JSON to /api with X-Stillwater set to 1. A random 24-hour HttpOnly session identifies the account. The server derives roles. A move takes id, version, nonce (32 lowercase hex characters) and action. Retry an uncertain move with the same payload. A 409 means reload and reconsider. A read with an unchanged version returns null. An authenticated WebSocket signals new versions. The browser refreshes on reconnect, tab resume and a one-minute safety interval. Each accepted transition appends a checksummed, schema-tagged native replay and advances the version in one transaction. Restore refuses damaged data. Keep the previous worker alongside backups when upgrading. Existing native saves and game rules are unchanged. There is no client save upload.

This is loopback-only development software. Before exposing it, add TLS termination, trusted host validation, secure cookie enforcement, account recovery, invite expiration, rate limits, migrations, tested backups and resource limits. Up to six persistent workers accept framed commands and replay each checkpoint independently. State growth, history retention, traffic and slow sessions need profiling. No UE rendering, replication or live narrator connection is claimed here.

## Reproduce checks

```sh
python -m unittest
python ../Narration/test_bridge.py
python load.py
g++ -std=c++17 -O2 -Wall -Wextra -Werror stress.cpp -o /tmp/stillwater-stress
/tmp/stillwater-stress
g++ -std=c++17 -O2 ../Benchmarks/Expedition.cpp -o /tmp/stillwater-bench
/tmp/stillwater-bench 31
```

The network test creates 1,000 sessions with a 128-connection client cap and 12 server work slots. The first 200 accounts occupy 100 worlds, the rest query the lobby. The separate write test verifies one observed move per pair, with 100 subscribed WebSockets. Burst latency includes queuing. Native stress times exclude seeding and HTTP. The ten-year census and one round of 100 battles with 10,000 troops per side are separate aggregate checks. The stage-31 campaign benchmark is the unchanged 50,000-resident control. The narrator test exercises local fixtures only.

## Initial development measurements

On a shared Linux workspace, all five stage-31 checks processed 6,012,000 updates with checksum 61709334. Elapsed seconds in implementation order were 4.08 (worker), 3.08 (storage), 3.05 (network), 2.86 (browser), and 6.74 (stress). This control does not exercise HTTP or PostgreSQL. The 120-day background sweep, timed separately from setup, recorded 4.34, 7.92, 53.12 and 146.12 seconds at 50k, 100k, 250k and 500k residents. Other tasks overlapped the larger runs, so repeat in isolation before assigning causes to the slowdown.

The pooled PostgreSQL run took 0.17, 1.25 and 8.83 seconds for 10, 100 and 1,000 account bursts. The last p95 was 8.24 seconds including client queuing. The 100 paired read/move/read cycles finished in 3.39 seconds. These figures measure one local run with shared CPU. They do not establish a supported concurrency level.

## Visiting heroes

Choose an owned campaign in Visiting hero before redeeming an invitation. The server snapshots its hero name and home level for that visit. The ally uses the host campaign's existing combat stats and effective level. Home inventory and class choices stay home. Local ally is still available to accounts without a campaign.

After accepting a commission, have the guest use Y and the host complete it with E. The guest account earns one permanent passport stamp per region and commission kind, even across visits, retries and restored campaigns. Three distinct stamps unlock a banner. Ten equip the native Survival +1 perk. The journal displays these benefits on the next full read. This first integration does not import guest equipment or add new skill rolls.

## Settlement watch

The owner can start or pause an independent civilian clock. Each real hour advances a day for six residents in each of the nine road settlements. They forage, patrol and train. The server checks due worlds every 15 seconds, in batches of 32. Restart catch-up advances up to seven days once, discards older intervals and preserves the fractional interval. Resuming a paused watch starts a fresh hour. Multiplayer commands use the same world lock and turn version as the clock.

These updates change the settlement report, food, threats and resident experience. They never act for a hero, change a contract or advance the adventure calendar. Like the guest passport, the watch persists independently of hero checkpoint restores. Restoring a hero turn does not rewind civilian progress.

## Private Android test

Start the server as above on a Linux host. For a USB-connected Android phone with debugging authorized, run `adb reverse tcp:8787 tcp:8787` on that host. Open http://127.0.0.1:8787 on the phone. For a separate guest use an incognito tab, save both sign-in keys and redeem the host invite. When done use `adb reverse --remove tcp:8787`. Avoid exposing this development service on a public port.

To repeat the emulated touch and keyboard smoke test, use a disposable server database, install Playwright and its Chromium browser in the test environment and run `python phone_check.py`. It creates a new test account and campaign.

### Phone-only option with an existing GitHub Codespace

From the repository root terminal on main, run `sh Unreal/Server/phone.sh`. This installs dependencies into a local virtual environment, builds the worker, runs tests and starts the loopback service with a separate phone.sqlite. Keep port 8787 **private** in Ports. Open its forwarded HTTPS address in a browser signed into the same GitHub account. The script configures the exact forwarded origin for WebSockets and secure cookies. No public URL or hosted database is required. Stop the server and codespace after testing. Codespaces usage can consume quota.

### Spatial simulation

The watch uses actual road links from the adventure map. It updates the party's road site first, then directly connected sites, then the remainder. Distant residents with equal jobs and experience are grouped in roster order and split at food and danger thresholds. Approaching the town expands them into individual records. This applies to the civilian watch only. Run `python spatial_bench.py` for the 100-town comparison. The native stage-31 control continues unchanged.

## Road encounters

The browser requests a moving window of detailed road records, consisting of the current town and its directly connected neighbors. The nine-site route graph and settlement summaries remain available for navigation. Each view replaces the previous detail window. This streams gameplay data only, without UE terrain or texture loading.

During travel the lead may share a ration or seize one once per settlement. The resident remembers and tells one directly connected neighbor. Listen for news when arriving and check the nearby settlements panel for the last five memories. The caravan and town histories are world records like the civilian watch. Restoring a hero checkpoint cannot replenish them or farm a second gift. Existing worlds start recording from their next interaction.

## Requests and road companions

During travel, friendly or neutral residents offer one reachable job at a time. Food deficits and threats determine the highest priority. Relief reserves one ration and adds four food on delivery. A patrol clears the destination threat. A completed job awards a seal and changes trust at both ends. Abandoning refunds the packed ration and costs trust. Resolving a request records the resulting stock without enabling offline time. Each source can sponsor one job per world. Native commissions remain separate.

Lark cares about sharing food, while Tarn wants to protect the provision reserve. Their reactions depend on supplies, past choices and active requests. Lark contributes one ration once at bond two. In solo crossing combat, try Hold and end your turn, then compare with Advance from the same checkpoint. Cautious makes a badly wounded ally brace instead of advancing. Guests retain direct control. Companion bonds and orders persist with the caravan.

## Mobile controls

The sticky navigation keeps four panels within reach.

- **Map / Battle** shows connected routes, travel costs, the journal and, in combat, hit points, movement and ally orders. Tap a lit destination to travel immediately.
- **Talk** shows the resident's reaction, caravan decisions, current request and independent companion advice.
- **Pack** lists provisions, seals, the ledger, guest perks and native relics. Open Inventory from the frontier menu for equipment changes.
- **Party** contains guest invitations, checkpoint restoration, nearby reports and the independent settlement clock.

For a short playtest, create a Highvale campaign, share a ration in Talk, accept a patrol, travel to site 4 and resolve it in Talk. Check Pack for the seal. Test battle separately at site 9 by choosing Fight. Keyboard command shortcuts are active on the map and battle screens and in the opened native inventory.

## Realm simulation

Open Realm to review each faction's territory and diplomatic status. Civilian control starts from native road ownership. It evolves separately from the frontier war. Each watch day, neighboring factions evaluate food, threat and prior relations. Wars can transfer unprotected border towns. Mediation consumes a caravan ration to suspend war for two civilian days. The owner can advance a day manually to playtest without waiting an hour. Neither action spends an adventure turn.

Read optimization caches up to 512 immutable native projections. Seat, aid state and native save form part of the key. Session, membership and world records are checked afresh. Each request receives a freshly decoded view.

### Market and service

In Realm, buy or sell rations using caravan silver. Food shortages and danger increase asking prices. Grain becomes food each day. Towns spend their own coin to import surplus along road links, with discounts for allies and embargoes for enemies. This market is separate from native forge currency.

Share food or resolve a request to earn local trust. With at least one trust and one ration you can recruit a local officer. Choose Warden to reduce danger or Steward to increase food before they specialize independently. Service grants one experience per day, doubled under your command. Specialists qualify at three experience, captains at ten. The prototype uses a 120-day career. Replacements enter independently and the local archive shows the three most recent retirees.

## Synced phone launch

Stop any old service before launching. In a private development checkout on main, start from the repository root. For the first upgrade from a pre-sync launcher, fetch the new script first.

```sh
git switch main && git pull --ff-only origin main && sh Unreal/Server/phone.sh
```

On subsequent launches the script fetches main itself. It refuses divergent branches, unpublished commits, tracked Unreal edits and failed fetches. It rebuilds the native worker and runs the service and narration tests before starting. The private phone.sqlite stays in this checkout. Moving to a new checkout or deleting a codespace does not transfer its saves. The screen shows the first eight characters of the server commit. Compare them to main before starting. Older revision-tagged clients reload on their next API call after a server upgrade. Changes merged after startup require restarting the launcher. For deliberate unsynced development only, STILLWATER_LOCAL=1 skips fetching and labels the build local.

### Dungeon Master

Open Talk and tap Narrate scene. Offline narration works without credentials. To test another model, set STILLWATER_MODELS to the absolute path of a private JSON profile file before launch. See ../Narration/models.example.json for the shape. Replace placeholders with verified endpoint and model values. Store credentials in environment variables only. The browser receives aliases, never endpoint credentials.

Each explicit provider request sends a small summary of the scene and possible narrative lines to the selected endpoint. The model can select an authored line by index. It cannot submit a turn, grant rewards or write new facts. Requests recheck membership and turn before displaying a response. The service falls back to offline narration on invalid responses, contention, provider errors or after 100 uncached requests per process. This is a bounded scene narrator, not a free-form referee.

## Local ChatGPT account test on Android

This opt-in path uses OpenAI's [direct local client flow](https://developers.openai.com/siwc/token-sharing-open-source/sign-in). Confirm eligibility before distribution. Hosted and commercial deployments require separate review. Keep the server and browser on the same trusted device. Codespaces and forwarded origins disable linking. The normal offline and provider buttons remain separate.

Install Termux from F-Droid. Run these in Termux, using private application storage.

```sh
pkg update && pkg install -y proot-distro
proot-distro install debian:bookworm --name stillwater
proot-distro login stillwater
```

In the Debian shell run

```sh
apt update && apt install -y git ca-certificates python3 python3-venv g++
cd ~
git clone --depth 1 https://github.com/johndonaldlloyd/dnd-god.git
cd dnd-god
STILLWATER_CHATGPT=1 sh Unreal/Server/phone.sh
```

Leave Termux running. In Chrome open http://127.0.0.1:8787 exactly. Create a game account, save the private game key, enter Highvale and open Talk. Choose Continue with ChatGPT, review the permissions and approve in that same browser. Returning to Talk should show the connected identity. If Android stops Termux, restart the launcher and begin a new sign-in.

Tap Refresh models. Only models listed by the connected account are offered. Select a model and tap Test selected model once. Check Ready and compare Requested and Returned. An absent model or a different returned identifier is not confirmation of that model. Narrate with ChatGPT sends the current scene summary and three authored lines for selection. Both buttons use plan limits or credits. Neither advances a turn or retries with another provider. A stale turn can still consume usage. No live request is made by the automated tests.

One ChatGPT link belongs to one local game account across saves. Anyone with that game key can use the link on that installation. Credentials are stored as restricted plaintext files under ~/.config/stillwater/chatgpt, outside saves. Do not sync this folder. Sign out of the game to end a browser session. Choose Disconnect in Talk to remove the link. If revocation is unconfirmed, disconnect the app in ChatGPT settings too. Disconnect before deleting the installation.

For later sessions run `proot-distro login stillwater` in Termux, then `cd ~/dnd-god && STILLWATER_CHATGPT=1 sh Unreal/Server/phone.sh` inside Debian.

## The last fare · phone playtest

Restart the launcher on main and reopen the local URL. An existing expedition at the road map can play the river chapter immediately. To test creation, choose Campaigns, pick a region, open Session zero and enter a title and premise. Choose a tone for the DM and a rule for the bridge. Choose a hero, vow and temperament and tap Set forth. Every campaign uses the same river chapter and underlying regional rules. Custom text supplies narrative context and does not generate new levels. Party → Share campaign settings produces a reusable JSON template, without character progress, player IDs or keys.

Try the chapel and look under the flagstone. Visit the kitchen and hear Iona out before approaching the collector. Compare her reaction to a threat. In battle, red lanes show where the next attack will land. The lead controls the hero and a guest can distract once per round. The bridge has its own HP, skills and initiative. Death locks adventure actions until the owner restores an earlier turn or opens a different expedition. Restoring dismisses any guest. The caravan and settlement simulation still follow their existing independent persistence rules.

Talk → Local hint matches keywords. For free-form play, link and refresh models in Talk, select a model, then type a question and choose Ask ChatGPT. This sends the chapter, custom campaign details, scene summary and up to two recent exchanges to the selected model. Responses are advisory and may be inaccurate. Only confirming an available action submits a move. Conversations live in the current tab until reload or sign-out. The separate Narrate with ChatGPT button still selects a prewritten line.

Story progress is a sparse versioned overlay keyed by world and turn. Legacy saves derive defaults from their original creation command. Story moves and restores commit with the native event in one transaction. No native snapshot rewrite or Unreal Editor change is required.

### Local regression samples

Each step ran the same compiled 50,000-person, 120-day native workload, PostgreSQL account burst and guest synchronization loop. Native checksum was 61709334 throughout. Wall times are single runs on a shared host. The native workload excludes phone rendering, DM calls and Python chapter logic. Account p95 includes client queueing. These samples do not measure 1,000 simultaneous model calls.

| Step | Native seconds | 1,000 accounts p95 ms | 100 guest cycles seconds |
| --- | ---: | ---: | ---: |
| Referee | 3.88 | 6213 | 4.40 |
| Hero | 4.18 | 5961 | 4.34 |
| Exploration | 5.91 | 6597 | 5.08 |
| Companion | 8.58 | 7777 | 5.20 |
| Artwork | 10.71 | 5896 | 4.32 |
| Battle | 4.40 | 6706 | 5.17 |
| Session zero | 3.93 | 5797 | 4.74 |

Run python -m unittest in Unreal/Server with the worker built. For the browser flow, run phone_check.py against a disposable local server with Playwright Chromium available. It creates accounts and saves. It needs no provider credentials.
