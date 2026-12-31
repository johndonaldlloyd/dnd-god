# The Grain Road | First chapter

Camp has ten coins and no food. Its riders will take ten stores from the pass at dawn. Get there before them. The choice is whether to settle an old debt, pay, hold the pass by force or stand aside.

## Play without Unreal

From Unreal/ with a C++17 compiler, run the same draft, host, encounter and region code in a terminal.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror Examples/FirstJourney.cpp -o first
echo '2 5 6 9 Q G' | ./first
./first
```

This fixture always starts fresh in Highvale with seed 42. Enter uppercase keys separated by spaces or newlines. The first route should end with 10 food, 10 coins and no raid. Try T instead of G, then compare the treasury. To fight, choose F and follow the terminal controls. The terminal has no disk saves or village view.

## Unreal playtest

1. Build the editor target with BuildCheck.cmd on Windows. Follow [the creator guide](CREATOR.md). On Appearance try J and H. The creator art stays fixed. Check the selected jaw, hair color, banner and class gear on the field model after closing the map with B. Check movement, foot height, tint and camera in both modes.
2. B toggles the board. Gold marks the party. Jade roads show direct destinations. Use 1 through 9 to travel. A negative number indicates the cost in watches. You can arrive at 9 exactly at zero. A first visit to a stocked intermediate site with at least seven stores restores one watch if you arrive before the deadline.
3. Each seed has a route through 5. From 1 take 2 or 4, whichever connects to 5. Visit 5, 6 and 9. Ask with Q and show the ledger with G. Repeat on a new slot with T (pay ten), L (leave) or F (start [combat](EXPEDITION.md)). For a missed deadline, travel between 1 and 2 repeatedly. Confirm that day three resolves once.
4. Restart after travel, during dialogue, during battle and at the ending. Continue the same slot. Check the route, encounter positions, food and treasury where applicable. SW3 travel and tactical inputs are saved by the host before broadcasting accepted changes. F5 also saves manually. Test a conflicting external edit on a disposable copy. A rejected write must cancel the action.
5. With two PIE windows check the lead alone can travel, both see the same location and only the active seat can act in combat. Disconnect the guest during their turn, then rejoin. Check the lead figure and fixed companion appearance on both clients. Try a third window as observer.

## Scope and compatibility

- SW3 freezes the procedural generator, route IDs, encounter rules and initial economy for replay. New versions must preserve these rules or provide a migration. Legacy SW1 and SW2 campaigns skip travel. Local village state and camera remain separate. Stance preferences and network seats are temporary. AI moves are replayed as actions.
- The three climates use nine connected sites on a strategic map. Elevation changes travel cost. Factions supply ledger access. Two districts exchange real inventory, and other sites have local caches. A witness records the outcome. The first encounter ends on day three. Continue with [the camp playtest](CAMP.md). The field village is still a shared prototype with no procedural landscape streaming.
- Field meshes use engine primitives and simple stride motion. No skeletal rig, live 3D creator preview or production equipment assets yet. The 1,536 appearance codes include legacy combinations outside the creator.
- Next, connect the day-three witness to a return conversation. Test two endings with identical food totals but different witness memories. Then place a walkable pass and camp from the saved site IDs, keeping decisions authoritative on the host.

## Cost check

Run sh test-local.sh and sh Benchmarks/expedition.sh from Unreal/. The [Linux sample](Benchmarks/journey-linux.csv) covers 50,000 residents in 100 districts over 120 days. Each stage completed 6,012,000 units of simulation work.

| Cumulative stage | Additional daily work | Elapsed seconds |
| --- | --- | ---: |
| 8 | Create and reload campaign, including initial region | 4.611 |
| 9 | Assemble a field figure | 3.964 |
| 10 | Generate an extra region | 3.918 |
| 11 | Travel, ask, deliver and reload | 4.219 |

Single runs vary considerably on this shared machine. Percentiles describe world simulation slices. The trial adds one party per day and excludes rendering, disk, transport and Unreal. Do not extrapolate to simultaneous online parties or frame rate.
