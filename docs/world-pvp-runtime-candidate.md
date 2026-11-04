# World runtime candidate

This branch is a source candidate, not a rollout receipt. Existing live actors are preserved. No schema, live configuration, account creation, restart or actor mutation was performed by the source writer.

## Observed before implementation

A fresh native status snapshot showed 20 registered, 19 online: four leveling and fifteen level60, including eight duel states, six city states and one dead city actor. This does not prove those actors are visible at the expected city gate. WB66 had a repeated unreachable camp/hearth loop; WB93 was a ghost with an unreachable corpse approach. WB98 was offline; a stale city_roaming last_error is not proof of an initialization failure. A later live abort was reported by the coordinator; it invalidates any assertion that this population rollout has passed health checks.

## Candidate behavior

- World movement measures physical progress, retries stalled goals, follows a partial route endpoint only after a complete native route to that endpoint is found, and rejects gray-XP or already tagged pull targets. Services and camp path searches are bounded and throttled.
- A ghost unable to reach its corpse for two minutes may walk to an actually interactable spirit healer and use the normal native service. The normal durability/resurrection penalties are retained.
- Explicit city_healer actors may heal only visible friendly injured players outside combat, duel and FFA, while those players are standing and not casting. They share the level60 cap.
- Practice actors consume owned 8952/8766 items with native item use. When fewer than three remain, they seek a friendly native vendor selling the missing item and buy up to twenty with their existing money. No automatic money refill or restoration aura is created. Money, stock, inventory space and native route failures remain real limitations.
- Pending duel preparation has an eight-second bounded native buff/pet preparation budget, followed by owned food/water recovery. Countdown stops those restoration auras. The human challenger need not have maximum health or mana. Requests still expire normally.
- Idle preset migration verifies dedicated identity, class, level and gear role, then uses native talent reset and owned gear recovery, checks actual 51 spent and zero free points, synchronously saves and records its checkpoint. Partial failures retain identity and stock. Native ResetTalents does not remove every old non-talent class/racial spell; existing racial ownership requires separate auditing.
- World-only duel combat gives the shared PvP policy first chance, then throttled native BM, Soul Link, PoM/Pyro or warrior charge/bloodrage opportunities. It does not invent rage or reset cooldowns. Demonic Sacrifice is masked for fixed practice actors. These are compatibility safeguards, not proof of optimal combat.

## Deployment and validation boundaries

The eighteen-build catalog has independent static auditing; its gear compatibility remains to be audited. Load the new existing-table data, refresh native caches and verify isolated actors before atomically publishing profiles. An invalid profile reload retains the original failure behavior, so ordering matters.

Initial stock may be supplied by an explicitly audited dedicated-WB provisioning step. The candidate does not silently mint those items. Test vendor purchases, final-item recovery, lack of money/space, interrupted casts, pending/countdown/active duel transitions, failed migrations, ghost service penalties and actual path progress with isolated native actors. Full build and native gameplay validation are required after object compilation and pure policy tests.

The requested target remains forty legal race/class pairs across six leveling bands (240 slots) plus a level60 online cap of fifty, with a larger rotating PvP pool. Expand through small cohorts and preserve failed identities and missing slots. This source commit does not itself provision that population. Gate anchors, real scene visibility, exact gear variants, poison/totem preparation, long-term performance and rollout acceptance are still outstanding; WHO visibility alone is insufficient.
