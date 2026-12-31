# Stillwater · playable prototype

A short solo RPG and an experiment in carrying a story between a game and a conversation. Stillwater is a working title.

**Play** — [Download the source ZIP](https://github.com/johndonaldlloyd/dnd-god/archive/refs/heads/main.zip), extract it and open **index.html** in a modern desktop browser. No build, account, API key or internet connection required. For a stable storage origin run `python -m http.server 8000 --bind 127.0.0.1` from the extracted folder and visit http://localhost:8000.

**Try this** — Ask about the lamp, let the girl choose, then look for a new option at the winter house. Play again and give away your fare. Compare what changes. One check uses a d20 and a difficulty bonus. Other solutions simply work.

**Create** — Open Story studio. Change your hero, world rule or difficulty. Select Two-path template and edit the JSON under Edit scenes and paths. Scene 0 opens the story. Each option has a label and a numeric to destination. Optional dc and fail add a check. A successful gain unlocks matching need options. End with an empty options array. A world rule sets the premise in prose. Authors implement its effects through paths.

**Share** — Start your remix and immediately use Save file for a fresh playable copy. Load file accepts journey.json. It includes every branch, hero and roll. Keep private material out. One browser slot autosaves when supported. Save to disk before switching devices, tabs or stories. A run supports 500 actions. Imported files are limited to 5 MB. Use trusted files and review text before sending it to any AI.

**Continue elsewhere** — Export 00 prompt creates a standalone Markdown handoff with the visible checkpoint and guidance for a human or AI facilitator. Free-form play happens there. The browser runs authored choices and cannot import conversational continuations.

## Develop
Run `node --test` on Node 22+. For browser tests install Playwright and Chromium as shown in the workflow and run `node smoke.cjs`. See [contributor guide](AGENTS.md) and [product and architecture proposal](DESIGN.md). The engine uses original lightweight rules. No external game content, analytics, cloud storage or billing is bundled.

## DM playtest

See [The Last Bell and the decision review plan](DM-DESIGN.md) for lethal choices, earned callbacks, test cases and remaining integration work.
