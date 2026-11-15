#!/usr/bin/env python3
"""Exercise production totem assignment with native spell/roster/coverage boundary doubles."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/game/PlayerBots/PartyBotAI.cpp').read_text();a=s.index('SpellEntry const* SelectPartyTotem(');b=s.index('\n}\n}\nbool PartyBotAI::TryRegroup',a)+2
fixture=r'''
#include <algorithm>
#include <vector>
#include <map>
#include <string>
#include <cassert>
using uint32=unsigned;constexpr int CLASS_SHAMAN=7;enum TotemSlot{AIR};
struct SpellEntry{uint32 aura;};struct Group;struct Base{virtual ~Base()=default;};struct Player;
struct PartyBotAI:Base{Player* me=nullptr;};
struct Totem{uint32 aura=1;bool alive=true,near=true,los=true;uint32 duration=10000;bool IsAlive(){return alive;}uint32 GetTotemDuration(){return duration;}uint32 GetSpell(){return aura;}};
struct Player{uint32 id=0;bool world=true,alive=true,teleport=false,near=true,los=true;int map=1,subgroup=0,cls=CLASS_SHAMAN;Base* ai=nullptr;Group* group=nullptr;Totem* totem=nullptr;std::map<std::string,SpellEntry*> known;
 bool IsInWorld(){return world;}bool IsAlive(){return alive;}bool IsBeingTeleported(){return teleport;}int GetMap(){return map;}int GetSubGroup(){return subgroup;}int GetClass(){return cls;}uint32 GetGUID(){return id;}Base* AI(){return ai;}Group* GetGroup(){return group;}
 bool IsWithinDistInMap(Player* p,float){return p->near;}bool IsWithinDistInMap(Totem* p,float){return p->near;}bool IsWithinLOSInMap(Player* p){return p->los;}bool IsWithinLOSInMap(Totem* p){return p->los;}Totem* GetTotem(TotemSlot){return totem;}
};
struct GroupReference{Player* p;GroupReference* following=nullptr;Player* getSource(){return p;}GroupReference* next(){return following;}};struct Group{GroupReference* first;GroupReference* GetFirstMember(){return first;}};
SpellEntry const* KnownSupport(Player* p,char const* name){auto i=p->known.find(name);return i==p->known.end()?nullptr:i->second;}
uint32 TotemAura(SpellEntry const* spell){return spell?spell->aura:0;}bool SameTotemFamily(uint32 a,uint32 b){return a==b;}
'''
tests=r'''
int main(){
 SpellEntry core{1},alternate{2};Player first,second,human;first.id=1;second.id=2;human.id=3;
 PartyBotAI a,b;a.me=&first;b.me=&second;first.ai=&a;second.ai=&b;
 GroupReference r3{&human},r2{&second,&r3},r1{&first,&r2};Group g{&r1};first.group=second.group=human.group=&g;
 first.known={{"core",&core},{"alternate",&alternate}};second.known=first.known;
 assert(SelectPartyTotem(a,AIR,"core","alternate")==&core);
 assert(SelectPartyTotem(b,AIR,"core","alternate")==&alternate); // no race before first cast
 first.known.clear();assert(SelectPartyTotem(b,AIR,"core","alternate")==&core); // unavailable lower bot not reserved
 first.known=second.known;first.near=false;assert(SelectPartyTotem(b,AIR,"core","alternate")==&core);first.near=true;
 first.subgroup=1;assert(SelectPartyTotem(b,AIR,"core","alternate")==&core);first.subgroup=0;
 Totem active;human.totem=&active;assert(SelectPartyTotem(a,AIR,"core","alternate")==&alternate);
 assert(SelectPartyTotem(b,AIR,"core","alternate")==nullptr); // both families covered
 active.near=false;assert(SelectPartyTotem(a,AIR,"core","alternate")==&core);active.near=true;
 active.duration=1000;assert(SelectPartyTotem(a,AIR,"core","alternate")==&core);active.duration=10000;
 active.los=false;assert(SelectPartyTotem(a,AIR,"core","alternate")==&core);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'case.cpp';p.write_text(fixture+s[a:b]+tests);exe=Path(d)/'case'
 subprocess.run(['c++','-std=c++17',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PASS production totem assignment: available known spells, deterministic core/alternate, real human coverage, subgroup/range/LOS/expiry invalidation')
