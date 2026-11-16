#pragma once
#include "WorldBotRouteRecovery.h"
namespace TowerGraveRecoveryPolicy {
struct State {
 unsigned failures=0,recoveries=0;uint32_t since=0,lastFailure=0,lastAttempt=0,lastRecovery=0,window=0;
 bool tracking=false,attempted=false,recovered=false;WorldBotRouteRecovery::Point origin{};
 void Reset(){tracking=false;failures=0;since=lastFailure=0;}
 void Observe(uint32_t now,bool safe,WorldBotRouteRecovery::Point const& position,bool failed,uint32_t stamp){
  if(!safe){Reset();return;}
  if(tracking&&WorldBotRouteRecovery::Changed(origin,position,3))Reset();
  if(!failed)return;
  if(!tracking){tracking=true;origin=position;since=now;}
  if(stamp!=lastFailure){lastFailure=stamp;++failures;}
 }
 bool Due(uint32_t now)const{return tracking&&failures>=3&&uint32_t(now-since)>=30000&&uint32_t(now-lastFailure)<=10000&&(!attempted||uint32_t(now-lastAttempt)>=10000)&&(!recovered||uint32_t(now-lastRecovery)>=300000)&&(recoveries<3||uint32_t(now-window)>=3600000);}
 void Attempt(uint32_t now){attempted=true;lastAttempt=now;}
 void Recovered(uint32_t now){if(!recovered||uint32_t(now-window)>=3600000){window=now;recoveries=0;}++recoveries;recovered=true;lastRecovery=now;Reset();}
};
}
