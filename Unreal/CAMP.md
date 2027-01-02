# The road home
After camp, continue with [Beyond the Grain Road](FRONTIER.md).

Start with [The Grain Road](FIRST-JOURNEY.md). On returning, use B to toggle between the field and the map. On the map, the lead commits orders. In the field, walk east from the original village to the camp, market and pass. Their sites are always 1, 5 and 9. Each has open-front shops and static residents. Town layout uses the site name, climate and elevation. The walk is a presentation of three places, independent of regional travel and its costs.

## Play without the editor

From Unreal/ run

```sh
g++ -std=c++17 -Wall -Wextra -Werror Examples/FirstJourney.cpp -o first
echo '2 5 6 9 Q G R H N X V V V P M A Y E' | ./first
```

Expect Miri in the army, a second volunteer, a bow, Warden 2 and Scout 1, day four, 11 food and one guest stamp. The demo simulates the guest on Y and starts with an empty visitor record each launch. Omit Y for solo. Compare with `2 5 6 9 L R H A E N` to see restitution restore enough trust to enlist.

| Input on regional board | Effect |
|---|---|
| R, then H | Listen to Miri, then offer the driver sanctuary. Trust and fear come from individual witnesses. |
| N | Invite Miri if she trusts you. She remains a named recruit unless promoted. |
| Z or X | Assign a shield and defensive tactics or a bow and scouting duties. The ally field figure takes the kit. |
| V | Complete one drill. Three distinct drills take Miri from CR 3 to CR 6 and Finch volunteers. |
| P, then M | Promote to companion. After three drills optionally replace the CR sheet with a fixed two-class build. |
| A or D | Accept or decline the current contract after talking to Miri. |
| Y | Guest only. Offer one extra recovered sack before the lead resolves the job. |
| E | Complete the contract, settle inventory and advance one day. |

The district selects a contract from plunder, food deficit, an import, or a patrol when quiet. Restitution returns four sacks, then the council buys enough to reach its reserve at one coin per sack. Recovering a sack with guest help reduces that purchase from four coins to three. The relief job sends five sacks. Escorts and patrols clear the pass threat. Contracts resolve by command in this prototype. One contract per campaign is available. SW4 adds a bounded camp log after battle replay. Existing SW3 runs stay unchanged until a camp order is committed. Old campaign builds cannot read SW4. Back up saves before testing.

## Walk to the grain racks

In a journey campaign, close the board with B and walk east past the two waterworks towns. Look along the right edge of the main road near the middle of each district. Each rack fits 25 sacks in five rows. Walk within 2.2 metres of the rack to read its stock. The camp and pass show live food, reserve and unit price. A horizontal plank means food is below reserve. The market shows its travel cache. Visiting the rack on foot spends no watches and cannot claim a ledger or deplete a cache.

After resolving the pass, speak to Miri with R on the board. At the camp rack the lead can now press J to accept the displayed job. K completes the accepted job and spends one day. A guest at the rack can offer aid with Y before completion. The board controls remain available, including D to decline. Both routes use the same campaign commands, save slot and guest credit. The shared waterworks journal is separate.

### In-editor checks

1. In one new campaign, obtain the ledger at site 5, reach site 9, ask with Q and show the ledger with G. Expect ten sacks at camp and fifteen at the pass. In another campaign, use L at the pass. The totals match, but the raided pass has crossed boards.
2. After the raid, talk to Miri and complete restitution at the camp rack. Expect the crossed boards to clear and the treasury to fall from ten to six. Reload and compare both racks. Decline in a separate run and check that the crossed boards remain.
3. Repeat with a guest who joins after acceptance. Check that both windows show the same stores. Y should show aid ready. Disconnect the guest before completion and check that aid clears. Reconnect, offer again and finish. Expect seven coins left. Observers cannot commit orders.
4. The standalone test in `Tests/Granary.cpp` checks the data and command rules. Verify mesh placement, replication, key input and HUD legibility in UE 5.6 before signing off on the field display.

## Two-window playtest on Windows

Use separate PIE windows. Join as the ally after A, press Y and check the lead sees aid ready. Disconnect before E. Confirm completion gives no guest supplies or reward. Repeat with the guest present and check one extra sack and a stamp after the host save succeeds. The ally uses the host campaign's existing combat sheet. Visitor level display uses a development home level of 16 and maps Story, Tactical and Brutal to visit levels 3, 5 and 7. These are stand-ins until account progression exists.

The visitor keeps one local Saved/Visitor.road record per installation. It stores one stamp per region and contract kind, up to 12. A repeat earns no second stamp. Three stamps unlock the [+] banner indicator, ten equip Survival +1 in the skill model. No field skill roll consumes this bonus yet. The host never accepts a client level or credit amount. This is trusted local development. The file is editable, shared on one installation, and a failed delivery after a host save has no recovery service. Online identity and cross-device sync are pending.

## Benchmark scope

[Incremental samples](Benchmarks/return-linux.csv) use 50,000 residents over 120 days and 6,012,000 world work units per stage. Stage 12 adds witness dialogue and replay, 13 builds town lots, 14 advances the roster, 15 checks 100 districts each day and resolves a sample contract, 16 adds another campaign with guest assistance and a visitor record. These are successive development builds with one sample each. Shared CPU timing varies. Compare work counts before interpreting elapsed time. The percentile fields measure world slices only. No actor spawning, rendering, networking or disk I/O is timed.

Reproduce the cumulative workload on the current build using sh Benchmarks/expedition.sh. Run sh test-local.sh for portable regressions. Unreal compilation and collision, visuals, input and RPCs require the editor.
