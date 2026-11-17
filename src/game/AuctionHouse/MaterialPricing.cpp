#include "MaterialPricing.h"
#include "MaterialSellers.h"
#include "MaterialPricingPolicy.h"
#include "StrictJsonNumber.h"
#include "AuctionHouseMgr.h"
#include "Config/Config.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "Log.h"
#include "Database/DatabaseEnv.h"
#include <memory>
#include <nlohmann/json.hpp>
#include <fstream>
#include <map>
#include <set>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <vector>
#include <cerrno>
#include <sys/stat.h>
namespace MaterialPricing {
namespace {
using J=nlohmann::json;
uint64_t Integer(J const& value,uint64_t minimum,uint64_t maximum) {
    uint64_t number=AuctionConfig::Unsigned(value,maximum);
    if(number<minimum)throw std::runtime_error("integer below minimum");
    return number;
}
MaterialPricingPolicy::Limits limits;
struct State { unsigned basePrice=0, stack=1; double multiplier=1, ewma=0, exposure=0; double groups=0, units=0; time_t updated=0, lastSale=0; };
std::map<std::string,State> states;
J config;
bool loaded=false, enabled=true, healthy=true;
time_t lastTick=0;
struct Pending { J event; unsigned itemGuid,bidder,auction; time_t staged; };
std::vector<Pending> pending;
std::string path;
std::string Key(uint32_t item,uint32_t house) { return std::to_string(house)+":"+std::to_string(item); }
void Save() {
    J out=J::object();
    for(auto const& p:states) { auto const& s=p.second; out[p.first]={{"base_price",s.basePrice},{"stack",s.stack},{"multiplier",s.multiplier},{"ewma",s.ewma},{"exposure",s.exposure},{"groups",s.groups},{"units",s.units},{"updated",s.updated},{"last_sale",s.lastSale}}; }
    J waiting=J::array();for(auto const& p:pending)waiting.push_back({{"event",p.event},{"item_guid",p.itemGuid},{"bidder",p.bidder},{"auction",p.auction},{"staged",p.staged}});
    std::ofstream f(path+".tmp"); f<<J({{"states",out},{"pending",waiting}}).dump(2); f.close();
    if(!f || std::rename((path+".tmp").c_str(),path.c_str())!=0) { healthy=false; sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialPricing: atomic state save failed; pricing disabled"); }
}
void Load() {
    if(loaded)return; loaded=true;
    try {
        std::string configPath=sConfig.GetStringDefault("MaterialSupply.PricingFile","material-pricing.json");
        struct stat info{};
        bool configExists=stat(configPath.c_str(),&info)==0;
        if(!configExists && errno!=ENOENT)throw std::runtime_error("pricing config inaccessible");
        std::ifstream f(configPath);
        if(configExists && !f)throw std::runtime_error("pricing config unreadable");
        config=J::object();
        if(f)f>>config;
        enabled=config.value("enabled",true);
        if(!enabled)return;
        path=config.value("state_file",std::string("material-pricing-state.json"));
        config.value("observations_file",std::string("material-pricing-events.jsonl"));
        limits.increasePercent=config.value("max_increase_percent",.10);
        limits.decreasePercent=config.value("max_decrease_percent",.05);
        limits.increaseCopper=unsigned(Integer(config.value("max_increase_copper_per_unit",J(10000)),1,100000000));
        limits.decreaseCopper=unsigned(Integer(config.value("max_decrease_copper_per_unit",J(5000)),1,100000000));
        if(!std::isfinite(limits.increasePercent)||limits.increasePercent<=0||limits.increasePercent>1 ||
           !std::isfinite(limits.decreasePercent)||limits.decreasePercent<=0||limits.decreasePercent>1)
            throw std::runtime_error("invalid adjustment limits");
        double agentWeight=config.value("agent_weight",0.);
        if(!std::isfinite(agentWeight)||agentWeight<0||agentWeight>1)throw std::runtime_error("invalid agent weight");
        if(config.contains("min_samples"))Integer(config.at("min_samples"),2,1000000);
        for(char const* key:{"agent_guids","system_seller_guids"}) {
            if(!config.contains(key))continue;
            if(!config.at(key).is_array()||config.at(key).size()>10000)throw std::runtime_error("invalid GUID array");
            for(auto const& guid:config.at(key))Integer(guid,1,std::numeric_limits<unsigned>::max());
        }
        double floor=config.value("floor_multiplier",.5), ceiling=config.value("ceiling_multiplier",3.);
        if(!std::isfinite(floor)||!std::isfinite(ceiling)||floor<=0||floor>1||ceiling<1||ceiling>100||config.value("min_samples",5u)<2||(!std::isfinite(config.value("target_units_per_exposed_unit_hour",.02))||config.value("target_units_per_exposed_unit_hour",.02)<=0))throw std::runtime_error("invalid bounds");
        bool stateExists=stat(path.c_str(),&info)==0;
        if(!stateExists && errno!=ENOENT)throw std::runtime_error("pricing state inaccessible");
        std::ifstream state(path);
        if(!state){if(stateExists)throw std::runtime_error("pricing state unreadable");return;}
        J j;state>>j;
        if(!j.is_object())throw std::runtime_error("state must be object");
        auto waiting=j.value("pending",J::array());
        if(!waiting.is_array()||waiting.size()>100000)throw std::runtime_error("invalid pending array");
        uint64_t maximumTime=uint64_t(time(nullptr))+86400;
        for(auto const& p:waiting) {
            J event=p.at("event");
            if(!event.is_object()||event.value("event",std::string())!="sold")throw std::runtime_error("invalid pending event");
            for(char const* key:{"item","house","units","auction"})Integer(event.at(key),1,std::numeric_limits<unsigned>::max());
            Integer(event.at("time"),0,maximumTime);Integer(p.at("staged"),0,maximumTime);
            for(char const* key:{"item_guid","bidder","auction"})Integer(p.at(key),1,std::numeric_limits<unsigned>::max());
            if(event.at("auction")!=p.at("auction"))throw std::runtime_error("mismatched pending auction");
            double weight=event.at("weight"), exposure=event.at("pending_exposure_unit_hours");
            if(!std::isfinite(weight)||weight<0||weight>1||!std::isfinite(exposure)||exposure<0||exposure>1e15)throw std::runtime_error("invalid pending sale");
            pending.push_back({event,p.at("item_guid"),p.at("bidder"),p.at("auction"),p.at("staged")});
        }
        if(j.contains("states"))j=j.at("states");
        if(!j.is_object()||j.size()>100000)throw std::runtime_error("invalid states object");
        for(auto it=j.begin();it!=j.end();++it) { auto v=it.value(); State s; s.basePrice=unsigned(Integer(v.value("base_price",J(0)),0,100000000)); s.stack=unsigned(Integer(v.value("stack",J(1)),1,1000000)); s.multiplier=v.at("multiplier"); s.ewma=v.at("ewma"); s.exposure=v.at("exposure"); s.groups=v.at("groups");s.units=v.at("units");s.updated=time_t(Integer(v.at("updated"),0,maximumTime));s.lastSale=time_t(Integer(v.at("last_sale"),0,maximumTime));
            if(!std::isfinite(s.multiplier)||s.multiplier<floor||s.multiplier>ceiling||!std::isfinite(s.ewma)||s.ewma<0||!std::isfinite(s.exposure)||s.exposure<0||!std::isfinite(s.units)||s.units<0||!std::isfinite(s.groups)||s.groups<0||s.groups>1e9||s.units>1e15||s.exposure>1e15||s.ewma>1e15)throw std::runtime_error("invalid state");
            std::string key=it.key();size_t colon=key.find(':');
            if(colon==std::string::npos||colon==0||colon+1>=key.size()||key.find_first_not_of("0123456789:")!=std::string::npos||key.find(':',colon+1)!=std::string::npos||(std::stoull(key.substr(colon+1))>std::numeric_limits<unsigned>::max()||std::stoull(key.substr(0,colon))>std::numeric_limits<unsigned>::max()))throw std::runtime_error("invalid pricing key");
            states.emplace(key,s); }
    } catch(std::exception const& e) { healthy=false; sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialPricing: invalid configuration/state: %s",e.what()); }
}
}
void Tick(time_t now) {
    Load();if(!enabled||!healthy||!MaterialSellers::EnsureValidated())return;
    // Native mail operations are asynchronous. Require actual buyer asset transfer,
    // in addition to the native sold hook, before admitting demand observations.
    for(auto it=pending.begin();it!=pending.end();) {
        std::unique_ptr<QueryResult> proof(CharacterDatabase.PQuery(
            "SELECT 1 WHERE NOT EXISTS (SELECT 1 FROM auction WHERE id=%u) AND (EXISTS (SELECT 1 FROM mail_items WHERE item_guid=%u AND receiver_guid=%u) OR EXISTS (SELECT 1 FROM character_inventory WHERE item_guid=%u AND guid=%u))",
            it->auction,it->itemGuid,it->bidder,it->itemGuid,it->bidder));
        if(!proof) { if(now-it->staged>86400)it=pending.erase(it);else ++it;continue; }
        J e=it->event;
        double weight=e.at("weight");
        states[Key(e.at("item").get<unsigned>(),e.at("house").get<unsigned>())].exposure+=e.at("pending_exposure_unit_hours").get<double>();
        if(weight>0) { auto& state=states[Key(e.at("item").get<unsigned>(),e.at("house").get<unsigned>())];state.groups+=weight;state.units+=e.at("units").get<unsigned>()*weight;state.lastSale=e.at("time"); }
        it=pending.erase(it);
        // Persist application and removal together before emitting the audit record.
        // A crash can lose an audit line, but can never replay counted demand.
        Save();if(!healthy)return;
        std::ofstream log(config.value("observations_file",std::string("material-pricing-events.jsonl")),std::ios::app);
        log<<e.dump()<<'\n';log.close();if(!log){healthy=false;return;}
    }
    // Reconstruct actual live exposure after restart; downtime is never exposure.
    time_t previousTick=lastTick; lastTick=now;
    std::set<AuctionHouseObject*> seen;
    for(unsigned faction:{55u,29u,120u}) { auto entry=sAuctionMgr.GetAuctionHouseEntry(faction);auto house=entry?sAuctionMgr.GetAuctionsMap(entry):nullptr;
        if(!house||!seen.insert(house).second)continue;
        for(auto const& p:*house->GetAuctions()) { auto a=p.second;if(!MaterialSellers::Contains(a->owner)||a->expireTime<=now)continue;auto item=sAuctionMgr.GetAItem(a->itemGuidLow);if(!item)continue;
            auto& s=states[Key(a->itemTemplate,a->GetHouseId())];s.exposure+=item->GetCount()*double(previousTick?std::max<time_t>(0,now-std::max(previousTick,a->depositTime)):0)/3600.;if(!s.updated)s.updated=now;
        }
    }
    for(auto& p:states) { auto& s=p.second; if(!s.updated)s.updated=now;if(now-s.updated<1800)continue;
        double dt=now-s.updated;
        // No exposure means no evidence: do not reduce prices while supply was absent.
        if(s.exposure>0 && s.basePrice>0) { double rate=s.units/s.exposure; s.ewma=MaterialPricingPolicy::Ewma(s.ewma,rate,dt,3600.);
            unsigned itemId=unsigned(std::stoul(p.first.substr(p.first.find(':')+1)));
            auto proto=sObjectMgr.GetItemPrototype(itemId);
            bool rare=proto && proto->Quality==ITEM_QUALITY_EPIC;
            bool noDemand=s.groups==0;
            if(rare && s.groups<config.value("min_samples",5u)) { /* Hold: insufficient evidence must not force an unbounded reset. */ }
            else {
                auto stackLimits=limits;
                stackLimits.increaseCopper*=s.stack;
                stackLimits.decreaseCopper*=s.stack;
                s.multiplier=MaterialPricingPolicy::Adjust(s.multiplier,s.ewma,config.value("target_units_per_exposed_unit_hour",.02),unsigned(s.groups),config.value("min_samples",5u),noDemand,config.value("floor_multiplier",.5),config.value("ceiling_multiplier",3.),s.basePrice,stackLimits); } }
        s.groups=0;s.units=0;s.exposure=0;s.updated=now;
    }
    Save();
}
void SetBaseline(uint32_t item,uint32_t house,uint32_t base,uint32_t stack,time_t now) {
    Load();if(!enabled||!healthy||!MaterialSellers::EnsureValidated())return;
    auto& s=states[Key(item,house)];s.basePrice=base;s.stack=stack;if(!s.updated)s.updated=now;
}
uint32_t ListingPrice(uint32_t item,uint32_t house,uint32_t base,time_t now) {
    Load();if(!enabled||!healthy)return base;
    auto& s=states[Key(item,house)];if(!s.updated)s.updated=now;
    return uint32_t(std::max(1.,std::min(double(std::numeric_limits<uint32_t>::max()),std::ceil(base*s.multiplier-1e-7))));
}
void Listed(uint32_t,uint32_t,uint32_t,time_t) { /* exposure comes from live auctions in Tick */ }
void ObserveSale(AuctionEntry const* a,bool expired) {
    Load();if(!enabled||!healthy||!a||!MaterialSellers::EnsureValidated()||!MaterialSellers::Contains(a->owner))return;
    auto item=sAuctionMgr.GetAItem(a->itemGuidLow);if(!item)return;
    time_t now=time(nullptr);bool agent=false;
    Player* buyer=sObjectMgr.GetPlayer(ObjectGuid(HIGHGUID_PLAYER,a->bidder));if(buyer)agent=buyer->IsBot();
    for(auto const& guid:config.value("agent_guids",std::vector<unsigned>{}))if(guid==a->bidder)agent=true;
    bool own=MaterialSellers::Contains(a->bidder);
    for(auto const& guid:config.value("system_seller_guids",std::vector<unsigned>{}))if(guid==a->bidder)own=true;
    double weight=agent?config.value("agent_weight",0.):1.;weight=std::max(0.,std::min(1.,weight));
    J event={{"time",now},{"auction",a->Id},{"item",a->itemTemplate},{"house",a->GetHouseId()},{"units",item->GetCount()},{"event",expired?"expired":"sold"},{"agent",agent},{"weight",own?0:weight},{"exposure_seconds",std::max<time_t>(0,now-a->depositTime)}};
    event["pending_exposure_unit_hours"]=item->GetCount()*double(lastTick?std::max<time_t>(0,now-std::max(lastTick,a->depositTime)):0)/3600.;
    if(!expired) {
        // One auction ID is observed once even if a native call is retried.
        if(std::none_of(pending.begin(),pending.end(),[a](Pending const& p){return p.auction==a->Id;}))pending.push_back({event,item->GetGUIDLow(),a->bidder,a->Id,now});
        Save();
    } else {
        // Removal drops this auction from the next live scan. Account the tail once.
        states[Key(a->itemTemplate,a->GetHouseId())].exposure+=event["pending_exposure_unit_hours"].get<double>();
        Save();if(!healthy)return;
        std::ofstream log(config.value("observations_file",std::string("material-pricing-events.jsonl")),std::ios::app);
        log<<event.dump()<<'\n';log.close();if(!log)healthy=false;
    }
}
}
