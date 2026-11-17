# Optional finished-goods catalog

`MaterialSupply.CatalogFile` defaults to empty (disabled). To enable, copy
`supply-catalog.example.json` and `supply-catalog-state.example.json` to writable
operator-controlled locations. Set `MaterialSupply.CatalogStateFile` to the latter.
A missing or malformed state fails closed: do not delete state to reset quotas.
Both paths must be writable by the world service as applicable; updates use a
same-directory temporary file and rename. Run one world process per state file.

Each allowlist entry has `item`, `kind`, `max_groups`, and (for `rare_boe`)
`cooldown_seconds` and `daily_limit`. Kinds are `consumable`, `equipment`,
`rare_boe`. Limits are 20 groups for consumables, two for equipment, one or two
for rare BOEs. Rare daily limits are one or two creations per model globally
across auction pools, with a required cooldown of 1..604800 seconds. Days are UTC.
Cooldown starts when the batch is reserved. At most the daily quota can be
created in a batch. A failed SQL transaction can consume a reservation; it never
creates additional allowance. Existing listings are not removed.

The CSV still supplies stack size, target and base whole-stack copper price.
It is also the explicit selection of which reviewed catalog entries are stocked.
For example, an operator-reviewed rare entry has this schema (replace ITEM_ID
and choose values based on an actual item review):

    {"item": ITEM_ID, "kind": "rare_boe", "max_groups": 1,
     "cooldown_seconds": 86400, "daily_limit": 1}

Equipment must be BOE armor or weapons, green/blue or purple for rare entries,
stack one, with a real equipment slot. Native random-property generation is
applied; failure to generate required properties aborts the batch. Quest starters,
unique items, unavailable/current-patch-missing prototypes, conjured/deprecated
items, and binding-on-pickup/quest items cannot pass. The operator must additionally
review the allowlist for GM/test-only items and actual acquisition routes; no
catalog item or fictional drop probability is supplied automatically. This is
system item creation, not seller gathering or crafting.
