# Reviewed first category stock and existing inventory distribution

116 explicit current-patch10 items are selected in category-catalog.json and
category-stock.csv. category-evidence.json records native prototypes and matching
vendor/vendor-template/loot/reference rows. This is availability evidence, not a
claim about unconditional drop rates or market prices. GM/unobtainable/quest,
bound-on-pickup, unique and disallowed flags are excluded. Random-property gear
uses native generation. Initial category markups are explicitly configured,
subject to vendor-net floor and bounded demand feedback.

Selected stock:56 green/blue BOE weapons/armor (24/32),2 containers,21 trade goods
(including2 reagents),8 ammo types,16 recipes,3 quivers,10 consumables. Each category
is interleaved at the beginning of the live supply CSV so categories and pools
receive initial stock fairly under the global cap. Configured group targets are
small (equipment/bags/quivers/recipes2, ammo6, other goods5), shared across sellers.
The25 TAQ entries retain80/40. Existing other material parameters are retained.

Set MaterialSupply.CatalogFile to the explicit JSON and CatalogStateFile to an
initialized writable {"usage":[]} file. CSV/catalog limits512 support this stock;
these do not change the global maintenance budget50. No database DDL is used.

Optional MaterialSupply.RedistributeLegacy=true moves only unbid/unexpired seller43
stock to validated residents, at most25 listings per cycle, sharing the50-operation
budget with creation. One peritem/pool percycle spreads ordinary goods first.
Auction/instance IDs, item attributes, prices, deposits and expiry remain intact.
Listings with bids are never moved. This corrects the earlier new-stock-only scope.

The live auction table is MyISAM, item instances InnoDB: transaction failure is
not proof of rollback. A same-directory atomic pending journal is saved BEFORE SQL,
DB ownership and immutable fields are read back before exposing memory changes.
If a transaction/readback fails, independently restore original owners and verify;
unresolved journal halts supply and is retained. Startup recovery runs before
LoadAuctionItems/LoadAuctions and before sessions. Unexpected bids/field changes
block automatic recovery and startup for manual inspection rather than rewriting
bids. Recovery is enabled for pending journals even if new migration is disabled.
RedistributionAuditFile must be in the service writable run directory; preserve it
and its .pending.json sidecar through rollback. Never delete an unresolved journal.

Tests cover native categories, reviewed JSON evidence, migration qualification,
immutable fields, recovery recognition and budget boundaries. Live verification
must additionally assert all requested classes in all three pools and compare
before/after migration snapshots. A successful build does not prove these checks.
