# Crossing playtest

For the new entry screen follow [CREATOR.md](CREATOR.md). C changes the preset only on legacy saves before play. The creator replaces direct startup.

The Expedition branch uses CrossingMode on the existing Entry map. It inherits the village geometry. It does not require the separate waterworks branch. No personal campaigns or browser saves are loaded. The 3D marker and tactical HUD are prototype visuals. The board is a separate encounter and does not move the 3D character around the village.

## Windows first hour

1. Close the editor. Run BuildCheck.cmd and inspect Saved/BuildCheck.log. Stop at compiler errors. StartEditor.cmd launches the project when the build succeeds.
2. Play in Selected Viewport. Click inside. Walk with WASD and steer horizontally with the mouse. Tab should ease between a close follow view and a high view over a quarter second. Check the floor, roof occlusion and camera collision in both towns.
3. On new campaigns, follow FIRST-JOURNEY.md and choose F at the pass to open the 5 by 3 encounter. B closes it and restores walking. A represents the lead, B the companion, and X the raider. C cycles the lead's three origin presets before the first action. Check that HP changes. Face and dye IDs now dress the field figure.
4. Start with T to disarm the adjacent trap. Arrow keys move one square, up to twice per turn. Enter ends a turn, G braces, Space strikes an adjacent enemy. A live trap deals five damage including lethal damage. U opens an adjacent gate. K damages it and two hits destroy it. L darkens the west bank, hiding the lead there until they leave cover or strike. These are custom prototype rules.
5. 1, 2 and 3 select advance, hold and cautious orders for the solo companion. The raider and active companion path around danger and strike from adjacent tiles. A normal strike hits on a d20 of 7 or higher, 14 against a braced target. Damage is four or eight on a natural 20. Zero HP removes a combatant. Winning closes the crossing to the raid. Losing advances the two-district simulation to a successful raid.
6. As lead, use F5 mid-turn and wait for confirmation. Stop Play and start again. Compare tile positions, remaining movement, gate, trap, HP and last roll. Replay the same next attack. To start over with the editor closed, move Saved/Crossing-v1.txt to a backup location. Never overwrite a file rejected by the loader.
7. Test as a listen server with two players in separate windows. Check both see the floor and the same board after B. A should disarm while B cannot move early. Disconnect B during B's turn. The AI should continue. Rejoin and verify the newly assigned seat. Verify the guest cannot save. Test swapped disconnect order and terminal combat.

## Mid-turn departures and recovery

Use disposable campaign slots for this test. From a new journey, reach the pass and choose F to fight. On a listen server with two players, end the lead turn with Enter. While the guest controls B, disconnect the guest.

- The server revokes the old ticket immediately. It plays the missing ally and raider turns on a copy, verifies the campaign save, then shows the resulting board. Reconnect as the ally and check that both players see the same HP, rolls and turn. Restart from the slot to compare. With both seats empty the host does not advance combat.
- To check a conflict, back up the disposable slot after the lead ends the turn. Replace it with a different test save before disconnecting the guest. The board should pause at the guest turn without replacing the external edit. A guest or spectator cannot force a retry. For a transient disk error, resolve it and press F5 as lead. For an external edit or uncertain write, stop Play and inspect the slot before continuing. Reopening uses the file on disk.
- If the guest seat fills again before a successful retry, its new ticket takes the original turn. A new player cannot reuse the old ticket. If the lead seat is empty, a guest does not inherit permission to save.
- A failed replacement that leaves no destination can leave a verified stage named like `Campaign-01.txt.<id>.tmp` in Saved. With Play stopped, preserve all copies first. Check the stage in an empty disposable slot before choosing which progress to keep. The creator never loads temporary files automatically.

`Tests/SeatRecovery.cpp` runs the host, replay and campaign write logic with simulated storage failures. It compares solo and repeated disconnect encounters across 32 seeds. Windows file replacement, editor input, actual network disconnects and packet loss still need in-engine verification.

## Limits

- The server assigns the first two connected controllers to seats. Others observe. A vacated seat can be claimed by the next connection. This is a trusted development session with no identity service, matchmaking or host migration. Reliable RPCs carry decisions and the small board view. They do not replicate the offscreen population.
- SW1 uses bounded deterministic replay of character data, seed and accepted tactical actions, including AI actions. It reconstructs the encounter and its two founding districts. It excludes free-roam position, camera, live connections, current AI preference, and unrelated world state. A checksum catches accidental corruption. It is not an authorization mechanism. Maximum history is 4,096 actions. Do not change SW1 behavior without a version bump and migration tests.
- SW1 and SW2 use manual saves. Journey campaigns autosave accepted actions and AI turns caused by seat changes. F5 also saves manually. The host checks exact slot bytes before and after staging and reads back the promoted file. These checks do not lock out another writer. There is no cloud sync. Use one local server per save directory. The Windows file path, actual render, networking and input are pending in-editor verification.

## Performance

Run `sh test-local.sh` and `sh Benchmarks/expedition.sh` from Unreal/. Stage 0 runs the original full living world. Stages 1 through 7 progressively add 600 camera steps per simulated day, a combat round, trap and gate interactions, up to 24 AI decisions, origin construction, an in-memory save round trip, and a host with disconnect and reconnect. Each stage executes 50,000 residents over 120 days plus 12,000 district updates.

Read elapsed_s beside world_wall_s. Their difference includes foreground work and timer overhead. The same background trial runs alongside small independent encounters. These numbers do not measure 50,000 simultaneous battles, frame time, real packets, disk or Unreal. Compare the activity counters for determinism. Raw wall times on a shared machine are unsuitable as a fixed CI gate.

| Cumulative workload | Run 1 elapsed s | Run 2 elapsed s | Run 1 extra ms | Run 2 extra ms |
|---|---:|---:|---:|---:|
| World alone | 4.42087 | 4.01199 | 1.84 | 0.99 |
| Camera | 4.30584 | 3.96441 | 1.42 | 1.47 |
| Combat | 3.0151 | 5.20081 | 2.83 | 2.18 |
| Environment | 2.62067 | 3.807 | 3.24 | 3.75 |
| Companion | 8.09762 | 3.63934 | 3.38 | 5.65 |
| Character | 2.78363 | 4.29172 | 2.65 | 4.73 |
| Replay | 2.86595 | 4.81004 | 7.64 | 23.38 |
| Authority | 3.44403 | 6.81345 | 11.28 | 22.53 |

[Run 1](Benchmarks/expedition-linux.csv) and [Run 2](Benchmarks/expedition-repeat.csv) are development snapshots from Linux with GCC 14.2 at -O2. The latter includes the reveal-on-strike fix. All background counters matched across every stage. Extra time is an approximate residual over 120 days, with no claim of statistical significance.
