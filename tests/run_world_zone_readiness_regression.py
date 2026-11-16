#!/usr/bin/env python3
"""Exercise production fixed-zone class initialization and physical service backoff."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/game/PlayerBots/WorldBotAI.cpp').read_text();a=s.index('bool WorldBotAI::SeedZoneClassKit()');b=s.index('\nvoid WorldBotAI::RefreshGrowth()',a);g=s.index(' if(m_knownLevel==me->GetLevel()){',b);h=s.index(' m_knownLevel=me->GetLevel();',g);growth=s[g:h];ha=s.index(' if(m_profile.fixedZone){',s.index('bool WorldBotAI::TryRouteHearth()'));hb=s.index(' uint32 now=WorldTimer::getMSTime();',ha);hearth=s[ha:hb];pa=s.index('bool ZonePlayerClassAbility(uint32 spell)');pb=s.index('\n}\n}\nbool WorldBotAI::SeedZoneClassKit',pa)+2;playerAbility=s[pa:pb]
fixture=r'''
#include "WorldBotRouteRecovery.h"
#include <map>
#include <set>
#include <memory>
#include <string>
#include <cassert>
using uint32=unsigned;using int32=int;
constexpr int TRAINER_TYPE_CLASS=0,TRAINER_SPELL_GREEN=1,SPELL_EFFECT_LEARN_SPELL=10,SPELL_EFFECT_LEARN_PET_SPELL=11,SPELL_EFFECT_SKILL=12,LOG_BASIC=0,LOG_LVL_BASIC=0,LOG_LVL_ERROR=1,UNIT_STATE_NO_FREE_MOVE=1,CLASS_WARRIOR=1,CLASS_ROGUE=4,CLASS_PRIEST=5,CLASS_MAGE=8,CLASS_WARLOCK=9,REP_NEUTRAL=3,SKILL_PET_TALENTS=270;
struct Logger{template<class... T>void Out(T...){}}sLog;
struct Spell{unsigned Id=0,spellLevel=1,SpellFamilyName=8,Effect[3]={0,0,0},EffectTriggerSpell[3]={0,0,0};bool valid=true,fit=true,talent=false;bool HasEffect(unsigned effect)const{for(auto i:Effect)if(i==effect)return true;return false;}};
struct TrainerSpell{unsigned spell,reqLevel=1,prev=0;};struct Data{std::map<unsigned,TrainerSpell> spellList;};struct Npc{unsigned trainer_type=0,trainer_class=8,trainer_id=0,faction=1;};
struct Class{unsigned spellfamily=8;};struct Classes{Class data;Class* LookupEntry(unsigned){return &data;}}sChrClassesStore;
struct Ability{unsigned skillId=98;};struct Family{unsigned skillLine[2]={200,0};};struct Families{Family family;unsigned GetNumRows(){return 1;}Family* LookupEntry(unsigned){return &family;}}sCreatureFamilyStore;bool IsProfessionSkill(unsigned skill){return skill==171;}
struct Spells{std::map<unsigned,Spell> rows;std::map<unsigned,Ability> skills;std::multimap<unsigned,Ability*> links;auto GetSkillLineAbilityMapBoundsBySpellId(unsigned id){return links.equal_range(id);}Spell* GetSpellEntry(unsigned id){auto i=rows.find(id);return i==rows.end()?nullptr:&i->second;}unsigned GetFirstSpellInChain(unsigned id){return id;}}sSpellMgr;
bool ZonePlayerClassAbility(unsigned id);
unsigned GetTalentSpellCost(unsigned id){return sSpellMgr.rows[id].talent?1:0;}
namespace SpellMgr{template<class T>bool IsSpellValid(Spell* spell,T*,bool){return spell->valid;}}
struct Faction{int rank=4;};namespace WorldObject{template<class T>int GetFactionReactionTo(Faction const* faction,T*){return faction->rank;}}
struct Spawn{unsigned creature_id[4]={1,2,3,0};};using CreatureDataPair=std::pair<unsigned,Spawn>;
struct Objects{template<class W>void DoCreatureData(W& worker){CreatureDataPair row{1,Spawn{}};worker(row);}Faction friendly,enemy{1};Faction const* GetFactionTemplateEntry(unsigned id){return id==1?&friendly:id==2?&enemy:nullptr;}std::map<unsigned,std::shared_ptr<Npc>> npcs;std::map<unsigned,Data> trainers,templates;auto const& GetCreatureInfoMap(){return npcs;}Data* GetNpcTrainerSpells(unsigned id){auto i=trainers.find(id);return i==trainers.end()?nullptr:&i->second;}Data* GetNpcTrainerTemplateSpells(unsigned id){auto i=templates.find(id);return i==templates.end()?nullptr:&i->second;}}sObjectMgr;
struct Home{float x=0,y=0,z=0;};struct Terrain{unsigned zone=45;unsigned GetZoneId(float,float,float){return zone;}};
struct Player{Home home;Terrain terrain;unsigned homeMap=0;auto const& GetHomeBindLocation(){return home;}unsigned GetHomeBindMap(){return homeMap;}Terrain* GetTerrain(){return &terrain;}unsigned level=22,cls=8,map=0;float x=0,y=0,z=0;bool combat=false,alive=true,controlled=false,casting=false;void* m_duel=nullptr;std::set<unsigned> known;std::set<unsigned> refuse;
 unsigned GetClass(){return cls;}unsigned GetLevel(){return level;}bool IsSpellFitByClassAndRace(unsigned id){return sSpellMgr.rows[id].fit;}
 int GetTrainerSpellState(TrainerSpell const* t){auto* wrapper=sSpellMgr.GetSpellEntry(t->spell);unsigned id=wrapper->EffectTriggerSpell[0];return !known.count(id)&&level>=t->reqLevel&&(!t->prev||known.count(t->prev))?TRAINER_SPELL_GREEN:0;}
 void LearnSpell(unsigned id,bool){if(!refuse.count(id))known.insert(id);}bool HasSpell(unsigned id){return known.count(id);}unsigned GetGUIDLow(){return 99;}
 bool IsInCombat(){return combat;}bool IsAlive(){return alive;}bool HasUnitState(unsigned){return controlled;}bool IsNonMeleeSpellCasted(){return casting;}unsigned GetMapId(){return map;}float GetPositionX(){return x;}float GetPositionY(){return y;}float GetPositionZ(){return z;}
};
namespace WorldTimer{unsigned now=1000;unsigned getMSTime(){return now;}}
struct WorldBotAI{struct Profile{unsigned fixedZone=45;}m_profile;Player* me;unsigned m_zoneKitLevel=0,m_zoneKitGranted=0,m_zoneServiceSince=0,m_zoneServiceMap=0,m_zoneServiceUntil=0,m_zoneKitRetryAt=0,m_knownLevel=22,resets=0;bool m_zoneKitReady=false;WorldBotRouteRecovery::Point m_zoneServicePosition{};bool m_needsVendor=false,m_needsTrainer=false,goal=true,m_navGoalValid=true;
 std::string m_routeRecoveryReason;bool AllowZoneHearth();void ResetSpellData(){++resets;}void PopulateSpellData(){}void RefreshGrowthGate();bool SeedZoneClassKit();bool ZoneServiceCooling()const;void UpdateZoneServiceBudget();void ClearServiceDestination(){goal=false;}
};
void lesson(unsigned wrapper,unsigned id,unsigned level=1,unsigned prev=0){Spell w;w.Id=wrapper;w.Effect[0]=SPELL_EFFECT_LEARN_SPELL;w.EffectTriggerSpell[0]=id;sSpellMgr.rows[wrapper]=w;Spell spell;spell.Id=id;spell.spellLevel=level;sSpellMgr.rows[id]=spell;sSpellMgr.skills[id]=Ability{};sSpellMgr.links.emplace(id,&sSpellMgr.skills.at(id));sObjectMgr.trainers[1].spellList.emplace(wrapper,TrainerSpell{wrapper,level,prev});}
'''
tests=r'''
int main(){Player p;WorldBotAI ai;ai.me=&p;sObjectMgr.npcs[1]=std::make_shared<Npc>();
 lesson(9,143,22,133);lesson(10,133);lesson(11,999,30);lesson(12,888);sSpellMgr.rows[888].SpellFamilyName=5;
 lesson(13,777);sSpellMgr.rows[777].fit=false;lesson(14,666);sSpellMgr.rows[666].talent=true;lesson(15,555);sSpellMgr.rows[555].Effect[0]=SPELL_EFFECT_LEARN_PET_SPELL;
 lesson(16,444);sSpellMgr.skills[444].skillId=200; // pet skill line even if a malformed player-class trainer row references it
 lesson(20,3561,20);sObjectMgr.npcs[2]=std::make_shared<Npc>();sObjectMgr.npcs[2]->faction=2;sObjectMgr.trainers[2].spellList[20]=sObjectMgr.trainers[1].spellList.at(20);sObjectMgr.trainers[1].spellList.erase(20);
 lesson(21,3566,20); // own-side trainer's city teleport remains allowed
 lesson(22,3565,20);sObjectMgr.npcs[3]=std::make_shared<Npc>();sObjectMgr.npcs[3]->faction=99;sObjectMgr.trainers[3].spellList[22]=sObjectMgr.trainers[1].spellList.at(22);sObjectMgr.trainers[1].spellList.erase(22);
 lesson(23,3567,20);sObjectMgr.npcs[4]=std::make_shared<Npc>();sObjectMgr.trainers[4].spellList[23]=sObjectMgr.trainers[1].spellList.at(23);sObjectMgr.trainers[1].spellList.erase(23); // neutral unspawned debug trainer
 assert(ai.SeedZoneClassKit());assert(!p.HasSpell(3567)&&!p.HasSpell(444));assert(!p.HasSpell(3561)&&!p.HasSpell(3565)&&p.HasSpell(3566));assert(p.HasSpell(133)&&p.HasSpell(143));assert(!p.HasSpell(999)&&!p.HasSpell(888)&&!p.HasSpell(777)&&!p.HasSpell(666)&&!p.HasSpell(555));assert(ai.m_zoneKitGranted==3);
 assert(ai.SeedZoneClassKit());assert(ai.m_zoneKitGranted==3);p.level=30;assert(ai.SeedZoneClassKit());assert(p.HasSpell(999)&&ai.m_zoneKitGranted==4);
 p.known.erase(133);p.refuse.insert(133);assert(!ai.SeedZoneClassKit());p.refuse.clear();assert(ai.SeedZoneClassKit()); // required basic denied is not ready
 p.known.erase(133);p.refuse.insert(133);ai.m_knownLevel=p.level;ai.m_zoneKitReady=false;WorldTimer::now=200000;ai.RefreshGrowthGate();assert(!ai.m_zoneKitReady&&ai.m_needsTrainer&&ai.m_zoneKitRetryAt==260000);
 p.refuse.clear();WorldTimer::now=200001;ai.RefreshGrowthGate();assert(!ai.m_zoneKitReady);WorldTimer::now=260000;ai.RefreshGrowthGate();assert(ai.m_zoneKitReady&&!ai.m_needsTrainer&&ai.resets==1);
 ai.m_zoneKitReady=false;ai.m_zoneKitRetryAt=0;WorldTimer::now=260001;ai.RefreshGrowthGate();assert(ai.m_zoneKitReady&&ai.resets==2); // native TrainerBuy may invalidate retry deadline
 ai.m_profile.fixedZone=0;auto n=p.known.size();assert(!ai.SeedZoneClassKit());assert(p.known.size()==n);
 WorldTimer::now=1000;ai.m_needsVendor=true;ai.UpdateZoneServiceBudget();assert(!ai.m_zoneServiceSince); // ordinary grinding untouched
 ai.m_profile.fixedZone=45;ai.UpdateZoneServiceBudget();assert(ai.m_zoneServiceSince==1000);
 WorldTimer::now=60000;ai.UpdateZoneServiceBudget();assert(!ai.ZoneServiceCooling());
 WorldTimer::now=61000;ai.UpdateZoneServiceBudget();assert(ai.ZoneServiceCooling()&&!ai.goal);
 WorldTimer::now=120999;assert(ai.ZoneServiceCooling());WorldTimer::now=121000;assert(!ai.ZoneServiceCooling());ai.UpdateZoneServiceBudget();assert(ai.m_zoneServiceSince==121000);
 p.x=4;WorldTimer::now=160000;ai.UpdateZoneServiceBudget();assert(ai.m_zoneServiceSince==160000); // physical progress, not changed goal
 p.combat=true;ai.UpdateZoneServiceBudget();assert(ai.m_zoneServiceSince==0);
 assert(ai.AllowZoneHearth());p.terrain.zone=85;assert(!ai.AllowZoneHearth());p.terrain.zone=45;p.homeMap=1;assert(!ai.AllowZoneHearth());p.homeMap=0;ai.m_zoneServiceUntil=WorldTimer::now+1;assert(!ai.AllowZoneHearth());ai.m_profile.fixedZone=0;assert(ai.AllowZoneHearth());
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'case.cpp';p.write_text(fixture+playerAbility+s[a:b]+'\nvoid WorldBotAI::RefreshGrowthGate(){\n'+growth+'}\nbool WorldBotAI::AllowZoneHearth(){\n'+hearth+'return true;}\n'+tests);exe=Path(d)/'case'
 subprocess.run(['c++','-std=c++14','-I'+str(root/'src/game/PlayerBots'),str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PASS production fixed-zone readiness: trainer provenance/class/race/level/prerequisites, bounded ranks, ordinary isolation, physical service timeout/cooldown')
