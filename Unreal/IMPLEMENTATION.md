# From campaign selection to the first playable act

## Target experience

Launch into a safe choice between an existing story and a new one. In a new campaign, choose the stakes, examine three to five worlds, create a hero and crew in the selected landscape, then make a consequential decision. A guest can take a seat, leave and return. A player can share the starting premise separately from the private record of what happened.

The [visual identity](VISUAL-IDENTITY.md) governs the experience. Use [the executable playtest](CREATOR.md) to establish current behavior. The early technical target is a Windows UE 5.6 development build using local assets and local saves. No paid service is required.

## Current slice

| Component | Implemented in source | Still required |
|---|---|---|
| Startup | Continue, slot browsing, new campaign, difficulty, three curated pitches | Full calibration, original pitch generation, sequel and import |
| Presentation | Canvas HUD, illustrated landscape and ancestry atlases, local art override, portrait close-up, direct step navigation | In-engine verification, custom type, illustrated choice cards, animated 3D preview |
| Character | Presets, editable name, lineage, history, class, banner color, starting bonuses | Modular meshes, detailed face and horn controls, feats, skill picker, planned multiclass path |
| Handoff | Host validates choices, saves a new record, releases players into the village | Distinct playable maps, chosen 3D hero, resolved party selection and first quest |
| Rules | Three distinct opening board modifiers, enemy health settings, party bonuses, replay | Full setting rules, deeper campaigns and a shared world clock |
| Persistence | Nine campaign slots, legacy encounter continue, verified temporary saves | Full world snapshots, crash recovery and complete campaign migration |
| Multiplayer | Server-led launch, two ordered seats and board commands | User identities, permissions, co-op character profiles, transport tests and reconnect under packet loss |

## Delivery order and acceptance gates

### 1. Establish the desktop baseline

Engine owner runs BuildCheck.cmd, then Selected Viewport, standalone and a listen server with two clients. Capture build output, GPU model, load time, memory and input latency. Test fresh, occupied, corrupt, truncated and externally changed saves in a disposable Saved directory. Verify a failed write leaves the original intact. Confirm saving one campaign never mutates another. Confirm valley waterworks remain separate. Attach results before calling the UI playable on Windows.

### 2. Ship the creator shell

UI owner ports the tested Draft actions into UMG/CommonUI widgets. Keep state out of widgets. Share the same action path for keyboard, controller and mouse. Bind the visual tokens to a style asset. Add separate focus and selection states, text scaling, localization keys, high contrast, reduced motion and safe areas. Replace list placeholders with authored background vignettes and illustrated class cards. Test 1280x720, 1920x1080, ultrawide, 150% type, long names and controller-only completion. A player can change worlds and see conflicts before losing incompatible selections.

### 3. Replace portraits with a real hero

Character and art owners define a stable appearance record for body, head, complexion, eyes, voice, hair, horns, tail, scars, overlays, clothing, dye and gear. Version each asset and store reference rights, skeleton, sockets, fit tags, LODs and fallback IDs. Stream only the selected rig and visible kit. Use a preview pawn and a spring-arm camera with framing bounds including horns. Use the identical record in creator, village, inventory, dialogue and remote client. Check clipping on extreme proportions with idle, sprint, strike and death poses. Run automated asset validation before packaging. Never send private source images to other players by default.

### 4. Build the world and rules catalog

Content owner creates versioned data assets for world ID, pitch, soft references to landscape and opening level, world constraints, starting clock, factions, base progression, origin options and encounter seed. Rules owner separates availability, costs and effects from display labels. Expose difficulty, dice visibility, content boundaries, reputation, pace, social and strategic loops. Accept defaults in one action. Add a deterministic local pitch pool before optional asynchronous generation. Pin, regenerate, import or fork without modifying a save. Validate IDs and allowlisted references, reject unknown mechanics and surface errors before committing. Test that a shareable preset excludes identities, private notes, hidden plans and save history.

### 5. Turn the review into a party and a first scene

Narrative owner gives each world an advisor, one or two complementary allies, an upgradable base and a visible deadline. Let players swap allies or delegate selection. Show current equipment separately from future abilities. On confirmation initialize the party and opening state once, preload the map and transfer camera control. Give one immediate choice with visible stakes. Bind the outcome to the district, a witness and a persistent relationship. Acceptance requires an avoidable fight, a costly victory, a peaceful alternative and a legitimate defeat that survive loading. No advancing clocks while browsing or paused.

### 6. Persist a living world

Simulation owner unifies the encounter, valley, party and district timelines behind a single authoritative campaign ID. Commit typed events with sequence numbers, versioned rules and deterministic seeds. Save periodic snapshots plus an event tail, maintain a last-known-good generation and verify migrations against frozen SW1 and SW2 fixtures. Use a local transactional store once multiple entities require atomic writes. Measure 50,000 residents with long rests, courier bursts, districts sleeping and waking, and crash recovery during writes. Worker publishes completed deltas only. World simulation, disk work and content loading must be profiled separately from frame time.

### 7. Stabilize cooperative play and release

Network owner replaces join-order seats with authorized identities and explicit host transfer. Bind each command to campaign, participant and expected revision. Restore guest characters at home level after level sync. Deduplicate rewards and protect shared inventory across retries. Test host exit, stale RPCs, two guests contesting a seat, disconnection during confirmation, and joining mid-fight. Add relevance filtering before increasing party counts. Exercise two live clients first. Scale tests to concurrent worlds only after measuring one session. No inference from resident counts to supported user counts.

### 8. Release gates

- Every PR must pass the portable tests, legacy replay checks and asset checks. Keep unrelated saves and private fixtures out of source control.
- Repeat the nine-stage benchmark on a fixed machine. Track median and p99, max work per batch, resident memory, save duration and snapshot sizes. Profile the packaged client separately using Unreal Insights. Establish budgets from measured hardware before enforcing them.
- Run cooked build, gamepad and accessibility smoke tests. Verify no missing staged textures or development-only paths. Test airplane mode, low disk space and interrupted writes.
- Confirm asset provenance, accessibility review and content boundaries before external distribution. Expand to a second complete world only after the first can be started, played, saved and resumed reliably.

## Team boundaries

CampaignDraft owns user choices. Origin and ExpeditionLog own validation and replay. CrossingHost and CampaignSlots own authority and save handoff. CreatorMenu owns presentation. World content must be data-only. Changes to replay semantics require a new format version, migration tests and review across these boundaries. Keep the previous readable format during rollout.
