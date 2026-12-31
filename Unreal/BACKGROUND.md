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
