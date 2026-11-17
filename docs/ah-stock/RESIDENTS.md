# Resident seller pool

Set MaterialSupply.SellersFile to a JSON file containing seller_guids (1..64
existing characters). Every seller and the legacy SellerGuid anchor must belong
to an ordinary player account. Invalid/deleted/duplicate/privileged/protected
identities fail the whole pool closed. Empty config path preserves single seller.

The active pool shares one stock target per item/house. The legacy anchor remains
in inventory accounting for existing listings, even when it is not in the active
pool. Do not remove the anchor or delete its auctions during migration. Original
refill keys remain stable. New listings rotate among active residents; existing
auctions preserve their owners and prices. Dynamic exposure and sales cover all
owned sellers; mutual purchases are excluded automatically. No schema changes.

Initial roster: six English names (Aldren, Brenna, Corvin, Elowen, Marrek, Thalia)
and six Chinese names (艾琳娜, 布兰德, 塞琳娜, 达林, 米瑞尔, 洛温).
These are fictional resident names, not a claim of real human player activity.
Characters are created through the native1.12 character creation protocol on a
two dedicated ordinary accounts (six characters each, respecting the realm limit). No changes to real player characters are needed.
System stock is created by the supplier; residents do not simulate production.
