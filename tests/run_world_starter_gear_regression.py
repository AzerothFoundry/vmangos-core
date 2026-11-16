#!/usr/bin/env python3
"""Run production starter gear application with native inventory boundary doubles."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/game/PlayerBots/WorldBotAI.cpp').read_text();a=s.index('bool WorldBotAI::InitializeStarterGear(bool repairOnly)');b=s.index('\nbool WorldBotAI::Bootstrap()',a)
fixture=r'''
#include <map>
#include <algorithm>
#include <set>
#include <vector>
#include <string>
#include <cassert>
#include <cstdint>
using uint32=unsigned;using uint8=uint8_t;using uint16=uint16_t;
constexpr int EQUIP_ERR_OK=0,INVENTORY_SLOT_BAG_0=0,EQUIPMENT_SLOT_END=19,EQUIPMENT_SLOT_START=0,EQUIPMENT_SLOT_MAINHAND=15,EQUIPMENT_SLOT_CHEST=4,EQUIPMENT_SLOT_LEGS=6,ITEM_EXTRA_NOT_OBTAINABLE=1,ITEM_QUALITY_UNCOMMON=2,ITEM_QUALITY_NORMAL=1,NULL_BAG=255,NULL_SLOT=255,LOG_BASIC=0,LOG_LVL_ERROR=0,LOG_LVL_BASIC=1,LOG_LVL_DEBUG=2;
struct Logger{template<class... T>void Out(T...){}}sLog;
struct Proto{unsigned ItemId=100,ItemLevel=19,RequiredLevel=19,RequiredHonorRank=0,RequiredReputationFaction=0,RequiredReputationRank=0,Quality=2;uint8 slot=15;bool legal=true,Discovered=true,unobtainable=false;bool HasExtraFlag(unsigned)const{return unobtainable;}void GetAllowedEquipSlots(uint8 slots[4],unsigned,bool)const{slots[0]=slot;slots[1]=slots[2]=slots[3]=255;}};using ItemPrototype=Proto;
struct Row{unsigned itemId,enchantId=0,requiredTeam=0;};
struct Gear{unsigned level=19,requiredClass=1;std::vector<Row> items;};
struct Obj{std::map<unsigned,Gear> gears;std::map<unsigned,Proto> protos;auto const& GetPlayerPremadeGearTemplates(){return gears;}auto const& GetItemPrototypeMap(){return protos;}Proto* GetItemPrototype(unsigned id){auto i=protos.find(id);return i==protos.end()?nullptr:&i->second;}}sObjectMgr;
struct Item{unsigned id;uint16 pos;unsigned GetEntry(){return id;}uint16 GetPos(){return pos;}Proto* GetProto()const{return sObjectMgr.GetItemPrototype(id);}};
struct Dest{uint16 pos;};using ItemPosCountVec=std::vector<Dest>;
struct Player{
 unsigned lvl=22;bool rejectEquip=false,rejectStore=false;std::map<uint16,Item> inventory;unsigned created=0;std::map<unsigned,unsigned> reputation;
 unsigned GetClass(){return 1;}unsigned GetTeam(){return 67;}unsigned GetLevel(){return lvl;}unsigned GetGUIDLow(){return 123;}
 unsigned GetReputationRank(unsigned faction){return reputation[faction];}
 int CanUseItem(Item const* item,bool){auto p=item->GetProto();return p->legal&&(!p->RequiredReputationFaction||GetReputationRank(p->RequiredReputationFaction)>=p->RequiredReputationRank)?0:1;}
 int CanUseItem(Proto const* p,bool){return p->legal?0:1;}bool CanDualWield(){return false;}
 Item* GetItemByPos(int,uint8 slot){auto i=inventory.find(slot);return i==inventory.end()?nullptr:&i->second;}
 int CanEquipItem(uint8 slot,uint16& dest,Proto const* p,void*,bool,bool){dest=slot;return rejectEquip||slot!=p->slot?1:0;}
 int CanUnequipItem(uint16,bool){return 0;}
 int CanStoreItem(int,int,ItemPosCountVec& v,Item*,uint8&,bool){uint16 p=30;while(inventory.count(p))++p;v.push_back({p});return rejectStore?1:0;}
 void SwapItem(uint16 from,uint16 to){Item item=inventory.at(from);inventory.erase(from);item.pos=to;inventory.emplace(to,item);}
 unsigned GetItemCount(unsigned id,bool){unsigned n=0;for(auto const& x:inventory)if(x.second.id==id)++n;return n;}
 int CanEquipNewItem(uint8 slot,uint16& dest,unsigned,bool){dest=slot;return rejectEquip?1:0;}
 Item* EquipNewItem(uint16 pos,unsigned id,bool){++created;inventory.emplace(pos,Item{id,pos});return &inventory.at(pos);}
};
struct Profile{unsigned fixedZone=45,starterGearId=10,seedLevel=22;};
struct WorldBotAI{Player* me;Profile m_profile;std::string m_activity;bool InitializeStarterGear(bool repairOnly=false);};
'''
tests=r'''
int main(){
 sObjectMgr.gears[10].items={{100,999,0},{900}}; // ignore template enchant, reject unusable profession item
 for(unsigned id:{100u,101u,102u,900u,1u}){sObjectMgr.protos[id]=Proto{};sObjectMgr.protos[id].ItemId=id;}
 sObjectMgr.protos[101].slot=4;sObjectMgr.protos[102].slot=6;sObjectMgr.protos[900].legal=false;sObjectMgr.protos[1].ItemLevel=1;
 Player p;p.inventory.emplace(15,Item{1,15});WorldBotAI ai{&p};
 assert(ai.InitializeStarterGear());assert(p.created==3);assert(p.inventory.at(15).id==100);assert(p.inventory.at(30).id==1);
 assert(p.inventory.at(4).id==101&&p.inventory.at(6).id==102); // legal partial template + basics
 assert(ai.InitializeStarterGear());assert(p.created==3);
 sObjectMgr.protos[300]=Proto{};sObjectMgr.protos[300].ItemId=300;sObjectMgr.protos[300].RequiredReputationFaction=509;sObjectMgr.protos[300].RequiredReputationRank=5;
 p.inventory.emplace(7,Item{300,7});auto before=p.created;
 assert(ai.InitializeStarterGear(true));assert(!p.inventory.count(7));assert(p.GetItemCount(300,true)==1);assert(p.created==before);assert(p.GetReputationRank(509)==0);
 p.inventory.emplace(8,Item{300,8});p.rejectStore=true;assert(!ai.InitializeStarterGear(true));assert(p.inventory.count(8));p.rejectStore=false;
 Player other;other.rejectEquip=true;WorldBotAI no{&other};assert(!no.InitializeStarterGear());assert(other.created==0);
 other.rejectEquip=false;sObjectMgr.protos[100].RequiredLevel=29;assert(!no.InitializeStarterGear()); // missing real mainhand fails closed
 sObjectMgr.protos[100].RequiredLevel=19;sObjectMgr.protos[100].RequiredHonorRank=5;assert(!no.InitializeStarterGear());
 sObjectMgr.protos[100].RequiredHonorRank=0;sObjectMgr.protos[100].legal=false;assert(!no.InitializeStarterGear());
 no.m_profile.fixedZone=0;assert(!no.InitializeStarterGear());

}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'case.cpp';p.write_text(fixture+s[a:b]+tests);exe=Path(d)/'case'
 subprocess.run(['c++','-std=c++14',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PASS production starter gear: partial-template legality, unenchanted basics, native critical slots, preserve originals, idempotence and fail-closed requirements')
