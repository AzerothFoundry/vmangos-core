#!/usr/bin/env python3
"""Production DoCast diagnostic records native outcomes without altering cast gates."""
from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1];s=(root/'src/game/PlayerBots/CombatBotBaseAI.cpp').read_text();a=s.index('SpellCastResult CombatBotBaseAI::DoCastSpell(');b=s.index('\nvoid CombatBotBaseAI::AddItemToInventory',a)
prefix=r'''
#include <cassert>
using uint32=unsigned;using uint64=unsigned long long;
using SpellCastResult=unsigned;
constexpr unsigned SPELL_FAILED_DONT_REPORT=1,SPELL_FAILED_MOVING=2,SPELL_CAST_OK=3,SPELL_FAILED_NEED_AMMO_POUCH=4,SPELL_FAILED_ITEM_NOT_READY=5,SPELL_AURA_MOUNTED=6,INVENTORY_SLOT_BAG_0=0,INVENTORY_SLOT_ITEM_START=23;
struct WorldTimer{static uint32 getMSTime(){return 1234;}};
struct Guid{uint64 raw=12;uint64 GetRawValue()const{return raw;}};
struct Item{};struct Unit{Guid GetObjectGuid(){return {};}};
struct SpellEntry{unsigned Id=133,Reagent[1]={0};unsigned castTime=0;template<class P>unsigned GetCastTime(P*)const{return castTime;}};
struct Player:Unit{unsigned native=0,face=0,stop=0;SpellCastResult result=SPELL_CAST_OK;bool mounted=false,moving=false;
 void SetFacingToObject(Unit*){++face;}bool IsMounted(){return mounted;}void RemoveSpellsCausingAura(unsigned){mounted=false;}void SetTargetGuid(Guid){}
 SpellCastResult CastSpell(Unit*,SpellEntry const*,bool){++native;return result;}bool IsMoving(){return moving;}bool IsStopped(){return !moving;}void StopMoving(){++stop;moving=false;}
 Item* GetItemByPos(unsigned,unsigned){return nullptr;}void DestroyItem(unsigned,unsigned,bool){}
};
struct CombatBotBaseAI{struct CastObservation{uint32 at=0,spell=0;uint64 target=0;uint32 result=0;};CastObservation m_lastCastObservation;Player* me;bool m_preventCasting=false,allow=true;bool AllowLegacySpell(SpellEntry const*)const{return allow;}SpellCastResult DoCastSpell(Unit*,SpellEntry const*);void AddItemToInventory(unsigned){}};
'''
main=r'''
int main(){Player actor;Unit target;SpellEntry spell;CombatBotBaseAI ai{ {},&actor};
 ai.m_preventCasting=true;assert(ai.DoCastSpell(&target,&spell)==SPELL_FAILED_DONT_REPORT);assert(actor.native==0&&actor.face==0);
 assert(ai.m_lastCastObservation.at==1234&&ai.m_lastCastObservation.spell==133&&ai.m_lastCastObservation.target==12&&ai.m_lastCastObservation.result==SPELL_FAILED_DONT_REPORT);
 ai.m_preventCasting=false;ai.allow=false;assert(ai.DoCastSpell(&target,&spell)==SPELL_FAILED_DONT_REPORT);assert(actor.native==0);
 ai.allow=true;assert(ai.DoCastSpell(&target,&spell)==SPELL_CAST_OK);assert(actor.native==1&&ai.m_lastCastObservation.result==SPELL_CAST_OK);
 actor.result=SPELL_FAILED_MOVING;actor.moving=true;spell.castTime=1500;assert(ai.DoCastSpell(&target,&spell)==SPELL_FAILED_MOVING);assert(actor.native==2&&actor.stop==1&&ai.m_lastCastObservation.result==SPELL_FAILED_MOVING);
 actor.result=99;assert(ai.DoCastSpell(&target,&spell)==99);assert(ai.m_lastCastObservation.result==99&&actor.native==3);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.cpp';p.write_text(prefix+s[a:b]+main);exe=Path(d)/'test';subprocess.run(['c++','-std=c++17',str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PASS production cast observation: manual/policy gates unchanged, actual native result/target/spell/time captured, moving outcome preserved')
