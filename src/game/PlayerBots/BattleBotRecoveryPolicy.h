#ifndef BATTLE_BOT_RECOVERY_POLICY_H
#define BATTLE_BOT_RECOVERY_POLICY_H
#include <cstdint>
namespace BattleBotRecoveryPolicy {
struct State {
 uint32_t instance=0,since=0,lastFailure=0,lastRecovery=0,lastAttempt=0;unsigned failures=0,recoveries=0;bool tracking=false,recovered=false,attempted=false;
 void ResetObservation(){tracking=false;since=lastFailure=0;failures=0;}
 void Observe(uint32_t id,bool safe,bool progress){if(instance!=id){*this=State{};instance=id;}if(!safe||progress)ResetObservation();}
 void Failed(uint32_t now){if(!tracking){tracking=true;since=now;}if(!failures||uint32_t(now-lastFailure)>=5000){++failures;lastFailure=now;}}
 bool Due(uint32_t now) const{return tracking&&failures>=3&&uint32_t(now-since)>=30000&&uint32_t(now-lastFailure)<=10000&&(!attempted||uint32_t(now-lastAttempt)>=10000)&&recoveries<2&&(!recovered||uint32_t(now-lastRecovery)>=300000);}
 void Attempt(uint32_t now){attempted=true;lastAttempt=now;}
 void Recovered(uint32_t now){++recoveries;recovered=true;lastRecovery=now;ResetObservation();}
};
}
#endif
