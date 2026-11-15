#include "PartyBotEngagementPolicy.h"
#include <cassert>
int main(){
 using namespace PartyBotEngagementPolicy;
 // Combat resurrection: actor itself is not yet in combat, party is still fighting.
 assert(Combat(false,true));assert(Combat(true,false));assert(!Combat(false,false));
 assert(Regroup(true,true,false,false,false,false));
 assert(!Regroup(true,true,true,false,false,false)); // Preserve live heals.
 assert(!Regroup(true,true,false,true,false,false));
 assert(!Regroup(true,true,false,false,true,false)); // Mechanic/external movement.
 assert(!Regroup(true,false,false,false,false,false)); // Random remote damage is not pursuit.
 assert(!Regroup(true,true,false,false,false,true));
 assert(!Regroup(false,true,false,false,false,false)); // Tanks never flee their assignment.
 assert(TotemLeaving(false,true,true));assert(!TotemLeaving(true,true,true));
 assert(!TotemLeaving(false,false,true));assert(!TotemLeaving(false,true,false));
 assert(RescueTier(true,false)<RescueTier(false,true));
 assert(RescueTier(false,true)<RescueTier(false,false));
}
