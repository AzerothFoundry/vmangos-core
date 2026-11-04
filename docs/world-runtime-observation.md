# Read-only World actor observation

Run `python3 tools/world-runtime/world_actor_diagnostic.py --guid 93` on the server. Without `--guid` it reports every registered actor. Optional `--observer MAP X Y Z` computes center distance only. It does not connect to SOAP, SQL or a game account, does not rewrite source/configuration/status, and does not provision actors. Files may be copied for offline review with `--status` and `--profiles`.

The existing native status writer now reports actual talent IDs/ranks/spell IDs, selected native core abilities, free/spent points, bag GUIDs/free slots, rations, ammo, pet and wallet. A snapshot predating this build has missing fields, so identity/51-point checks cannot be considered verified from it. Snapshot age is always included. The sixty-level skill sample is not a complete ownership audit or proof that a talent is used well.

Validate three separate facts: (1) dedicated actor identity/real in-world status, (2) an authorized disposable observer actually receives current create/update packets for its GUID at the expected gate, (3) the client renders the model in a visible line of sight. WHO and snapshot proximity prove neither (2) nor (3). The tool deliberately reports visible_to_observer as null. Any observer must use its own disposable credentials and must not log in to Root or PLAYER. Passive observation must not issue attacks, duels, teleport players, change GM flags or modify bot resources.

Existing Ironforge anchor (-5089.28,-782.95,495.279) is a historical NPC position, not independently established as the intended main-gate duel ground. Orgrimmar (1352.45,-4395.70,29.2713) also needs actual terrain, path and observer validation. New camp/arena coordinates must be validated in native terrain/navigation and with the observer before changing profiles. This document does not certify new coordinates or a visible populated scene.

The first replenishment choice is native vendor purchasing with the actor own money. There is no new GM bulk-ration privilege. Missing stock, funds, space or routes remain observable failures and must be resolved without replacing dedicated identities.
