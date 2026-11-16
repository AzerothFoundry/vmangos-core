#!/usr/bin/env python3
"""Production spell-target resolution across native removal; cached Unit* must never be touched."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];s=(root/'src/game/PlayerBots/PartyBotAI.cpp').read_text();a=s.index('Unit* PartyBotAI::ResolveLiveSpellTarget(');b=s.index('\nbool PartyBotAI::OnSessionLoaded(',a)
fixture=r'''
#include <cassert>
#include <map>
#include <cstdlib>
using CurrentSpellTypes=int;
struct ObjectGuid{unsigned value=0;bool IsEmpty()const{return !value;}bool operator==(ObjectGuid b)const{return value==b.value;}};
struct Map;
struct Unit{Map* map;bool world=true;unsigned entry=11671;virtual ~Unit()=default;bool IsInWorld(){return world;}Map* GetMap(){return map;}};
struct Targets{ObjectGuid guid;Unit* cached=nullptr;ObjectGuid getUnitTargetGuid()const{return guid;}Unit* getUnitTarget()const{std::abort();}};
struct Spell{Targets m_targets;};
struct Map{std::map<unsigned,Unit*> units;Unit* GetUnit(ObjectGuid g){auto i=units.find(g.value);return i==units.end()?nullptr:i->second;}};
struct Player:Unit{Spell* current=nullptr;unsigned interrupts=0;ObjectGuid GetObjectGuid(){return {1};}Spell* GetCurrentSpell(CurrentSpellTypes){return current;}void InterruptSpell(CurrentSpellTypes,bool){++interrupts;current=nullptr;}};
struct PartyBotAI{Player* me;Unit* ResolveLiveSpellTarget(Spell const*)const;bool CancelMissingSpellTarget(CurrentSpellTypes);};
'''
tests=r'''
int main(){Map map,other;Player actor;actor.map=&map;PartyBotAI ai{&actor};Spell cast;actor.current=&cast;
 Unit* enemy=new Unit;enemy->map=&map;map.units[2]=enemy;cast.m_targets={{2},enemy};
 assert(ai.ResolveLiveSpellTarget(&cast)==enemy);assert(!ai.CancelMissingSpellTarget(0));
 // Native despawn erases registry then destroys NPC. Spell's cached pointer is dangling.
 map.units.erase(2);delete enemy;assert(ai.ResolveLiveSpellTarget(&cast)==nullptr);
 assert(ai.CancelMissingSpellTarget(0));assert(actor.interrupts==1&&actor.current==nullptr);
 // Simultaneous cleanup/cancel observed again is harmless, no extra interrupt.
 assert(!ai.CancelMissingSpellTarget(0));assert(actor.interrupts==1);
 // A current GUID lookup wins even if cached address belonged to an earlier generation.
 Unit replacement;replacement.map=&map;map.units[2]=&replacement;actor.current=&cast;
 assert(ai.ResolveLiveSpellTarget(&cast)==&replacement);assert(!ai.CancelMissingSpellTarget(0));
 replacement.world=false;assert(ai.ResolveLiveSpellTarget(&cast)==nullptr);assert(ai.CancelMissingSpellTarget(0));
 replacement.world=true;replacement.map=&other;actor.current=&cast;assert(ai.ResolveLiveSpellTarget(&cast)==nullptr);assert(ai.CancelMissingSpellTarget(0));
 // Ground-only AoE has no unit GUID: retain native destination-only behavior.
 cast.m_targets.guid={0};actor.current=&cast;assert(!ai.CancelMissingSpellTarget(0));
 // Explicit self targets remain legal; missing NPC never silently retargets self.
 cast.m_targets.guid={1};assert(ai.ResolveLiveSpellTarget(&cast)==&actor);assert(!ai.CancelMissingSpellTarget(0));
 actor.world=false;assert(ai.ResolveLiveSpellTarget(&cast)==nullptr);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.cpp';exe=Path(d)/'test';p.write_text(fixture+s[a:b]+tests)
 subprocess.run(['c++','-std=c++17','-fsanitize=address','-fno-omit-frame-pointer',str(p),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True)
print('PASS ASAN production spell target lifecycle: removed/freed NPC cached pointer never read; native cancel, missing/inactive/foreign-map rejection, ground/self preserved')
