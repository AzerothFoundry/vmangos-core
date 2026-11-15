#!/usr/bin/env python3
"""Compile the production party-engagement observation against isolated native boundary doubles."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/game/PlayerBots/PartyBotAI.cpp').read_text()
a=s.index('bool PartyBotAI::PartyEngaged() const');b=s.index('\nvoid PartyBotAI::UpdateAI(',a)
fixture=r'''
#include <vector>
#include <cassert>
constexpr int TYPEID_UNIT=3;
struct Group;struct Map{bool dungeon=true;bool IsDungeon(){return dungeon;}};
struct Player;
struct Unit{bool alive=true,engaged=true,legal=true,near=true;int type=TYPEID_UNIT;Player* owner=nullptr;Unit* victim=nullptr;
 bool IsAlive(){return alive;}int GetTypeId(){return type;}Player* GetCharmerOrOwnerPlayerOrPlayerItself(){return owner;}bool IsInCombat(){return engaged;}Unit* GetVictim(){return victim;}};
struct Player:Unit{bool world=true,bg=false;Map* map=nullptr;Group* group=nullptr;std::vector<Unit*> attackers;
 bool IsInWorld(){return world;}Map* GetMap(){return map;}Group* GetGroup(){return group;}bool InBattleGround(){return bg;}std::vector<Unit*> GetAttackers(){return attackers;}bool IsWithinDistInMap(Unit* e,float){return e->near;}};
struct GroupReference{Player* source;GroupReference* following=nullptr;Player* getSource(){return source;}GroupReference* next(){return following;}};
struct Group{GroupReference* first;GroupReference* GetFirstMember(){return first;}};
struct PartyBotAI{Player* me;bool duel=false;bool IsInDuel()const{return duel;}bool IsValidHostileTarget(Unit* e)const{return e->legal;}bool PartyEngaged()const;};
'''
tests=r'''
int main(){
 Map map,other;Player self,ally,stranger;GroupReference ref{&ally};Group group{&ref};
 self.map=ally.map=stranger.map=&map;self.group=ally.group=&group;ally.owner=&ally;
 Unit enemy;enemy.victim=&ally;ally.attackers={&enemy};PartyBotAI ai{&self};
 assert(!self.engaged || ai.PartyEngaged());self.engaged=false;assert(ai.PartyEngaged());
 enemy.engaged=false;assert(!ai.PartyEngaged());enemy.engaged=true;
 enemy.legal=false;assert(!ai.PartyEngaged());enemy.legal=true;
 enemy.near=false;assert(!ai.PartyEngaged());enemy.near=true;
 enemy.owner=&stranger;assert(!ai.PartyEngaged());enemy.owner=nullptr;
 ally.map=&other;assert(!ai.PartyEngaged());ally.map=&map;
 ally.alive=false;assert(!ai.PartyEngaged());ally.alive=true;
 ai.duel=true;assert(!ai.PartyEngaged());ai.duel=false;
 self.bg=true;assert(!ai.PartyEngaged());self.bg=false;
 map.dungeon=false;assert(!ai.PartyEngaged());map.dungeon=true;
 ally.attackers.clear();ally.victim=&enemy;assert(ai.PartyEngaged());
 enemy.victim=&stranger;assert(!ai.PartyEngaged());
 enemy.victim=&ally;assert(ai.PartyEngaged());
 self.group=nullptr;assert(!ai.PartyEngaged());
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'case.cpp';p.write_text(fixture+s[a:b]+tests);exe=Path(d)/'case'
 subprocess.run(['c++','-std=c++17',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PASS production PartyEngaged: own OOC/party NPC combat, neutral/remote/players/dead/foreign map/duel/BG/no group exclusions')
