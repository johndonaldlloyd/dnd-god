# Offscreen lives

Run one BackgroundWorld per campaign on a single authoritative worker. This C++17 prototype has no engine, model, network or storage dependency. The UE worker and save adapter are future work.

## Try a village

```cpp
using namespace StillwaterPeople;
BackgroundWorld World;
World.SetNeeds(1,{2,0,0});
World.Commands()->Add(7,3,{2,true,false});
World.Register(7,1,Craft::Medicine);
World.Pump(1,128);
// World.Status(1).Wounded == 1, World.Inspect(7).Last == Activity::Treat
```

With a second healer, both wounds can be treated today. A single healer takes two days. Each work unit represents routine assistance, patrol coverage or survey work. Combat, permanent injuries, death and story outcomes remain with encounter resolution. Patrols cannot erase a raid.

## Time and ownership

- SetNeeds replaces a district's work totals. Register each resident once in stable order. Duplicate registrations fail. Use Reserve before taking over a character in a live scene. Full recruits and combat assignments automatically skip background work.
- Pump(targetDay, budget) processes at most one day and returns the number of deliveries plus resident checks. Call until CompletedDay reaches the target. Empty days can advance with zero work. Keep the target monotonic. Apply player commands only between days. Never retain Commands pointers across calls or advance either clock independently.
- Due couriers go first. Each registered resident has one daily turn. The 24 buckets distribute turn order, with rotating priority to reduce first mover advantage. They do not represent live hourly AI. No frame scans or all-pairs comparisons. Map lookups scale logarithmically. Each day still costs one visit per registered resident plus due messages.
- While Busy, reads are partial. A future UE adapter should publish completed snapshots or deltas only, decouple rendering from catch-up and limit elapsed worker time as well as work count. No concurrent access to mutable state.
- Decision priority is rest after three active shifts, then qualified medical work, guard duty, scouting and basic training. Goals or prior mastery qualify a worker. Training stops at 10 practice points and routine work stops awarding practice at 30. These are tuning defaults. Milestones stay exclusive to explicit events. Command has training only.
- A long rest still simulates every day. Before scaling further, measure queue depth, starvation, resident memory, snapshot cost and catch-up time on target hardware. Sleeping idle districts until an event arrives is a candidate optimization. Preserve fatigue, order and news timing when skipping work.

## Reproduce from Unreal/

```sh
sh test-local.sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror Benchmarks/BackgroundWorld.cpp -o /tmp/world-bench
/tmp/world-bench
```

The benchmark uses 100 districts, four goal types, 120 days, 128 checks per call and no incoming mail. It excludes setup, rendering, persistence and replication. Timings are wall clock and include scheduling jitter. Tests separately exercise courier bursts, reservation, milestone isolation and equivalence across budgets.

## Living districts

Call Enable(Layer::Events) before registration to opt into the full prototype. Base remains the compatibility default. Each stage includes the preceding stages. SetNeeds updates the original three counters only. Use SetMarket and Link separately. Population and district commands are trusted simulation operations.

1. **Needs.** Staggered hunger every third turn competes with duties. Residents forage if they cannot buy food. Motives bias shelter, basic training, public service or paid work.
2. **Economy.** A meal costs one coin, or two below reserve. Each paid harvest transfers one treasury coin to a resident and adds the local yield. Foraging feeds only the forager and costs their shift. Scarcity costs time here. Starvation and death need encounter rules.
3. **Relationships.** Pair consecutive registrants with the same craft and home. A peer with spare cash can offer a coin. A more experienced peer can teach weekly. Both actions build reciprocal bonds. Bounded to one contact per person. Family trees, romance and rivalries remain future work.
4. **Factions.** One council and one directed route per settlement. Cooperative councils pay for surplus grain. Expansionists mobilize for two days before trying to seize surplus. A fully patrolled destination blocks theft. The model represents pressure on stores, with no simulated battlefield casualties.
5. **Events.** Each district gets one current report with a start day, affected neighbor and deficit. Persistent shortages, mobilizations, raids and successful defenses produce signals. Read after day close. The counters track transitions, including a warning replaced by a raid. They do not count completed quests. Narrative and visibility belong to the encounter layer.

Stages 4 and 5 use one additional budget unit per district each day. Stable registration order and identical commands are required for reproducible replay. No district-wide loop bypasses the remaining budget.

## Compare layers

From Unreal/ on Linux with GCC, run

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror Benchmarks/Layers.cpp -o /tmp/layers
for n in 1 2 3; do /tmp/layers > "/tmp/layers-$n.csv" || exit 1; done
/tmp/layers 5
```

With no argument the binary keeps six independent worlds in memory and rotates execution order each day on one thread. An argument from 0 through 5 isolates one stage. Each stage runs 50,000 residents, 100 districts and 120 days. The maximum batch size is 128. Every third district has zero crop yield. The others yield two. Initial food and reserve are 250 per district. Neighbor routes form a ring with alternating policies. No player input or incoming mail. Setup, rendering, AI inference, persistence and multiplayer are excluded.

### Linux measurements

Three rotated runs on a shared Xeon Platinum 8573C host with GCC 14.2 at -O2. Values are medians across runs. [Raw observations](Benchmarks/layers-linux.csv) include all performance and activity counters. Compare within this build since the routine index changed to hash lookups during development.

| Cumulative stage | CPU seconds | Elapsed seconds | p95 batch µs | p99 batch µs |
|---|---:|---:|---:|---:|
| Base | 5.071 | 5.071 | 248 | 1633 |
| Needs | 5.121 | 5.125 | 264 | 1695 |
| Economy | 4.879 | 4.880 | 232 | 1552 |
| Relationships | 5.163 | 5.174 | 277 | 1666 |
| Factions | 5.301 | 5.324 | 285 | 1639 |
| Events | 5.232 | 5.232 | 275 | 1613 |

The full simulation took 0.3% to 9.9% more CPU than its paired base. Only faction processing increased CPU over the preceding stage in every run among the final three additions. Changing decisions changes the workload. A smaller timing does not prove a feature is free. Full-stage maximum batch time reached 77 ms once. Keep work off the render thread. Measure tail latency, memory and snapshot cost again on target hardware.

All three full runs produced 1,363,898 purchased meals, 1,325,432 jobs, 4,565 gifts, 24,593 lessons, 2,000 trades and 1,486 raids. 110 reports opened and 94 closed. Frequent raids and the lack of diplomatic cooldowns are balance issues to address before exposing alerts to players.
