#ifndef PK_RECOVERY_POLICY_H
#define PK_RECOVERY_POLICY_H
#include <cstdint>
#include <limits>
#include "WorldBotRouteRecovery.h"
namespace PKRecoveryPolicy {
// Probe collision from just above the expected support, never above a room's roof.
// Terrain can lie above an interior; it is a candidate, not an unconditional max.
inline float SupportFloor(float expected,float terrain,float collision,float dynamic){
 float best=std::numeric_limits<float>::quiet_NaN();
 if(!std::isfinite(expected))return best;
 for(float candidate:{terrain,collision,dynamic})
  if(std::isfinite(candidate)&&candidate<=expected+.5f&&std::fabs(candidate-expected)<=2.f&&(!std::isfinite(best)||std::fabs(candidate-expected)<std::fabs(best-expected)))best=candidate;
 return best;
}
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
