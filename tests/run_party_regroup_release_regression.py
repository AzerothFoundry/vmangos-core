#!/usr/bin/env python3
"""Production regroup gate must release its lane on arrival, casting or control."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/game/PlayerBots/PartyBotAI.cpp').read_text();a=s.index('    if(!PartyBotEngagementPolicy::Regroup(');b=s.index('    if(own && !me->movespline',a)
fixture=r'''
#include "PartyBotEngagementPolicy.h"
#include <cassert>
constexpr int ROLE_HEALER=1,ROLE_RANGE_DPS=2,UNIT_STATE_NO_FREE_MOVE=1;
struct Motion{int cleared=0;void Clear(){++cleared;}};
struct Actor{Motion motion;int stopped=0;bool cast=false,controlled=false,near=false;
 bool IsNonMeleeSpellCasted(){return cast;}bool HasUnitState(int){return controlled;}bool IsWithinDistInMap(Actor*,float){return near;}
 void StopMoving(){++stopped;}Motion* GetMotionMaster(){return &motion;}};
bool gate(Actor* me,Actor* tank,bool own,bool pursued,bool foreign,int m_role){
'''
tests=r'''
return true;
}
int main(){
 Actor actor,tank;
 assert(gate(&actor,&tank,true,true,false,ROLE_HEALER));assert(actor.motion.cleared==0);
 actor.near=true;assert(!gate(&actor,&tank,true,true,false,ROLE_HEALER));assert(actor.motion.cleared==1);
 actor.near=false;actor.cast=true;assert(!gate(&actor,&tank,true,true,false,ROLE_HEALER));assert(actor.motion.cleared==2);
 actor.cast=false;actor.controlled=true;assert(!gate(&actor,&tank,true,true,false,ROLE_HEALER));assert(actor.motion.cleared==3);
 actor.controlled=false;assert(!gate(&actor,&tank,false,true,true,ROLE_HEALER));assert(actor.motion.cleared==3);
 assert(!gate(&actor,&tank,true,false,false,ROLE_HEALER));assert(actor.motion.cleared==4);
 assert(!gate(&actor,nullptr,true,true,false,ROLE_HEALER));assert(actor.motion.cleared==5);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'case.cpp';p.write_text(fixture+s[a:b]+tests);exe=Path(d)/'case'
 subprocess.run(['c++','-std=c++17','-I'+str(root/'src/game/PlayerBots'),str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PASS production regroup release: arrival/cast/control/lost threat/lost tank release owned lane; external movement untouched')
