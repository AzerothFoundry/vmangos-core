# Gate PK bot rollout and terrain validation — 2026-11-07

## Requested behavior

- Provisioned Orgrimmar city_duel cohort: 40 persistent profiles, enabled at world-server startup, population revision 16.
- Anchor: map 1, (1232.41, -4411.27, 22.9853), radius 40 yards, based on Root's earlier observed position.
- Idle gate actors should remain stationed; duel combat keeps native movement. Automated duel requests and player invite handling remain enabled.
- Database schema must remain unchanged.

## Implemented

- City duel actors bypass normal trainer/supply destination selection and service travel.
- Idle city duel actors use city_duel_waiting instead of city random patrol; native preparation buffs remain enabled.
- Pre-login spawn validation is identity-scoped to the persistent city_duel profile. Existing group members retain saved locations.
- Preserve a valid existing position; otherwise sample at most 24 points with Map::GetWalkRandomPosition restricted to NAV_GROUND. Recalculate Z with Map::GetHeight, then require native GetWalkHitPosition connectivity from the gate anchor, endpoint error limits, vertical collision clearance, and radius bounds.
- Invalid map/anchor/navigation/terrain fails closed and defers login. No runtime cross-map teleport is used.
- A validated corrected position is written synchronously before native LoginPlayer, scoped by GUID/account/create_time; no new tables or columns.

## Observed pitfalls

- Randomizing X/Y while sharing one Z buried some actors in raised terrain. A one-off DB correction rescued GUID 73 (Wbbolfcbafnk) and 98 (Wbllplommdel), but is not the general fix.
- Calling TeleportTo from WorldBotManager::Destination triggered GetMap/m_currMap assertions after the map reference was removed. Commit d1d033a was reverted by 1567516; do not restore that path.
- Persistent roster registration, online presence, correct map/radius, and client-rendered placement are separate verification signals.
- Before the final terrain-validation rollout, all 40 Orgrimmar profiles were simultaneously online in map 1 within 36.52 yards of the anchor; the user confirmed seeing them. This does not validate the final startup algorithm.

## Validation boundary

The final terrain-validation build compiles successfully. Live restart, cohort admission, corrected XYZ, idle movement, and service health must be read back separately. Native terrain/navmesh checks cannot guarantee a mismatched client's collision meshes agree; visual feedback remains relevant.

## Final live readback

- Runtime source: 760841b; fixed the group membership query to use native member_guid (the initial memberGuid typo caused an assertion and was rolled back before correction). The corrected query was executed against the existing database before redeployment.
- Compiled binary deployed and world service restarted; subsequent startup reached all 40 Orgrimmar city_duel profiles online on map 1, with no runtime error and NRestarts=0.
- Live logs recorded native ground-projected replacements, e.g. GUID 77: (1240.069,-4400.110,27.248), GUID 108: (1223.973,-4401.091,23.421), GUID 84: (1214.494,-4397.256,23.398).
- Both reported stuck actors logged in at (1232.41,-4411.27,22.9853); Wbbolfcbafnk was city_duel_waiting and Wbllplommdel was applying native preparation buffs. Visual client placement remains a separate observation.
- Gate idle waiting and native automated duel countdown were both observed. Snapshot: /workspace/vmangos/delivery/gate-spawn-status-20261107.json.
