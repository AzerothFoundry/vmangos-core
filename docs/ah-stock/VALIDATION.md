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
