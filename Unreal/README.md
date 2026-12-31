# Stillwater village study

Start with the [campaign creator](CREATOR.md) and [implementation plan](IMPLEMENTATION.md). New sessions now open the creator before starting [The Grain Road](FIRST-JOURNEY.md).

UE 5.6 desktop C++ prototype. The two stops are side-by-side previews of a recurring guide. Both use the same world-local appearance record. The block buildings and guide are temporary engine primitives. The [Crossing playtest](EXPEDITION.md) adds an encounter with AI and separate saves. Field figures use procedural limb swings. Browser saves are unchanged.

On Windows install UE 5.6 via Epic Games Launcher and Visual Studio 2022 17.14 with Game development with C++, MSVC v143 and a Windows SDK. Right-click Stillwater.uproject and generate Visual Studio project files. Open the solution, build StillwaterEditor using Development Editor / Win64, then open the project.

The Entry map starts empty. Press Play in Selected Viewport and click inside. Close the regional map with B. Use the mouse and WASD to walk down the street. Tab changes perspective and B opens the regional or tactical board. Expect four buildings, then six. Compare the two figures on your right. Both should have round heads and the same broad hat. Escape stops play. Check the Output Log for errors. This editor test is pending.

For an independent model test from Unreal/ run
```
g++ -std=c++17 Tests/Route.cpp -o route && ./route
```
This checks changes across towns, independent world copies and a different guide. It does not compile Unreal or check rendered pixels.

## Local development

No AWS account, hosted database, game server or API keys are required for this scene. After installing the Windows prerequisites above, double-click StartEditor.cmd to build and launch. For custom installs set UE_ROOT to the folder containing Engine first. Press Play after the editor opens.

On Linux with a C++17 compiler, Python 3 and Node 22+ run `sh Unreal/test-local.sh` from the repository root. This runs the route and 1,000-world isolation tests in temporary storage. These are sequential in-memory tests. They do not measure concurrent player capacity, persistence or GPU performance.

## Windows compile check

Close the editor. With the prerequisites above installed, double-click BuildCheck.cmd from an extracted checkout. No generated solution is required. For automation run `Unreal\BuildCheck.cmd --no-pause` from cmd.exe at the repo root. Exit 0 requires both a successful build and the editor module DLL. The latest output replaces Saved/BuildCheck.log locally. Review paths before sharing logs.

This compiles the project editor target against an installed engine. It does not rebuild Epic's engine from source, run standalone tests, launch a viewport or validate replication. After PASS use StartEditor.cmd and follow the playtest above.

## Waterworks playtest

Use one standalone editor player with the game viewport focused. The blockout uses the first town (Headwater) and second (Reedbank). Close the board with B and walk between the houses. Press I for a local report and next-dawn forecast. Emptying the last two units feeds everyone that day. A shortage begins when fewer than two are available before consumption. Water crates and a market stall are temporary shapes. Markets close below three units.

- N advances one day anywhere. Each town consumes two water. The damaged channel supplies three total, restored supplies four. Excess beyond eight spills.
- F at Headwater switches between keeping all flow upstream and sending two units per day downstream.
- R at Headwater spends two upstream water to repair the leak. H loads two units there or delivers them at Reedbank. Moving around costs no time.
- At Headwater, look just past the crates on the right. F should raise the gate for sharing and lower it for diversion. R fills the gap facing the road. Restart Play and check that both changes remain. Inspect before and after F to compare tomorrow’s local reserves without advancing time.
- From fresh saves press N three times. Inspect Reedbank for a closed market and one shortage day. Return upstream, press F, R, H. Deliver with H downstream. Repeat the haul once. Advance a day and verify Reedbank trades again. Restart Play and check both reserves. Compare with sharing on day zero without repairing.

One writer only. Saved/Valley-0.txt and Valley-1.txt rotate on accepted orders. Shut down play and move both files together to a backup folder to start fresh. A torn or damaged v1 slot falls back to its valid sibling. The next accepted order replaces the damaged copy. This first journal supports 50,000 actions, uses an accidental-corruption check and trusts the local user. It stores the valley only. Browser saves are untouched. No multiplayer, network authority, real art, persistent NPC integration or offline time progression yet.

### Move or recover a valley

Stop Play on both machines. Back up each machine’s existing slots separately, then copy the source slots together into an empty Saved slot pair, keeping their exact names and bytes. A first action creates only Valley-1.txt. No conversion is needed for valley-v1. Do not combine snapshots from different sessions. Two valid slots must contain consecutive turns of the same history with even revisions in slot 0.

Unknown formats, unreadable or oversized files, mismatched pairs and damage without a valid sibling block play orders. Preserve both originals before restoring a known good pair or a single verified slot in its original position. If a file changes during play or a write cannot be verified, restart Play and inspect with I before retrying. An unverified action may already have landed. This check does not lock files against concurrent writers.

Tested with sh Unreal/test-local.sh and node --test. Editor compilation, input, visual transitions and save rotation on Windows remain unverified.


## Optional local waterworks props

Stop Play. From the repo root run `node Unreal/Validation/import-props.js` to install the [original sample catalog](Validation/village-props.json). The importer validates the JSON before replacing only `Unreal/Saved/VillageProps-v1.txt`. To use another local catalog, pass its JSON path as the first argument. Append `--stdout` after the path to preview the compiled data without installing. Keep the source JSON if you want to reinstall it later.

In a standalone session with fresh valley slots, enter the village and close the board. Look for four brass-banded casks and a striped canopy at each market. At Headwater press H to load two water. Expect two casks to disappear and the stall to close. Deliver with H at Reedbank and check for six casks there. Restart Play to check the same counts. The gate uses its original shape because the sample omits its recipe. Stop Play, move only `VillageProps-v1.txt` out of Saved, and restart. The counts and closures should persist with plain blocks. Windows viewport verification is pending.

### Catalog contract

- Use version 1 and one to three unique recipes from `village.water.v1`, `village.canopy.v1`, and `village.gate.v1`. Use a distinct asset ID per recipe. IDs and sources start with a lowercase ASCII letter or digit and use up to 64 lowercase letters, digits, underscores or hyphens.
- Only global assets with a declared source and a license of `original-cleared` or `CC0` are accepted. Verify rights before sharing. These fields are declarations. No files or metadata are uploaded.
- Each asset has one to eight parts. Each row is `[shape, x, y, z, width, depth, height, rgb]`. Choose cube, cylinder or sphere. Use integer centers and positive integer dimensions inside the original cube from -50 to +50 on each axis. Use six lowercase hexadecimal digits for sRGB.
- The importer accepts up to 64 KiB of JSON. The C++ reader independently validates up to 4 KiB of compiled text at startup. Absent or invalid catalogs use original shapes. An omitted recipe falls back independently. The renderer uses engine primitives only. It accepts no external mesh paths, code or gameplay settings.
- Decorative parts follow the original actors. Their collision stays disabled. Gameplay, campaign and valley save formats, and multiplayer behavior are unchanged. The standalone suite feeds importer output to the C++ reader in temporary storage without touching the installed catalog.
