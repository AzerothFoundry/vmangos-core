#!/usr/bin/env python3
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1];source=(root/'src/game/PlayerBots/WorldBotTowerTask.cpp').read_text();start=source.index('struct Goal {');end=source.index('void Status(uint32 now)',start);actual=source[start:end]
cpp=r"""
#include <map>
#include <vector>
#include <cmath>
#include <cassert>
#include <utility>
using uint32=unsigned;constexpr int PATHFIND_NORMAL=1;
struct Map{float ground=11;void ForceLoadGridsAroundPosition(float,float){}float GetHeight(float,float,float,bool,float){return ground;}};
struct Player{Map map;unsigned guid=5;unsigned GetGUIDLow(){return guid;}Map* GetMap(){return &map;}};
struct GameObject{unsigned GetGUIDLow(){return 9;}float GetPositionX(){return 100;}float GetPositionY(){return 200;}float GetPositionZ(){return 10;}};
struct Point{float x,y,z;};bool available=true;float onlyX=NAN;unsigned calculations=0;
struct PathInfo{std::vector<Point>path;PathInfo(Player*){}void ExcludeSteepSlopes(){}bool calculate(float x,float y,float z){++calculations;bool success=available&&(std::isnan(onlyX)||std::fabs(x-onlyX)<.001f);if(success)path.push_back({x,y,z});return success;}int getPathType(){return path.empty()?4:1;}auto const& getPath(){return path;}float Length(){assert(!path.empty());return 123;}};
"""+actual+r"""
int main(){Player p;GameObject go;auto valid=NativeGoal(&p,&go,1000);assert(valid.valid&&valid.type==1&&valid.length==123&&valid.z==11);Player other;other.guid=9;onlyX=valid.x;auto reused=NativeGoal(&other,&go,1500);assert(reused.valid&&std::fabs(reused.x-valid.x)<.001f);onlyX=NAN;auto count=calculations;assert(NativeGoal(&p,&go,2000).valid&&calculations==count);available=false;auto fail=NativeGoal(&p,&go,32000);assert(!fail.valid&&fail.length==0&&fail.points==0);count=calculations;assert(!NativeGoal(&p,&go,33000).valid&&calculations==count);available=true;assert(NativeGoal(&p,&go,38000).valid);goals.clear();p.map.ground=1000;assert(!NativeGoal(&p,&go,50000).valid);}
"""
with tempfile.TemporaryDirectory() as d:
 path=Path(d)/'case.cpp';exe=Path(d)/'case';path.write_text(cpp);subprocess.run(['c++','-std=c++17',str(path),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PASS extracted native goal: nearby floor, legal route, success/failure cache, empty path no Length assertion, roof rejected')
