#!/usr/bin/env python3
"""Execute production recovery/AV protection methods with native API seams."""
from pathlib import Path
import tempfile,subprocess
root=Path(__file__).resolve().parents[1];src=(root/'src/game/PlayerBots/BattleBotAI.cpp').read_text()
def method(name):
 start=src.index('bool BattleBotAI::'+name+'(');b=src.index('{',start);i=b+1;depth=1
 while depth:
  depth+=(src[i]=='{')-(src[i]=='}');i+=1
 return src[start:i]
prefix=r'''
#include <cmath>
#include <cassert>
#include <cstdint>
#include <list>
#include <string>
#include <vector>
#include "BattleBotRecoveryPolicy.h"
using uint32=uint32_t;using uint64=uint64_t;
constexpr int STATUS_IN_PROGRESS=1,BATTLEGROUND_WS=2,BATTLEGROUND_AB=3,BATTLEGROUND_AV=4,ROLE_HEALER=5,UNIT_STATE_NO_FREE_MOVE=1,BB_SPELL_FOOD=2,BB_SPELL_DRINK=3,IDLE_MOTION_TYPE=0,CURRENT_AUTOREPEAT_SPELL=1,PATHFIND_NORMAL=1,LOG_BASIC=0,LOG_LVL_MINIMAL=0;constexpr float INTERACTION_DISTANCE=5;
uint32 clockMs=0;struct WorldTimer{static uint32 getMSTime(){return clockMs;}};
struct Position{float x=0,y=0,z=0;};namespace Movement {struct Vector3{float x,y,z;Vector3 operator-(Vector3 b)const{return {x-b.x,y-b.y,z-b.z};}float length()const{return std::sqrt(x*x+y*y+z*z);}};}
struct Grave{uint32 map_id=1,ID=9;float x=10,y=0,z=0;};
struct BG{int type=BATTLEGROUND_AV;Grave grave;int queries=0;int GetStatus(){return STATUS_IN_PROGRESS;}int GetTypeID(){return type;}uint32 GetInstanceID(){return 1;}template<class P>Grave* GetClosestGraveYard(P*){++queries;return &grave;}};
struct Motion{int GetCurrentMovementGeneratorType(){return 0;}};
struct Terrain{bool IsInWater(float,float,float){return false;}};
struct Map{float GetHeight(float,float,float,bool,float){return 0;}};
struct Unit{virtual ~Unit(){};bool player=true,threatens=true;void* GetAffectingPlayer(){return player?this:nullptr;}uint64 GetGUID(){return 22;}};
struct Player:Unit{BG bg;Position pos;Motion motion;Map map;Terrain terrain;bool casting=false,combat=false,controlled=false,alive=true,teleportOk=true;unsigned teleports=0;Unit* victim=nullptr;std::list<Unit*> attackers;
 BG* GetBattleGround(){return &bg;}int GetTeam(){return 1;}int GetBGTeam(){return 1;}bool IsInWorld(){return true;}bool IsAlive(){return alive;}bool IsBeingTeleported(){return false;}bool IsInCombat(){return combat;}Unit* GetVictim(){return victim;}auto const& GetAttackers(){return attackers;}bool IsNonMeleeSpellCasted(){return casting;}bool HasUnitState(int){return controlled;}bool IsFalling(){return false;}bool IsInWater(){return false;}void* GetTransport(){return nullptr;}bool IsTaxiFlying(){return false;}void* GetTradeData(){return nullptr;}bool HasAura(int){return false;}float GetDistance(Position p){return std::sqrt((pos.x-p.x)*(pos.x-p.x));}Position GetPosition(){return pos;}Motion* GetMotionMaster(){return &motion;}uint32 GetMapId(){return 1;}Map* GetMap(){return &map;}Terrain* GetTerrain(){return &terrain;}float GetOrientation(){return 0;}bool NearTeleportTo(float x,float,float,float){++teleports;if(teleportOk)pos.x=x;return teleportOk;}uint32 GetGUIDLow(){return 7;}void GetAlivePlayerListInRange(Player*,std::list<Player*>& v,float){v.push_back(this);}float GetHealthPercent(){return 20;}void* GetCurrentSpell(int){return nullptr;}void InterruptSpell(int,bool){}
};
bool HasWsgFlag(Player*){return false;}bool HealingSignal(Player*){return true;}bool Threatens(Unit* u,Player*){return u->threatens;}
bool pathValid=true;struct PathInfo{explicit PathInfo(Player*){}void ExcludeSteepSlopes(){}bool calculate(Movement::Vector3,Movement::Vector3,bool){return pathValid;}int getPathType(){return PATHFIND_NORMAL;}std::vector<Movement::Vector3> getPath(){return {{10,0,0},{20,0,0}};}};
struct Logger{template<class... A>void Out(A...){}}sLog;
class BattleBotAI{public:Player storage;Player* me=&storage;BattleBotRecoveryPolicy::State m_recovery;Position m_recoveryPosition{},m_wsgGoal{20,0,0},m_arathiAdvanceGoal{20,0,0};bool m_wsgTravel=false,m_wsgGoalValid=true,m_arathiAdvanceValid=true,m_arathiGuardAnchorValid=false,m_doingGraveyardJump=false,m_isBuffing=false;void* m_currentPath=(void*)1;uint32 m_arathiMoveAt=0,m_wsgProgressAt=0,m_protectionSwitchAt=0;uint64 m_protectionTarget=0;std::string m_recoveryReason,m_protectionReason;Unit threat;unsigned attacks=0;int role=0;bool selection=true;
 bool RecoverySafe();bool UpdateStrandedRecovery();bool UpdateProtectionTarget();int GetRole()const{return role;}bool OwnsLegacyWaypointMovement()const{return false;}bool OwnsWarsongMovement()const{return false;}bool OwnsArathiAdvanceMovement()const{return false;}void ClearPath(){m_currentPath=nullptr;}void StopMoving(){}Unit* SelectProtectionTarget(){return selection?&threat:nullptr;}bool AttackStart(Unit* u){++attacks;me->victim=u;return true;}
};
'''
main=r'''
int main(){
 BattleBotAI ai;assert(ai.RecoverySafe());ai.storage.bg.type=BATTLEGROUND_WS;assert(!ai.RecoverySafe());ai.m_wsgTravel=true;assert(ai.RecoverySafe());ai.storage.casting=true;assert(!ai.RecoverySafe());ai.m_recovery.Failed(100);clockMs=500;ai.UpdateStrandedRecovery();assert(!ai.m_recovery.tracking);ai.storage.casting=false;
 ai.storage.bg.type=BATTLEGROUND_AV;ai.m_recovery.Observe(1,true,false);ai.m_recovery.Failed(1000);ai.m_recovery.Failed(6000);ai.m_recovery.Failed(31000);clockMs=31000;ai.storage.teleportOk=false;assert(!ai.UpdateStrandedRecovery());assert(ai.storage.teleports==1);clockMs=31001;assert(!ai.UpdateStrandedRecovery());assert(ai.storage.teleports==1);ai.storage.teleportOk=true;clockMs=41000;ai.m_currentPath=(void*)1;ai.m_recovery.Failed(clockMs);assert(ai.UpdateStrandedRecovery());assert(ai.storage.teleports==2&&ai.m_recovery.recoveries==1);
 BattleBotAI av;Unit ordinary;av.storage.victim=&ordinary;clockMs=1000;assert(av.UpdateProtectionTarget());assert(av.attacks==1);// A second equally urgent attacker cannot break the four-second commitment.
 av.storage.victim=&ordinary;clockMs=1001;assert(!av.UpdateProtectionTarget());assert(av.attacks==1);
 ordinary.threatens=false;assert(av.UpdateProtectionTarget());assert(av.attacks==2);
 av.storage.casting=true;assert(!av.UpdateProtectionTarget());ordinary.player=false;av.storage.casting=false;av.storage.victim=&ordinary;assert(!av.UpdateProtectionTarget());
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d)/'test.cpp';exe=Path(d)/'test';p.write_text(prefix+'\n'.join(method(n) for n in ['RecoverySafe','UpdateStrandedRecovery','UpdateProtectionTarget'])+main)
 subprocess.run(['c++','-std=c++17','-I'+str(root/'src/game/PlayerBots'),str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PASS production recovery demand/protected reset/native refusal backoff/budget/AV protection current-target/casting/strategic guard')
