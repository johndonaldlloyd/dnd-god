# Stillwater campaign service

Play in two browser profiles on one machine. The server runs the same C++17 Draft, Run, Host and RoadView as the native campaign. No editor, hosted database, model key or cloud account is needed. This local turn-based development client does not stream Unreal.

## Start on Linux or WSL

From Unreal/Server with Python 3.12 and g++ installed

```sh
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
g++ -std=c++17 -O2 -Wall -Wextra -Werror engine.cpp -o engine
python -m unittest
python server.py
```

Open http://127.0.0.1:8787 and create an account. Save the private key in a password manager. It is the only way to sign back in. Pick Highvale, keep Sable, set forth and press 2 or tap a highlighted location. Numbered choices can change meaning in dialogue. Use the journal and the action row. In combat, use the displayed keys.

Under Party & checkpoints create an invitation. In another browser profile create a separate account and enter the invitation. It works once. The guest controls the ally in battle and can contribute Y on an accepted commission. Closing the tab preserves the seat. Leave or dismiss explicitly to return control to the simulation. The owner can restore an earlier turn as a new solo turn, clearing invitations and the guest. This preserves prior events. A checkpoint restored solo drops pending guest aid and may resolve unattended AI turns.

## Storage and protocol

SQLite WAL uses worlds.sqlite by default. Set DATABASE_URL to a dedicated PostgreSQL database URI before startup for per-world row locks and up to 12 pooled connections. The service creates its tables on startup. Use a separate, disposable TEST_DATABASE_URL for tests and load.py. They insert real rows. Never commit the database, credentials, model configuration or private saves.

POST JSON to /api with X-Stillwater set to 1. A random 24-hour HttpOnly session identifies the account. The server derives roles. A move takes id, version, nonce (32 lowercase hex characters) and action. Retry an uncertain move with the same payload. A 409 means reload and reconsider. A read with an unchanged version returns null. The browser polls every two seconds while visible. Each accepted transition appends a checksummed, schema-tagged native replay and advances the version in one transaction. Restore refuses damaged data. Keep the previous worker alongside backups when upgrading. Existing native saves and game rules are unchanged. There is no client save upload.

This is loopback-only development software. Before exposing it, add TLS termination, trusted host validation, secure cookie enforcement, account recovery, invite expiration, rate limits, migrations, tested backups and resource limits. Workers start per transition and replay from the beginning. State growth, history retention, traffic and slow sessions need profiling. No UE rendering, replication, cross-world guest progression or live narrator connection is claimed here.

## Reproduce checks

```sh
python -m unittest
python ../Narration/test_bridge.py
python load.py
g++ -std=c++17 -O2 -Wall -Wextra -Werror stress.cpp -o /tmp/stillwater-stress
/tmp/stillwater-stress
g++ -std=c++17 -O2 ../Benchmarks/Expedition.cpp -o /tmp/stillwater-bench
/tmp/stillwater-bench 31
```

The network test creates 1,000 sessions with a 128-connection client cap and 12 server work slots. The first 200 accounts occupy 100 worlds, the rest query the lobby. The separate write test verifies one observed move per pair. Burst latency includes queuing. Native stress times exclude seeding and HTTP. The ten-year census and one round of 100 battles with 10,000 troops per side are separate aggregate checks. The stage-31 campaign benchmark is the unchanged 50,000-resident control. The narrator test exercises local fixtures only.
