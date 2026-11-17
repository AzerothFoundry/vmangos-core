# Validation receipt

2026-11-17. Implementation commit: 94286c5.

- macOS C++14 -Wall -Wextra -Werror: four standalone tests PASS.
- Linux (192.168.3.15) same four tests PASS.
- Isolated Linux Release mangosd full build PASS; final log:
  /workspace/vmangos-builds/ah-restock-final-build.log.
- All 15 changed build/config source files compared byte hashes against the local
  implementation commit and matched after the final build.
- Binary: /workspace/vmangos-builds/ah-restock-pricing/src/mangosd/mangosd
- SHA256: 405818b9f1ed8ffe2771fa2293f2e8c5d947ba708100e3def7839751c387c323
- Independent reviews covered supply/pricing integration, JSON parsing, and docs.
  Fixed early sale counting, removed-auction exposure, fractional weighted samples,
  malformed numbers wrapping quotas, invalid dynamic price blocking stock, and
  established every startup refill latch before applying the creation budget.

No production binary/config/database was changed; no world restart. Live buyout,
mail retrieval, in-service restart recovery and long-running EWMA behavior were
not exercised. Extended goods require an explicit reviewed catalog (example empty).
The Agent procurement owner has not been identified; 60second task retries are
not implemented by this server change. See IMPLEMENTATION.md for integration limits.

## Default-on pricing and vendor safety follow-up

- Pricing now defaults enabled when MaterialSupply is enabled, with explicit JSON
  enabled:false opt-out. Missing config uses defaults; unreadable/corrupt config
  or state fails closed to static pricing plus the mandatory vendor floor.
- Configurable percentage AND copper per-unit step caps, tested tiny copper and
  nondivisible stack prices (201c/20 remains a201c baseline,10% step to221c).
- Mandatory native-tax-adjusted vendor floor for both bid and buyout, independent
  of pricing opt-out; actual nonrefundable fees configurable, supply deposit0.
- Five standalone tests PASS on macOS and Linux, including exact tax rounding,
  fees, impossible floors and integer overflow. Independent review PASS.
- Final Linux Release mangosd build PASS:
  /workspace/vmangos-builds/ah-pricing-defaults-build.log
- Ten changed source/config/test files hash-compared with the final build tree.
- Binary SHA256 d23d0b52600a4180381de2abcf27929ed5aa31ac4220cbf79479392a41f18e9e.
- Not deployed; no live purchases or world restart were performed.

## Production deployment and resident sellers

2026-11-17 UTC: deployed default-on pricing/safe floor, followed by the resident
seller pool. Final source merge832c734, running binary SHA256
f4208e84562d53cf847a5f21fbe171bd23bf131f992cd77da0a023d7d0b58a4d.
Six standalone tests passed on macOS/Linux, full Release mangosd build passed,
and seven changed resident build/config/test files matched the build tree.

Twelve residents were created through native character creation on two ordinary
accounts (six each, no elevated permissions). Legacy seller43 stock remains
counted; new stock distributes among the12 residents. Existing auctions retain
owners and prices. Per-item/house inventory thresholds remain aggregate80/40.

Two observed post-restart maintenance batches added100 listings total; all12
resident sellers had stock (7..10 listings each at this observation). SQL checks
using conservative maximum vendor prices across patch variants found0 unsafe
new listings after faction/neutral taxes. Service active, NRestarts0, login3724,
world8085 and local SOAP7878 reachable; runtime binary hash matched installed
artifact. See resident-live-observation.json and resident-deployment.json.

Deployment artifacts, old binary/config/state backups, tested binary, source
bundle and build logs are in:
/workspace/vmangos/delivery/ah-residents-20261117T173357Z.
Earlier single-seller deployment backup:
/workspace/vmangos/delivery/ah-pricing-20261117T172426Z.

No live purchase was injected; actual purchase reconciliation and a full30minute
pricing window remain outside this observation. First-fill queue was still4760
listings at the recorded observation and continues under the global budget.
This is not a claim that the full target inventory is already reached.

## Category supply and legacy redistribution preparation

2026-11-17 UTC: first reviewed116 category items + existing92 rows,208 total.
MacOS/Linux eight standalone regressions PASS; full isolated Linux Release
mangosd build PASS. Eleven changed source/config/test files hash-matched final
build inputs. Binary SHA256:
bb732b899e4d058e18421df510c4aefbb4a495bb14d62b846c00736be0210492.
Log: /workspace/vmangos-builds/ah-category-final-build.log.
Prepared backup/config/catalog/CSV:
/workspace/vmangos/delivery/ah-category-20261117T194406Z.

Prepared, not activated: real players Root and 小爱汐 were online during the
restart-window check. Existing service binary remainsf4208e84... . No live category
availability or ownership migration is claimed until activation and readback.
The unrelated feat/av-team-strategy dirty checkout was left unchanged; all work
used isolated AH worktrees and the AH integration branch.

Compilation caught and corrected an ambiguous ObjectGuid(HighGuid,int) recovery
call (explicit uint32 now); final build/test/hash checks above are after correction.
The recovery journal protects process-crash/restart scenarios; close+rename is
not a claim of power-loss fsync guarantees. Catalog source relations are not
unconditional drop rates or a fully resolved reference-chain availability proof.

## Activated category supply and legacy redistribution

User authorized restart with actual players online. Source20454ba was activated,
and all requested classes appeared in all three pools. Live observation caught
legacy migration skipping native auction items whose RAM owner is intentionally
empty after LoadAuctionItems. Fixed217c308, mergedb754c8a; new regression pins
that native loader convention while persisted owner43 guards remain mandatory.
Eight C++ regressions plus the native-loader Python check pass on macOS/Linux;
full Release build after the fix PASS. Final binary SHA256:
35dcf9178294c6e7f154bb8eb5c425bf8986d5b3f7b1eade5ce028af1926a4e0.

Final runtime readback: all requested classes stocked in houses2,6,7, no vendor-net
violations;25 original listings moved and all25 verified original IDs, quantities,
prices, deposits and expiry intact, with matching auction/instance new owners.
No unresolved journal, service active/NRestarts0. See category-live-observation.json
and category-deployment.json. This confirms category availability and a bounded
migration batch, not that every116-item target or all legacy inventory is complete.

Backup/source bundles/tested binaries/build logs:
/workspace/vmangos/delivery/ah-category-20261117T194406Z.
Source-only and process-crash test coverage is separate from these live DB checks.
