# Auction stock and bounded pricing

Implementation of the approved AH补货与动态定价方案, without database schema changes.

## Enable and operate

The distributed world configuration documents all MaterialSupply keys. Copy the CSV
example to the selected ConfigFile. Legacy four-column rows remain supported; the
optional fifth field is low_water. Only the 25 explicit war-effort IDs allow 80
groups; the supplied example sets these to 80/40 and preserves other material rows.
Prices in this CSV remain whole-stack copper. Pricing converts to a rounded-up
unit price, applies the multiplier, then multiplies by stack size exactly once.

Use an ordinary dedicated seller, never Root or a service account. State paths
must be independent writable files, one world process per file. Never delete rare
quota state to reset limits. Supply remains off until explicitly configured.

Every startup rebuilds refill intent for configured items below target, including
counts in the 40..79 band. During normal operation exactly40 does not start refill;
39 does, and it continues to80. Count only unexpired system-owned auctions for
stock decisions. Status JSON separately reports all-player and owned groups/units,
initial/restart queue and ongoing queue, and theoretical budget-only lower bounds
for completion. These estimates exclude purchases, expiration and rare cooldowns.
No promise of filling thousands of auctions within60seconds is made.

Optional pricing is off in material-pricing.example.json. Copy and enable it only
after choosing explicit price bounds and classifying external Agent GUIDs. Internal
bots are identified natively; external Agents require agent_guids configuration.
The default Agent weight is zero; system seller purchases count zero demand.
Reevaluation happens with supply maintenance, and price changes at most once per
30minutes, up10% or down5%, within configured bounds. Epic items with insufficient
samples retain the static baseline. Existing listings are never repriced.

Observed native sales remain pending until the original item is found in the
buyer's mail/inventory and the auction is absent. Deletion alone is insufficient.
A buyer consuming/deleting the item before verification can conservatively cause a
missed sample. Pending events and pricing state survive restart. Demand state is
saved before JSONL audit output: a process crash may omit an audit line but must
not replay counted demand. State/config errors disable dynamic pricing and retain
valid static supply prices. No external database is introduced.

See src/game/AuctionHouse/SUPPLY_CATALOG.md for explicit finished-goods and BOE
allowlists, native random properties, and global per-model rare production quotas.
The example catalog is empty: unreviewed acquisition routes and fictional drop
rates are never automatically converted into prices. System supply is item
creation, not a claim that the seller gathered or crafted it.

## Validation and remaining integration

Run tests/run_ah_policy_tests.py for C++14 hysteresis, EWMA/rate bounds and rare
quota tests. Full Linux Release compilation is additionally required for native
prototype, item generation, SQL and hook integration.

The server implementation does not add an Agent procurement client. No existing
procurement task was found in vmangos-core, realm-agent or realm-admin during this
change. The requested60second retry and uncertain-purchase reconciliation must be
integrated into the actual procurement owner once its source is identified.
Compilation and policy tests do not prove live auction purchases, restart recovery
or a production rollout. This change does not deploy or restart the world service.
