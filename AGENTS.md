# Contributor guide

Build a portable solo roleplaying game. Keep this public repository free of personal campaign data, private playbooks, transcripts, credentials and player saves. Use invented fixtures only.

- Claim one issue or describe the boundary in a draft PR. Work on a short-lived branch. Coordinate before changing the format or editing another contributor's files.
- Engine owns validation, replay and outcomes. Adventure authors own story data. UI owns controls, rendering and storage. Design owns playtest criteria. Split cross-cutting changes into a contract and its consumers.
- Run node --test before proposing a merge. For UI changes verify phone and keyboard play. Include the commands, observed results, save compatibility and a playable example in the PR.
- Keep existing adventures replayable. Bump content versions when outcomes change. Add migration fixtures before changing save formats. Never silently replace incompatible saves.
- Preserve player agency. Reveal stakes before a roll, honor earned shortcuts, allow quiet victories and keep player emotions for players to describe.
