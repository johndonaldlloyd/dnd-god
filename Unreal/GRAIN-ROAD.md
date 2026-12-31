# The Grain Road

## Play the decision

From Unreal/ run the portable scene with a C++17 compiler.

```sh
g++ -std=c++17 -Wall -Wextra -Werror Examples/GrainRoad.cpp -o /tmp/grain
/tmp/grain
```

Choose 1 through 4. Each launch starts fresh. The scene uses an authored promise and a family connection. The simulation supplies the shortage, warning, inventory transfers and raid outcome. The scene records a witness reaction. There is no save or UE presentation yet.

## Proposed first Unreal playtest

**Start close.** Walk beside Miri through an old mill at dusk. No quest banner. Across the sluice a wagon rolls silently over cobbles. Inspect it to see torn cloth wrapped around the wheels. Miri recognizes the driver as her brother. Give her a beat to decide whether to say his name.

**Pull back on demand.** One input raises the camera above the crossing. Keep the same selection, facing and clock. Highlight only what a party member has seen. A scout can reveal the far bank, a guard can seal the gate, and a speaker can approach the driver. Let players walk directly or issue party movement orders from above.

**Give time a clear price.** Conversation, inspection, inventory and planning spend no campaign time. Show the next consequence before travel or resting. At dawn the council acts. If either side starts a fight, use turn-based initiative around the contested crossing. An ally outside the encounter can join at the next initiative boundary. Avoid advancing a full campaign day per combat round.

**Leave a trace.** Relief and theft can leave identical inventories. On a peaceful return Miri should introduce the party to her brother. After theft she should recognize the same wagon and hesitate to wave it through. Drive the difference from recorded witness knowledge. Those return scenes are proposed content.

**Keep co-op legible.** A guest can scout while the host bargains. Both see proposed costs and can signal intent. The authorized leader commits shared supplies or a time skip once. A disconnect returns the guest's assignment to the party. Keep nearby tactical decisions local to the encounter.

## Compare alternatives in one map

| Variant | What to learn | Likely tradeoff |
|---|---|---|
| Elevated party camera throughout | Can players read sightlines and command the crossing quickly? | Harder to read a glance or recognize a familiar face |
| Close exploration with tactical pullback | Do players notice both the family connection and the exposed route? | Camera transitions and controller targeting require tuning |
| Commander view with delegated patrols | Does the player care about the outcome while managing another front? | Risks turning Miri into a resource icon |

Start with the hybrid. Test all three with the same geometry and stakes. Record time to first deliberate action, mistaken commitments, whether players can explain the shortage, whether they recall Miri's connection and whether they discover a peaceful resolution without hints. Test solo and with a guest. Keep the commander view optional.

## Before expanding

Test a single bridge, two stores, one patrol and one family. Let a player intervene without opening a menu by escorting a cart, bargaining at the mill, or walking Miri to the watch post. Replay the same seed with different choices. Verify identical inventory arithmetic, separate witness outcomes and no duplicate transfers on reconnect. These are acceptance criteria for a future in-editor build.
