# Playtest the campaign creator

This branch supersedes the direct startup and C key preset instructions in EXPEDITION.md. Build with BuildCheck.cmd, launch StartEditor.cmd and press Play. Windows runtime and packaged assets still need testing.

- **New** — Enter or click New Campaign. Choose Story, Tactical or Brutal for 12, 16 or 20 raider HP.
- **World** — Highvale removes the wire, Cinder March starts in darkness, Frosthold takes three blows to break the gate. All three use the prototype village and tactical board.
- **Hero** — Choose ancestry, background, class and banner color. On Appearance, J changes jaw width and H changes hair color. Use Up and Down to select, Enter to advance and Backspace to return. Click any visible step to revisit it. Change the name with F2 or click the name, use Latin letters, spaces or hyphens and press Enter. Controller D-pad and face buttons navigate with the suggested name.
- **Review** — Check the choices. Begin Adventure validates the draft on the host and allocates the first unoccupied slot. The preview uses original 2D art. Team and base names are story previews. The modular field figure appears in the village.
- **Play** — Walk with WASD, Tab changes distance, B toggles [the journey](FIRST-JOURNEY.md) and encounter. The lead saves with F5 while the board is open. New campaigns use Saved/Campaign-01.txt through Campaign-09.txt. The original Saved/Crossing-v1.txt remains available. Waterworks have a separate shared prototype journal.
- **Continue** — Left and Right cycle occupied slots. Use C or click Continue. Unknown or invalid saves are not reused as free slots. Keep backups. This build has no in-game delete command.
- **Co-op** — The first player picks a campaign. Other clients wait. After launch, the first two seats have orders and the rest observe. Run one game server per save folder.

## Local theme

The optional private pack is extracted at repository root with the editor closed. It only affects the desert pitch. Files live under Unreal/Saved/Creator, ignored by Git. Desert.txt has six ASCII lines in order, world name, suggested hero name, hook, rule summary, base and team. World.jpg is a 16:9 vista. Hero.jpg is a portrait for the infernal preset. No executable content is imported. Local story text does not add new combat mechanics or import campaign history. Other clients need their own local presentation data. Public assets in Content/Creator are original generated illustrations for this prototype.

## Reproduce checks

From Unreal/ run `sh test-local.sh` and `sh Benchmarks/expedition.sh`. Stage 8 builds and reloads one draft per simulated day alongside the 50,000 residents. All samples exclude loading the art, disk, engine rendering and network transport. See [sample results](Benchmarks/creator-linux.csv) and [implementation plan](IMPLEMENTATION.md).
