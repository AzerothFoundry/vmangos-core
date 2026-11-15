#!/usr/bin/env python3
"""Run production expected-layer probe against native height-query boundaries."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/game/PlayerBots/WorldBotPKTask.cpp').read_text();a=s.index('float InnSupportFloor(');b=s.index('\nbool InnExitRoute',a)
fixture=r'''
#include "PKRecoveryPolicy.h"
#include <cassert>
using uint32=unsigned;constexpr float INVALID_HEIGHT=-200000.f;
struct Site{uint32 map=1;float innX=1631,innY=-4439,innZ=15.5167f;};
struct Terrain{int loads=0;float raw=20.2769f;float GetHeightStatic(float,float,float,bool collision,float){if(collision)++loads;return raw;}};
struct Map{float dynamic=INVALID_HEIGHT;float GetDynamicTreeHeight(float,float,float z,float distance){assert(std::fabs(z-16.0167f)<.001f);assert(distance==2.5f);return dynamic;}};
namespace VMAP{struct Manager{bool enabled=true;float floor=15.5167f;bool isHeightCalcEnabled(){return enabled;}float getHeight(unsigned map,float,float,float z,float distance){assert(map==1);assert(std::fabs(z-16.0167f)<.001f);assert(distance==2.5f);return floor;}};Manager manager;namespace VMapFactory{Manager* createOrGetVMapManager(){return &manager;}}}
struct Player{uint32 mapId=1;Terrain terrain;Map map;uint32 GetMapId(){return mapId;}Terrain* GetTerrain(){return &terrain;}Map* GetMap(){return &map;}};
'''
tests=r'''
int main(){Player p;Site site;
 assert(std::fabs(InnSupportFloor(&p,site)-15.5167f)<.001f);assert(p.terrain.loads==1);
 VMAP::manager.floor=20.2769f;assert(!std::isfinite(InnSupportFloor(&p,site))); // roof cannot replace expected room floor
 VMAP::manager.floor=INVALID_HEIGHT;assert(!std::isfinite(InnSupportFloor(&p,site)));
 p.terrain.raw=15.5167f;assert(std::isfinite(InnSupportFloor(&p,site)));
 VMAP::manager.enabled=false;p.terrain.raw=20.2769f;assert(!std::isfinite(InnSupportFloor(&p,site)));
 p.mapId=0;assert(InnSupportFloor(&p,site)==INVALID_HEIGHT);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'case.cpp';p.write_text(fixture+s[a:b]+tests);exe=Path(d)/'case'
 subprocess.run(['c++','-std=c++14','-Wall','-Wextra','-Werror','-I'+str(root/'src/game/PlayerBots'),str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PASS production InnSupportFloor: loads target tile, probes below roof, accepts expected support, refuses invalid/wrong layer/map')
