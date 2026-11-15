#ifndef PK_RECOVERY_POLICY_H
#define PK_RECOVERY_POLICY_H
#include <cstdint>
#include "WorldBotRouteRecovery.h"
namespace PKRecoveryPolicy {
struct FailureWindow {
 uint32_t since=0,map=0;bool tracking=false;WorldBotRouteRecovery::Point position{};
 void Observe(uint32_t currentMap,WorldBotRouteRecovery::Point const& here){
  if(tracking&&(map!=currentMap||WorldBotRouteRecovery::Changed(position,here,3))){since=0;tracking=false;}
 }
 void Failed(uint32_t now,uint32_t currentMap,WorldBotRouteRecovery::Point const& here){
  Observe(currentMap,here);if(!tracking){since=now;map=currentMap;position=here;tracking=true;}
 }
 void Clear(){since=0;tracking=false;}
};
inline bool DuelForfeitDue(uint32_t now,uint32_t& since,bool eligible,bool progress){
 if(!eligible){since=0;return false;}if(progress||!since){since=now;return false;}
 return uint32_t(now-since)>=60000;
}
// Physical failure time is independent of changing route goals and task sequences.
inline bool Stranded(bool failed, bool routeFailure, uint32_t since, uint32_t now,
                     uint32_t count, uint64_t lastEpoch, uint64_t epoch) {
 return failed && routeFailure && since && uint32_t(now-since)>=30000 && count<2 &&
        (!lastEpoch || (epoch>=lastEpoch && epoch-lastEpoch>=300));
}
}
#endif
