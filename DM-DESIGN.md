# How a decision earns the player's trust

## Play the reference encounter

Open index.html, then Story studio → The Last Bell → Start new run. Save an existing journey before replacing it. Compare the climb, the mechanism and the beaching. Try the next watch after both bell routes. At standard difficulty, 12 + 2 meets 14. Eleven or lower means death. These are original one-roll rules. Other rulesets may require incapacitation, rescue windows or death saves before death becomes final.

## What runs now

The browser validates the authored scene graph before play. Death is opt-in content. A fatal route has a stated consequence, a target, an unconditional alternative and a confirmation before rolling. Cancel leaves state unchanged. Only failed checks can reach a terminal death scene in this sample format. No death is inferred from text. Avoid authoring coercive choices disguised as safe options.

Replay resolves recorded inputs, then reviews alternative descriptions of that same result before displaying or exporting it. A variant requires its named fact. The first eligible variant wins, with base text as fallback. Use witness-specific facts for knowledge boundaries. A flag is evidence supplied by an author, not proof that arbitrary prose respects lore. Engine.replay(save).decisions records selected basis, choice, roll, result, consequence and candidate counts. Rejected text stays out of the handoff. The pack itself is public. The original story and v1 format remain intact. A fresh run can start after death. Local saves are editable.

## Next stage for live facilitation

1. Freeze the party revision, declared intent, observed facts by participant, established threats, resources, active rules and pending reactions. Keep secrets server-side. Let voice players finish, pause or correct a declaration before commitment.
2. Before a response, compare at least two materially different rulings when ambiguity matters. Include a quiet resolution or a clarifying question when appropriate. Check what each NPC could know, what players actually chose, whether clever preparation removed risk and what an immediate or delayed cost would be. Reject invented motives, forced emotions, hidden lethal escalations and retroactive obstacles. If no candidate survives, ask for clarification without advancing time.
3. Rank legal options by player intent, clarity, restraint, pacing and room for the other players. Never score survival or spectacle as inherently better. Give grief and triumph space. Avoid a new complication solely to fill silence. Show foreseeable stakes without leaking private facts.
4. The authoritative game server accepts a decision once at its expected revision. Resolve the rules once, including legitimate reactions and revivals. A narrator cannot override a death, save a favorite, kill for drama or award loot. If narration fails validation, present a plain account of the committed result. Separate guest character consequences from home saves under an explicit campaign agreement before joining.
5. Review outcomes separately. With permission, retain a minimal de-identified case containing visible facts, alternatives, ruling basis and later consequences. Gather optional feedback about fairness, pressure and agency. Do blind comparisons on held-out campaigns, including better alternatives to the original example. Keep a change only if it improves play without regressions in knowledge boundaries or rules. No automatic training on private sessions.

## Integration sequence

- Connect one village encounter to the same rules through a versioned contract. Compare identical input traces across browser and UE before expanding. Compile with Unreal/BuildCheck.cmd and verify the two villages on a GPU. The current standalone C++ tests do not prove network replication.
- Make the village a persistent simulation. A delayed shipment depletes stock, changes prices and gives a faction a reason to act. A witnessed rescue may change a later offer. Compare an unobserved rescue and a world where the party walks away. Persist events, seed and content versions. Pause by default when empty until the owner opts into bounded catch-up.
- Use local state first. Add transactional storage and authenticated session authority for network play. Preserve solo access to rewards, guest level sync, world-specific loot, and reconnect safety. Test two clients contending for a unique item, stale commands, host exit and a late join after a death.
- Reuse approved modular assets by ID and pin each recurring character's appearance per world and time. Keep private inputs isolated. Check manifests per change, then test actual rigs, clipping, animation and performance in Unreal. Measure time to first frame, generation cost and reuse separately from player enjoyment. Cloud deployment waits for measured demand.
