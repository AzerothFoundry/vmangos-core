#ifndef MANGOS_SUPPLY_CATALOG_H
#define MANGOS_SUPPLY_CATALOG_H
#include "SupplyCatalogPolicy.h"
#include "StrictJsonNumber.h"
#include <limits>
#include "Item.h"
#include <nlohmann/json.hpp>
#include <map>
#include <fstream>
#include <cstdio>
namespace SupplyCatalog
{
static_assert(ITEM_CLASS_CONTAINER==1 && ITEM_CLASS_WEAPON==2 && ITEM_CLASS_ARMOR==4 &&
              ITEM_CLASS_REAGENT==5 && ITEM_CLASS_PROJECTILE==6 && ITEM_CLASS_TRADE_GOODS==7 &&
              ITEM_CLASS_RECIPE==9 && ITEM_CLASS_QUIVER==11, "catalog policy must match native classes");
static_assert(ITEM_SUBCLASS_ARROW==2 && ITEM_SUBCLASS_BULLET==3 && ITEM_SUBCLASS_QUIVER==2 &&
              ITEM_SUBCLASS_AMMO_POUCH==3 && INVTYPE_BAG==18 && INVTYPE_AMMO==24,
              "catalog policy must match native subclass/slot schema");

// Only an operator-reviewed explicit allowlist enables finished goods and BOEs.
class Catalog
{
    std::map<uint32,Rule> rules;
    std::map<uint32,Usage> usage;
    std::string statePath;
public:
    bool Load(std::string const& config,std::string const& state)
    {
        rules.clear();usage.clear();kinds.clear();statePath=state;
        if(config.empty())return true;
        try
        {
            std::ifstream f(config);if(!f)return false;
            nlohmann::json j;f>>j;
            if(!j.at("items").is_array() || j.at("items").size()>512)return false;
            for(auto const& e:j.at("items"))
            {
                uint32 id=uint32(AuctionConfig::Unsigned(e.at("item"),std::numeric_limits<uint32>::max()));
                Rule r;r.maxGroups=unsigned(AuctionConfig::Unsigned(e.at("max_groups"),20));
                std::string kind=e.at("kind").get<std::string>();
                r.rare=kind=="rare_boe";
                if(!KindLimit(kind))return false;
                r.cooldownSeconds=e.count("cooldown_seconds")?unsigned(AuctionConfig::Unsigned(e.at("cooldown_seconds"),604800)):0;
                r.dailyLimit=e.count("daily_limit")?unsigned(AuctionConfig::Unsigned(e.at("daily_limit"),2)):0;
                if(!id || !r.maxGroups || r.maxGroups>KindLimit(kind) || (r.rare && (!r.cooldownSeconds || r.cooldownSeconds>604800 || !r.dailyLimit || r.dailyLimit>2)))return false;
                if(!rules.emplace(id,r).second)return false;
                kinds[id]=kind;
            }
            std::ifstream sf(state);
            if(sf)
            {
                nlohmann::json s;sf>>s;
                if(!s.at("usage").is_array() || s.at("usage").size()>512)return false;
                for(auto const& e:s.at("usage"))
                {
                    Usage u;u.last=int64_t(AuctionConfig::Unsigned(e.at("last"),std::numeric_limits<int64_t>::max()));
                    u.day=int64_t(AuctionConfig::Unsigned(e.at("day"),std::numeric_limits<int64_t>::max()));
                    u.count=unsigned(AuctionConfig::Unsigned(e.at("count"),2));
                    uint32 id=uint32(AuctionConfig::Unsigned(e.at("item"),std::numeric_limits<uint32>::max()));
                    if(!id || !usage.emplace(id,u).second)return false;
                }
            }
            else if(!rules.empty())
            {
                // Initial state must be explicitly provisioned; losing rare limits fails closed.
                return false;
            }
            return true;
        }
        catch(...){return false;}
    }
    bool Allows(ItemPrototype const* p,unsigned stack,unsigned target) const
    {
        if(!p)return false;
        auto i=rules.find(p->ItemId);if(i==rules.end())return false;
        if(p->HasExtraFlag(ITEM_EXTRA_NOT_OBTAINABLE) || p->StartQuest || p->MaxCount || (p->Flags&(ITEM_FLAG_NO_PICKUP|ITEM_FLAG_CONJURED|ITEM_FLAG_DEPRECATED|ITEM_FLAG_UNIQUE_EQUIPPED)) || (p->Bonding!=NO_BIND && p->Bonding!=BIND_WHEN_EQUIPPED))return false;
        if(!stack || stack>p->GetMaxStackSize() || !target || target>i->second.maxGroups)return false;
        auto const& kind=kinds.at(p->ItemId);
        return CategoryMatches(kind,p->Class,p->SubClass,p->Quality,p->Bonding,stack,p->InventoryType,p->ContainerSlots);
    }
    bool MayAdd(uint32 id,int64_t now,unsigned pending) const
    {
        auto r=rules.find(id);if(r==rules.end())return true;
        auto u=usage.find(id);return CanAdd(r->second,u==usage.end()?Usage{}:u->second,now,pending);
    }
    void RecordAdded(uint32 id,int64_t now,unsigned count)
    {
        auto r=rules.find(id);if(r!=rules.end() && r->second.rare)Added(usage[id],now,count);
    }
    bool Save() const
    {
        if(rules.empty())return true;
        nlohmann::json j;j["usage"]=nlohmann::json::array();
        for(auto const& e:usage)j["usage"].push_back({{"item",e.first},{"last",e.second.last},{"day",e.second.day},{"count",e.second.count}});
        std::string tmp=statePath+".tmp";std::ofstream f(tmp);if(!f)return false;f<<j.dump(2)<<'\n';f.close();return bool(f)&&std::rename(tmp.c_str(),statePath.c_str())==0;
    }
private:
    std::map<uint32,std::string> kinds;
};
inline bool Prepare(Item& item)
{
    if(!item.GetProto()->RandomProperty)return true;
    int32 property=Item::GenerateItemRandomPropertyId(item.GetEntry());
    if(!property)return false;
    item.SetItemRandomProperties(property);return true;
}
}
#endif
