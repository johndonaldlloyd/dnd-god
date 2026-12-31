# Product decision record 001 · portable adventures

## Who might care

A player with twenty minutes and no available group wants to start immediately, make one consequential decision, and return later with a friend or a different facilitator. A creator wants to give someone an experience they wrote without asking them to install a development environment.

The riskiest assumption is that people value moving a game between formats enough to use the handoff twice. A second is that authors can express a meaningful consequence without programming. The JSON editor currently favors technical authors.

## Market evidence and alternatives

These are comparisons of documented capabilities, not a market census or evidence of willingness to pay.

| Reference | Existing capability | What to test here |
|---|---|---|
| [Friends & Fables](https://fables.gg/) | Player-created worlds and AI-led campaigns | Can a player change facilitators while keeping an earned outcome intact? |
| [RPG Maker MZ](https://rpgmakerweb.com/products/rpg-maker-mz) | Menu-driven events and test play | Replace raw JSON with scene cards and immediate preview. Measure time to a working fork. |
| [ink](https://github.com/inkle/ink/blob/master/README.md) | Branching narrative scripting for games | Prototype compiling a small supported subset into the same player. Compare author effort and loss of narrative features before adopting. |

Keep the small JSON runtime for the first test. If writers need loops, variables and complex dialogue, compare an ink runtime adapter against maintaining a second scripting language. Preserve the checkpoint boundary in either case. No third-party engine has been vendored.

## How to judge play

Recruit ten pairs, one writer and one player per pair, with consent. Give half the writers a blank template and half a finished story to remix. Observe without coaching. Collect counts and optional comments, never full transcripts by default.

1. Can eight players make their first choice in two minutes? Can seven explain an outcome tied to a prior decision without seeing the source?
2. Can six writers make a different ending and give someone a working copy in fifteen minutes? If syntax blocks them, prioritize a visual editor.
3. After 48 hours, ask a different facilitator to resume from the exported checkpoint. Require zero invented rewards, exposed future branches or rerolled outcomes across the ten handoffs. Separately count voluntary second sessions at seven days.
4. Ask where players felt rushed or overruled. A quiet success should stay a success. A failed rescue can leave someone safe but stranded. A favor should matter only when witnessed or communicated. For voice play, wait for explicit turn release and support pause and correction before committing.

These are proposed pilot thresholds. No results have been collected. Treat participation and emotional impact as separate questions.

## Commercial experiment

Keep local play and export free. Test a one-time $12 original anthology against a $9 monthly hosted creator workspace with collaboration and backups. Both prices are hypotheses. Start with clearly labeled interest pages after the playtest, then a small paid pilot only after rights, privacy, refund and moderation review. Defer a marketplace until creators repeatedly share complete playable worlds.

At $9 monthly and a target 70% contribution margin, variable spend must stay at or below $2.70 per subscriber. If payments, storage and support cost $1.20 combined, $1.50 remains for inference, or $0.005 per turn at 300 turns. Measure actual usage and high-volume costs before offering a plan. Keep exports available after cancellation. Never sell favorable rolls or emotional access to companions.

## Engineering boundaries

Today the static client loads a complete public adventure. Engine validates targets and gates, then replays ordered choice indexes and actual dice against the embedded pack. The log is reproducible and locally editable. It cannot protect secrets or prove fairness to another party. Browser storage is single-writer. Sharing a save reveals the full graph. The prompt is a one-way public projection.

For hosted play, keep a modular service and one transactional database until measured load warrants splitting them.

- Git versions engine, public fixtures, tests and reviewed schemas. Drive can hold drafts and optional exports. Private runs live in tenant-scoped storage. No merging live game state through Git.
- Freeze a pack revision per run. Replace array offsets with stable scene IDs in v2. Migrate a copy of each v1 save, replay both, compare public outcomes and retain the original on any mismatch.
- Accept a command with run ID, expected revision, unique request ID and player intent. Authenticate membership, return the recorded response for retries, reject stale revisions, then atomically append events and advance the revision. Test concurrent spending of the last item and recovery after a lost response.
- A narrator proposes fiction and typed effects. Rules validate each effect. Only the service rolls and commits. Store private plans separately and project only character-visible evidence to players. A model outage must leave a playable authored path. Test prompt injection, cross-account access, export redaction and backup restoration before accepting live data.
- A later map renderer consumes the same public scene and action identifiers. Start with one interactive location and compare keyboard, touch and text outcomes against identical replay fixtures.

## Parallel work queue

| Owner | First change | Acceptance |
|---|---|---|
| Authoring | Scene cards with destination picker | A novice creates and previews two endings without JSON |
| Engine | Stable IDs and migration fixtures | All v1 demo routes replay with identical flags and rolls |
| Narrative | Write a second setting with no ferry motifs | A player can resolve the problem without a check and see a later callback |
| Evaluation | Compare two facilitators on identical checkpoints | Score agency, knowledge boundaries and continuity blind to provider |
| Platform | Simulate retries against a local transactional store | Two concurrent commands cannot both spend the same resource |

Begin authoring and evaluation independently. Coordinate schema changes with engine before changing the editor. Hold hosted deployment until the portability test and isolation checks pass.
