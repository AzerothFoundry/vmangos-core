# Current-instance Boss browser

`.gmui tele bosses [page]` requires the existing GM UI administrator permission.
It is read-only, lists the current dungeon map catalog in entry order, eight rows per
page, and never loads a creature or changes an encounter. Names use session DB locale.

Wire rows: `GMUI|BOSS|id=...|name=...|map=...|instance=...|available=0/1|reason=loaded_boss/static_spawn/no_static_spawn`.
Metadata: `GMUI|BOSSMETA|page=...|total=...|more=0/1|map=...|instance=...`, then `GMUI|DONE|bosses`.
An empty list still returns metadata and DONE. Errors return only `GMUI|ERROR|...`.
`available=1` means a loaded Boss or static spawn anchor exists, not that a safe landing is guaranteed.
Dynamically summoned encounters without a loaded actor or static anchor remain visible and unsupported.
No coordinates are invented and no encounter is summoned or forced into a new state.

`.gmui tele boss <entry>` accepts only a catalog entry belonging to the current map.
The command prefers a loaded current-instance Boss position, otherwise a native static spawn, deterministically by GUID. It rejects dead,
in-combat, teleporting, flying, queued or transported players and active instance
encounters. The final call is NearTeleportTo on the current instance, not cross-map entry.

Landing candidates are 55/65/75 yards from the native spawn. Each requires actual map
and vmap data, matching ground/collision heights, a same-floor height constraint,
dynamic LOS (including doors), and a complete normal navmesh path from the anchor.
Missing data, incomplete/shortcut paths, collision/LOS failures and unsafe nearby
creatures cause rejection. Static spawns plus wander radius and already loaded living
creatures (including summons and combat reach) are conservatively avoided. Searches
use no-create cells. The boss and encounter state are never modified.

This is conservative staging, not automatic dungeon clearance or immunity. Small
rooms, crowded corridors, missing collision tiles and closed doors may have no usable
point. Unloaded creatures are checked at native spawn/wander footprints; future
waypoint patrol movement cannot be guaranteed absent. Do not interpret a successful
landing as a permanent safe zone or as a gameplay access prerequisite bypass.

Validation must include a real test account in the intended instance: map/instance
isolation, combat rejection, missing-static-spawn rejection, crowded room failure,
closed-door/absent-data failure and at least one collision/navmesh-validated landing.
Syntax checks alone do not validate runtime terrain or encounter behavior.
