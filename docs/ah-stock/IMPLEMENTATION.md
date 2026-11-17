# Auction stock and bounded pricing

Implementation of the approved AH补货与动态定价方案, without database schema changes.

## Enable and operate

The distributed world configuration documents all MaterialSupply keys. Copy the CSV
example to the selected ConfigFile. Legacy four-column rows remain supported; the
optional fifth field is low_water. Only the 25 explicit war-effort IDs allow 80
groups; the supplied example sets these to 80/40 and preserves other material rows.
Prices in this CSV remain whole-stack copper. Pricing keeps the exact whole-stack baseline, applies its multiplier once, and
rounds only the final copper amount. Absolute per-unit caps are multiplied by
stack size once; this avoids amplifying nondivisible legacy baselines.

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

Pricing defaults on whenever MaterialSupply is enabled, including when the pricing
JSON is missing. Set enabled=false in that JSON to disable dynamic adjustments.
Choose explicit price bounds and classify external Agent GUIDs. Internal
bots are identified natively; external Agents require agent_guids configuration.
The default Agent weight is zero; system seller purchases count zero demand.
Reevaluation happens with supply maintenance, and price changes at most once per
30minutes. Each change obeys BOTH a percentage cap and an absolute copper cap per
unit, taking the smaller delta. Defaults are max_increase_percent=0.10,
max_decrease_percent=0.05, max_increase_copper_per_unit=10000 (1gold), and
max_decrease_copper_per_unit=5000 (50silver). These are initial configurable values.
Epic items with insufficient samples hold their current multiplier (initially1),
avoiding an unbounded reset. Existing listings are never repriced.

Observed native sales remain pending until the original item is found in the
buyer's mail/inventory and the auction is absent. Deletion alone is insufficient.
A buyer consuming/deleting the item before verification can conservatively cause a
missed sample. Pending events and pricing state survive restart. Demand state is
saved before JSONL audit output: a process crash may omit an audit line but must
not replay counted demand. State/config errors disable dynamic pricing and retain
valid static supply prices, still subject to the mandatory vendor safety floor. No external database is introduced.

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

## Mandatory vendor safety floor

For each pool, both starting bid and buyout must satisfy:

    listing_price - native_auction_cut(listing_price) >= SellPrice * stack + nonrefundable_cost

The cut uses the server's actual rate and native integer rounding. Successful
auction deposits are refunded and must not be charged twice; system stock has
zero deposit. MaterialSupply.NonRefundableCostCopperPerListing defaults to0 and
represents actual additional nonrefundable costs, not fictional fees. The safety
floor takes precedence over dynamic multiplier bounds and remains active when
dynamic pricing is disabled. If no safe price fits the100000000-copper listing
limit, that item is skipped with refill intent retained. Other items continue.

A configuration or state read/write error remains fail-closed for dynamic
adjustments; default-enabled does not mean accepting corrupt state.
