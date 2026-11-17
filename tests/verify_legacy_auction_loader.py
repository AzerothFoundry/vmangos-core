"""Pin the native empty-RAM-owner convention behind redistribution eligibility."""
from pathlib import Path
import re
root = Path(__file__).resolve().parents[1]
loader = (root / "src/game/AuctionHouse/AuctionHouseMgr.cpp").read_text()
body = loader.split("void AuctionHouseMgr::LoadAuctionItems()", 1)[1].split("void AuctionHouseMgr::LoadAuctions()", 1)[0]
assert re.search(r"LoadFromDB\s*\(\s*itemGuid\s*,\s*ObjectGuid\s*\(\s*\)\s*,\s*fields\s*,\s*itemId\s*\)", body), "Review redistribution compatibility if native auction item ownership convention changes"
supply = (root / "src/game/AuctionHouse/MaterialSupply.cpp").read_text()
assert 'if(!matches(move,anchor))' in supply, "Empty RAM ownership must never substitute for persisted seller+item owner verification"
print("legacy auction native loader ownership convention: PASS")
