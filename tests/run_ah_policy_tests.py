#!/usr/bin/env python3
"""Compile and execute standalone auction policy regression tests."""
import os
from pathlib import Path
import subprocess
import tempfile
root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory(prefix="ah-policy-") as directory:
    for name in ("material_supply_policy", "material_pricing_policy", "supply_catalog_policy", "strict_json_number", "auction_price_safety", "material_sellers_policy"):
        output = str(Path(directory) / name)
        subprocess.run([os.environ.get("CXX", "c++"), "-std=c++14", "-Wall", "-Wextra", "-Werror",
                        "-I" + str(root / "src/game/AuctionHouse"), "-I" + str(root / "dep/include"),
                        str(root / "tests" / (name + "_test.cpp")), "-o", output], check=True)
        subprocess.run([output], check=True)
        print(name + ": PASS")
