#ifndef MANGOS_SUPPLY_CATALOG_POLICY_H
#define MANGOS_SUPPLY_CATALOG_POLICY_H
#include <cstdint>
namespace SupplyCatalog
{
struct Rule
{
    unsigned maxGroups=0;
    unsigned cooldownSeconds=0;
    unsigned dailyLimit=0;
    bool rare=false;
};
struct Usage { int64_t last=0, day=-1; unsigned count=0; };
inline bool CanAdd(Rule const& r,Usage const& u,int64_t now,unsigned pending)
{
    if(!r.rare)return true;
    if(now<0 || (u.last && now<u.last+int64_t(r.cooldownSeconds)))return false;
    unsigned used=u.day==now/86400 ? u.count:0;
    return pending<r.dailyLimit && used<r.dailyLimit-pending;
}
inline void Added(Usage& u,int64_t now,unsigned count)
{
    if(u.day!=now/86400){u.day=now/86400;u.count=0;}
    u.last=now;u.count+=count;
}
}
#endif
