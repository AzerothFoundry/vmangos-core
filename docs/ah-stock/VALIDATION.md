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
