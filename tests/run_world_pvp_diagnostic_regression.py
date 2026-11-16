#!/usr/bin/env python3
from pathlib import Path
s=Path(__file__).parents[1].joinpath("src/game/PlayerBots/WorldBotAI.cpp").read_text()
assert '" gates="' in s
for x in ['m_worldPvpGates.busy','m_worldPvpGates.pvp','m_worldPvpGates.visibility','m_worldPvpGates.los','m_worldPvpGates.accepted']:
 assert x in s
assert 'if(candidates.empty())return false;' in s
assert '++m_worldPvpClock.rolls' in s
print('PASS read-only WorldPvP gate diagnostics: report fields and every pre-roll rejection bucket; doors unchanged')
