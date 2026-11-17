#ifndef MANGOS_SUPPLY_CATALOG_POLICY_H
#define MANGOS_SUPPLY_CATALOG_POLICY_H
#include <cstdint>
#include <string>
namespace SupplyCatalog
{
// Vanilla class/subclass numbers are the native 1.12 ItemPrototype schema.
inline unsigned KindLimit(std::string const& kind)
{
    if(kind=="equipment" || kind=="rare_boe")return 2;
    if(kind=="consumable" || kind=="container" || kind=="trade_goods" || kind=="ammunition" || kind=="quiver" || kind=="recipe")return 20;
    return 0;
}
inline bool CategoryMatches(std::string const& kind,unsigned itemClass,unsigned subclass,
                            unsigned quality,unsigned bonding,unsigned stack,unsigned inventory,unsigned slots)
{
    if(bonding!=0 && bonding!=2)return false; // NO_BIND or BIND_WHEN_EQUIPPED only
    if(kind=="consumable")return itemClass==0 && quality<=2;
    if(kind=="equipment" || kind=="rare_boe")
        return (itemClass==2 || itemClass==4) && bonding==2 && stack==1 && inventory>0 && inventory<29 &&
            (kind=="rare_boe" ? quality==4 : (quality==2 || quality==3));
    if(quality>3)return false; // epic goods need the explicit rare-BOE policy
    if(kind=="container")return itemClass==1 && subclass<4 && stack==1 && inventory==18 && slots>0 && slots<=36;
    if(kind=="trade_goods")return (itemClass==7 && subclass<4) || (itemClass==5 && subclass==0);
    if(kind=="ammunition")return itemClass==6 && (subclass==2 || subclass==3) && inventory==24;
    if(kind=="quiver")return itemClass==11 && (subclass==2 || subclass==3) && stack==1 && inventory==18 && slots>0 && slots<=36;
    if(kind=="recipe")return itemClass==9 && subclass<10 && stack==1 && inventory==0;
    return false;
}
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
