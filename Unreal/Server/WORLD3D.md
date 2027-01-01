# Browser 3D playtest

Use the existing phone.sh launcher, open the game in a WebGL-capable browser and press **3D** in the campaign header. The game starts in 2D. Returning to 2D or reloading never changes the saved campaign.

## Scope

- Walk the quay with a drag, tap a destination, or use the arrow keys. The forest camp is a local extension of the quay. **Centre** walks home. Only the normal outskirts action advances the shared adventure.
- Tap the resident for work and local requests, Iona for the ferry story or the collector to approach the bridge. Lark and Tarn use current council advice at camp. Free movement is local. Players share turns, not frame-by-frame positions.
- During a bridge duel the buttons and lane overlays remain authoritative. Move right and cut the cargo net to see the suspended crate break. Reduced motion shows the resulting state immediately.
- Chapel, wilderness, vault and native tactical crossing views still use their existing renderers. The 3D preference lasts until reload or a renderer failure.

## Runtime and test

The launcher runs runtime3d.py to cache the unmodified Babylon.js 7.54.3 distribution from npm under .venv. The initial archive is about 16 MB. Both archive and browser script digests are checked. The page loads only from the local server. A missing cache leaves 2D available. On a manual development setup run python runtime3d.py before starting server.py.

Use a disposable SQLite game server on loopback port 8787 for world_check.py. It creates an account. Install Playwright and set CHROME_BIN to a test Chromium executable if needed. The test exercises software WebGL, NPC dialogue, a real bone rotation, traversal, turn preservation, lane changes, a cargo hit, and switching to 2D. The normal CI browser tests cover the fallback. Native NPC simulation and network timings do not measure GPU performance.

Before enabling 3D by default, profile frame times, battery cost and context loss on Android hardware. The figures use a procedural rigid skeleton and simple materials. Production art, continuous movement replication and a full replacement for every map are outside this slice.
