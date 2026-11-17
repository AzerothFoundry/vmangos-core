#!/usr/bin/env python3
"""Compile and execute standalone auction policy regression tests."""
import os
from pathlib import Path
import subprocess
import tempfile
root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="ah-policy-") as directory:
    for name in ("material_supply_policy", "material_pricing_policy", "supply_catalog_policy", "strict_json_number", "auction_price_safety", "material_sellers_policy", "legacy_auction_distribution", "category_catalog_data"):
        output = str(Path(directory) / name)
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++14", "-Wall", "-Wextra", "-Werror",
                        "-I" + str(root / "src/game/AuctionHouse"), "-I" + str(root / "dep/include"),
                        str(root / "tests" / (name + "_test.cpp")), "-o", output], check=True)
        subprocess.run([output] + ([str(root / "docs/ah-stock/category-evidence.json")] if name == "category_catalog_data" else []), check=True)
        print(name + ": PASS")
subprocess.run([__import__("sys").executable, str(root / "tests/verify_legacy_auction_loader.py")], check=True)
