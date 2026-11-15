#ifndef WORLD_BOT_ZONE_POLICY_H
#define WORLD_BOT_ZONE_POLICY_H
#include <string>
namespace WorldBotZonePolicy {
inline bool Valid(unsigned zone,unsigned map,unsigned low,unsigned high,bool grinding){
 return !zone || (grinding&&map==0&&((zone==45&&low==31&&high==39)||(zone==267&&low>=21&&low<=25&&high==29)));
}
inline bool Camp(unsigned zone,unsigned candidate){return !zone||zone==candidate;}
inline bool Retire(unsigned zone,unsigned level,unsigned high){return zone&&level>high;}
inline std::string Slot(unsigned zone,std::string const& id,std::string const& ordinary){return zone?"zone:"+std::to_string(zone)+":"+id:ordinary;}
}
#endif
