#ifndef BG_FILL_LIFECYCLE_H
#define BG_FILL_LIFECYCLE_H
#include <array>
#include <cstdint>
#include <vector>
namespace BgFillLifecycle {
// Client ids are allocated independently for every (type, bracket).
struct InstanceIdentity {uint32_t type,bracket,client,internal;bool joinable;};
inline uint32_t ResolveDesiredInstance(uint32_t type,uint32_t bracket,uint32_t client,
                                     std::vector<InstanceIdentity> const& instances)
{
    if(!client)return 0;
    uint32_t found=0;
    for(auto const& bg:instances)if(bg.type==type && bg.bracket==bracket && bg.client==client && bg.joinable){
        if(found && found!=bg.internal)return 0; // ambiguous domain fails closed
        found=bg.internal;
    }
    return found;
}
struct Location {
    bool sameQueue=false,sameBracket=false,cancelled=false,requestMember=false;
    uint32_t currentInstance=0,invitedInstance=0,desiredInstance=0;
};
inline bool PendingFor(uint32_t bound,Location const& h)
{
    if(!h.sameQueue || !h.sameBracket || h.cancelled || h.currentInstance)return false;
    if(bound) return h.invitedInstance ? h.invitedInstance==bound : (h.desiredInstance==bound || (h.requestMember && !h.desiredInstance));
    return !h.invitedInstance && !h.desiredInstance;
}
struct Population {
    uint32_t target=0;bool ended=false;
    std::array<uint32_t,2> humans{{0,0}},pending{{0,0}},foreignBots{{0,0}},ownBots{{0,0}};
};
struct Plan { bool cleanup=false;std::array<uint32_t,2> budget{{0,0}},retire{{0,0}},add{{0,0}}; };
inline Plan Decide(Population const& p)
{
    Plan out;
    out.cleanup=p.ended || !(p.humans[0]+p.humans[1]+p.pending[0]+p.pending[1]);
    if(out.cleanup)return out;
    for(unsigned t=0;t<2;++t){
        uint64_t reserved=uint64_t(p.humans[t])+p.pending[t]+p.foreignBots[t];
        out.budget[t]=reserved>=p.target?0:p.target-uint32_t(reserved);
        out.retire[t]=p.ownBots[t]>out.budget[t]?1:0;
        out.add[t]=p.ownBots[t]<out.budget[t]?1:0;
    }
    return out;
}
}
#endif
