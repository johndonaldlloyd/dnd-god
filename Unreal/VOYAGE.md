# Adventure journal

Finish or decline the camp contract, enter the border council with U and press T. From a journal page, G returns to the menu. Press G again to return to the council. The host makes choices. The journal uses SW5 orders and counts against the 2,048-order border limit. Older builds cannot replay these new commands. Back up saves before changing builds.

| Tab | Choices and consequences |
|---|---|
| 1 Character | Spend 100 XP per level up to 20. Vanguard improves vault defense, Scout improves attack and Warden unlocks magic. Mix classes freely. Every two levels allocate an ability point. Every four levels choose a unique feat until all three are learned. |
| 2 Pack | Cycle items, equip one per slot, spend ore on a rune or gold on repairs, sell and buy back the same item. Starting gear, duel rewards, wilderness finds and keeper drops have campaign-local IDs. |
| 3 Wilds | Move between revealed sites on a separate nine-site trail map. Each step advances the regional simulation. Light beacons at 1, 5 and 9 and fast travel between them. Patrols allow paid passage, a Scout detour or retreat. |
| 4 Envoys | Meet adult envoys Senna and Oren. Meals increase trust. Courtship and marriage require mutual trust. A pact prevents attacks between signatories and costs standing with the other house. Spying reveals supply at a cost. Betrayal ends the relationship and pays once. |
| 5 Jobs | Choose scouting, vault clearance or ore delivery. Only a new vault victory counts. Return with proof and press 4 for 100 XP and five gold. Each objective pays once. Press 5 to abandon without a reward. |

The completed camp contract starts a hero with 300 XP. Declining grants 100. Earn more through the duel, army victory, vault completions, discoveries, rescues and jobs. Use F, L and R to learn and cast Mend, Ward and Flare at Warden ranks one through three. Mana refreshes when entering a vault. Each deployment consumes one durability point on equipped relics. Bonuses are snapshotted for that expedition.

## Narration

Follow [the model setup guide](REALM.md). Offline remains the default. Profiles are display aliases. Configure a real endpoint and credential before asking a provider to generate anything. Using O may send an immediate request. Mid-campaign switches preserve the quest log and relationship history. Only public summaries of the current scene are sent, including hero level, named trust, patrols, the most recent job, up to three relevant diplomatic events, and the most recent succession. Player names and raw save files stay local.

Envoys can speak newly generated lines. On the notice board a model can pitch an available objective with an original hook. The player chooses the actual contract using its displayed number. The simulation owns objectives, amounts, completion and rewards. Model text is ephemeral. This version supports three contract templates and short English dialogue. It does not execute free-form quest scripts. Replies use up to 48 requested tokens here, eight for the original line selector. Format, length, current speaker mode and availability are checked locally. A well-formed line can still contradict the story. Timeouts, stale results and invalid output leave authored text in place.

## Verification

From Unreal/ run sh test-local.sh. The compiled campaign test uses local loopback mocks. It levels a character, equips an item, helps a caravan, marries Senna, changes profiles three times, accepts a job, returns to offline play and delivers the ore. No hosted model account is needed.

Run python3 Narration/evaluate.py Narration/fixtures.jsonl for the offline scoring example. A JSONL row provides profile, case and reply. See evaluate.py for the four scenes. Use one reply per profile per case to compare protocol compliance and cue-word coverage. These checks do not measure writing quality. The included examples are synthetic.

The [incremental benchmarks](Benchmarks/voyage-linux.csv) add progression, pack handling, wilderness travel, diplomatic events and a local model reply plus save replay. Each uses 120 days with the 50k background scheduler, separate census and a foreground campaign per day. Unreal rendering, disk, model execution and networking are outside those timings. Validate Unreal keyboard routing, text fit, host and observer views and disk replay on Windows.
