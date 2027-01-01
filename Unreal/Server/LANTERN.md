# Lantern routes

Start an unfinished chapter. At the ferry house listen to Iona and promise to find her brother if you want a companion. In Pack equip a weapon or the buckler. Tap Outskirts on the district map. Movement reveals a radius of two tiles. Survey maps the whole floor. Previously explored tiles stay dim beyond your lantern. Progress is shared by both players.

Walk to the marked building, go inside, find the supplies and take the tonic. A stair opens beneath them. The pump gallery and drowned court each have a generated layout per world and site. Go to the marker to challenge each keeper. The watchman drops a key and tonic. The regent drops two tonics and unlocks the River fang in Pack. Defeated keepers stay defeated on the current timeline. Returning to the yard with the supplies brings a hunter. Wait or move to draw it closer. Slip away when cornered for a quiet exit.

## Combat

- Movement is one orthogonal step per round. Hover the board or read the step buttons below it for damage. ▲ adds two attack on high ground. ◈ reduces incoming damage by two in cover.
- Fire resolves first. A kill cancels retaliation. Every third return shot deals two extra damage. The regent deals another two if starting the exchange at eight HP or less. Zero HP ends the chapter. Retreat preserves wounds and resets the enemy.
- Iona can shield the lead or flank the foe. One order is allowed per round across both seats. The formation persists. The lead decides when to fire, step or retreat. Change gear and drink tonics outside combat.
- These are browser expedition rules. The native frontier and collector encounter use their own combat rules.

## Verification

From Unreal/Server with a compiled engine and dependencies, run python -m unittest against disposable SQLite and again with TEST_DATABASE_URL set to a disposable PostgreSQL database. Run python load.py against the disposable database. With a fresh loopback server and Playwright, run python expedition_check.py for two clients from the quay to the regent and back. This creates test accounts and worlds. Use phone_check.py and chapel_check.py for the existing routes.

Schema 1 saves require no migration. Unmapped legacy floors remain visible until movement. Trails keep the current layout and position. Keys, discoveries, rewards and formations are optional chapter fields restored by the ordinary checkpoint flow.

With PostgreSQL and the local engine available, VAULT_LOAD=1 python load.py runs the full vault journey in 100 paired worlds. It checks guest orders, WebSocket versions, and the final equipped reward. The default load.py still exercises the original road journey.

## Training and the forge

Open Pack on an active expedition. Each 100 XP grants one point up to level five. Each class has two talents and the first unlocks the second. Your starting class holds one of the two class slots. The first talent bought elsewhere selects your other class. This advancement belongs to the expedition hero and is separate from the native frontier level and guest passport.

Iona, proof, ledger and sluice gate milestones each grant 50 XP. Unique caches, hunters, watchmen and fulfilled requests grant 100 each. Each regent grants 200. Earlier checkpoints receive credit from their stored milestones. No grinding or manual conversion is required.

Temper the reed knife in Pack, then select a permanent offensive or defensive finish. Cache and hunter victories each supply one shard, watchmen two and regents three. A weapon must be equipped for its bonuses to apply.

## Roads and requests

Open Roads to choose a direct road or an optional generated crossing. Explore Copperwood, Salt fen and Ash ridge with the same map controls as the yards. Gather at the marked exit before continuing. The edge grants one resource per timeline, including reverse travel. Only crossing spends the ordinary road cost. Turning back stays at the departure town.

Use Talk or the resident marker to accept a local request. Residents consider danger, trust, shortages and past victories. Return to the original town to report success. One request can be held at a time and each settlement pays once. A medicine delivery consumes one tonic. Favors and their trust bonus follow chapter checkpoints.

Combat now warns of marked tiles, retreats and supporting archers. Moving off a marked tile avoids its extra damage. Drive off a reinforcement to remove its crossfire, or finish the leader. Kill shots still cancel the reply.

## Paired stress route

With a disposable PostgreSQL TEST_DATABASE_URL, run WILD_LOAD=1 python load.py from Unreal/Server. It extends the vault run through a resident request, multiclass training, forging and a wilderness crossing. It checks each WebSocket version and guest read, then verifies the destination, equipment, training and favor. Use python expedition_check.py for a two-client browser walkthrough against a disposable local server.
