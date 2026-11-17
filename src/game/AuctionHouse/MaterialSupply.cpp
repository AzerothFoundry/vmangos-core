#include "MaterialSupply.h"
#include "MaterialSupplyPolicy.h"
#include "MaterialSellers.h"
#include "LegacyAuctionDistribution.h"
#include "SupplyCatalog.h"
#include "MaterialPricing.h"
#include "AuctionPriceSafety.h"
#include <cmath>
#include <nlohmann/json.hpp>
#include <map>
#include <cstdio>
#include <cerrno>
#include <sys/stat.h>
#include "AuctionHouseMgr.h"
#include "DBCStores.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "World.h"
#include "Database/DatabaseEnv.h"
#include "Config/Config.h"
#include "Log.h"
#include <fstream>
#include <sstream>
#include <set>
#include <vector>
#include <chrono>
#include <limits>
#include <memory>
#include <algorithm>
#include <cctype>

namespace MaterialSupply
{
namespace
{
struct Row { uint32 item,stack,target,price,low; };
std::set<uint32> const war = {2840,3576,3575,3860,12359,2447,8831,8836,4625,3820,2318,2319,4234,4304,8170,1251,3530,6450,8544,14529,5095,6887,12209,12210,13935};
std::map<std::string,bool> refill;
std::set<std::string> observed;
std::set<std::string> startupQueue;
std::string statePath;
SupplyCatalog::Catalog catalog;
bool LoadState(std::string const& path)
{
    if(statePath==path)return true;
    struct stat info{};
    bool exists=stat(path.c_str(),&info)==0;
    if(!exists && errno!=ENOENT)return false;
    std::ifstream f(path);nlohmann::json data;
    if(exists && !f)return false;
    if(f){try {f>>data;if(!data.is_object())return false;for(auto const& x:data.items()){if(!x.value().is_boolean())return false;}}catch(...){return false;}}
    refill.clear();observed.clear();startupQueue.clear();if(!data.is_null())for(auto const& x:data.items())refill[x.key()]=x.value().get<bool>();
    statePath=path;return true;
}
bool SaveState()
{
    std::string tmp=statePath+".tmp";
    std::ofstream f(tmp,std::ios::trunc);if(!f)return false;
    f<<nlohmann::json(refill).dump(2)<<'\n';f.close();
    return bool(f)&&std::rename(tmp.c_str(),statePath.c_str())==0;
}
// Explicit vanilla material whitelist. IDs alone do not bypass active-patch prototypes.
std::set<uint32> const allowed = {
2589,2592,4306,4338,14047,14256, // cloth
2318,2319,4234,4304,8170,4231,4232,4235,8169,15410,15412,15414,15415, // leather/hides/scales
2770,2771,2772,2775,2776,3858,7911,10620, // ores
2840,2841,2842,3575,3576,3577,3859,3860,6037,12359,12360, // bars
2835,2836,2838,7912,12365, // stones
765,785,2447,2449,2450,2452,2453,3355,3356,3357,3358,3369,3818,3819,3820,3821,4625,8153,8831,8836,8838,8839,8845,8846,13463,13464,13465,13466,13467,13468,
10938,10939,10940,10978,10998,11082,11083,11084,11134,11135,11137,11138,11139,11174,11175,11176,11177,11178,14343,14344,16202,16203,16204,20725,
7067,7068,7069,7070,7075,7076,7077,7078,7079,7080,7081,7082,7972,12803,12808 // elemental/essences
};
bool Number(std::string const& text,uint32& result)
{
    std::string s=text;
    s.erase(std::remove_if(s.begin(),s.end(),[](unsigned char c){return std::isspace(c);}),s.end());
    if(s.empty() || s.size()>10 || s.find_first_not_of("0123456789")!=std::string::npos)return false;
    unsigned long long n=std::stoull(s);
    if(n>std::numeric_limits<uint32>::max())return false;
    result=uint32(n);return true;
}
bool ReadRows(std::string const& path,std::vector<Row>& rows)
{
    std::ifstream file(path);if(!file)return false;
    std::string line;std::set<uint32> seen;
    while(std::getline(file,line))
    {
        if(line.size()>512)return false;
        line=line.substr(0,line.find('#'));
        if(line.find_first_not_of(" \r\t")==std::string::npos)continue;
        auto commas=std::count(line.begin(),line.end(),',');if(commas!=3 && commas!=4)return false;
        std::replace(line.begin(),line.end(),',',' ');
        std::istringstream input(line);std::string a,b,c,d,e,extra;
        Row r{};
        if(!(input>>a>>b>>c>>d) || !Number(a,r.item) || !Number(b,r.stack) || !Number(c,r.target) || !Number(d,r.price))return false;
        r.low=r.target;if(commas==4 && (!(input>>e)||!Number(e,r.low)))return false;if(input>>extra)return false;
        ItemPrototype const* proto=sObjectMgr.GetItemPrototype(r.item);
        if((!allowed.count(r.item) && !war.count(r.item) && !catalog.Allows(proto,r.stack,r.target)) || !seen.insert(r.item).second || !proto || (!war.count(r.item) && proto->Class!=ITEM_CLASS_TRADE_GOODS && proto->Class!=ITEM_CLASS_REAGENT && !catalog.Allows(proto,r.stack,r.target)) || (proto->HasExtraFlag(ITEM_EXTRA_NOT_OBTAINABLE) || (proto->Bonding!=NO_BIND && proto->Bonding!=BIND_WHEN_EQUIPPED) || proto->StartQuest || proto->MaxCount || proto->Flags & (ITEM_FLAG_CONJURED|ITEM_FLAG_DEPRECATED|ITEM_FLAG_NO_PICKUP|ITEM_FLAG_UNIQUE_EQUIPPED)) || !r.stack || r.stack>proto->GetMaxStackSize() || !r.target || r.target>(war.count(r.item)?80u:20u) || !r.low || r.low>r.target || !r.price || r.price>100000000 || rows.size()>=512)return false;
        rows.push_back(r);
    }
    return file.eof() && !rows.empty();
}
std::string PendingDistributionPath()
{
    return sConfig.GetStringDefault("MaterialSupply.RedistributionAuditFile","material-redistribution.jsonl")+".pending.json";
}
bool LegacyDatabaseMatches(AuctionEntry const& a,uint32 owner,uint32 itemOwner)
{
    std::unique_ptr<QueryResult> row(CharacterDatabase.PQuery(
        "SELECT 1 FROM auction a JOIN item_instance i ON i.guid=a.item_guid WHERE a.id=%u AND a.item_guid=%u AND a.item_id=%u AND a.house_id=%u AND a.seller_guid=%u AND i.owner_guid=%u AND a.buyer_guid=0 AND a.last_bid=0 AND a.start_bid=%u AND a.buyout_price=%u AND a.expire_time=%llu AND a.deposit=%u",
        a.Id,a.itemGuidLow,a.itemTemplate,a.GetHouseId(),owner,itemOwner,a.startbid,a.buyout,static_cast<unsigned long long>(a.expireTime),a.deposit));
    return bool(row);
}
bool RecoverDistribution(std::vector<AuctionHouseObject*> const* houses)
{
    auto path=PendingDistributionPath();struct stat info{};
    if(stat(path.c_str(),&info)!=0)return errno==ENOENT;
    try {
        if(info.st_size<=0 || info.st_size>131072)throw std::runtime_error("invalid recovery file size");
        if(!MaterialSellers::EnsureValidated())throw std::runtime_error("seller identities unavailable for recovery");
        std::ifstream f(path);if(!f)throw std::runtime_error("recovery journal unreadable");
        nlohmann::json journal;f>>journal;
        if(!journal.is_array() || journal.empty() || journal.size()>25)throw std::runtime_error("invalid recovery entries");
        struct Recovery {AuctionEntry original;uint32 destination,account;AuctionEntry* live=nullptr;Item* item=nullptr;};
        std::vector<Recovery> entries;std::set<uint32> ids;
        for(auto const& value:journal) {
            auto number=[&](char const* key,uint64 max=UINT32_MAX){return AuctionConfig::Unsigned(value.at(key),max);};
            Recovery r{};r.original.Id=uint32(number("auction"));r.original.itemGuidLow=uint32(number("item_guid"));
            r.original.itemTemplate=uint32(number("item"));r.original.startbid=uint32(number("start_bid"));r.original.buyout=uint32(number("buyout"));r.original.deposit=uint32(number("deposit"));
            r.original.expireTime=time_t(number("expiry",uint64(std::numeric_limits<time_t>::max())));
            uint32 house=uint32(number("house"));r.original.auctionHouseEntry=sAuctionHouseStore.LookupEntry(house);
            r.destination=uint32(number("new_owner"));r.account=uint32(number("old_account"));
            r.original.owner=uint32(number("old_owner"));r.original.ownerAccount=r.account;
            if(!r.original.Id || !r.original.itemGuidLow || !r.original.itemTemplate || r.original.owner!=43 || !r.account || !r.original.auctionHouseEntry || !r.destination || r.destination==43 || !MaterialSellers::Contains(r.destination) || !ids.insert(r.original.Id).second)throw std::runtime_error("invalid recovery identity");
            std::unique_ptr<QueryResult> account(CharacterDatabase.PQuery("SELECT 1 FROM characters WHERE guid=43 AND account=%u AND deleted_time IS NULL",r.account));
            if(!account)throw std::runtime_error("legacy account changed");
            bool recognizable=false;
            for(uint32 owner:{43u,r.destination})for(uint32 itemOwner:{43u,r.destination})if(LegacyDatabaseMatches(r.original,owner,itemOwner))recognizable=true;
            if(!recognizable)throw std::runtime_error("recovery row missing, bid or immutable fields changed; manual recovery required");
            if(houses) {
                for(auto h:*houses) {auto it=h->GetAuctions()->find(r.original.Id);if(it!=h->GetAuctions()->end())r.live=it->second;}
                r.item=sAuctionMgr.GetAItem(r.original.itemGuidLow);
                if(!r.live || !r.item || !LegacyAuctionDistribution::RecoveryCompatible(*r.live,r.original,43,r.destination) || !LegacyAuctionDistribution::MemoryOwnerCompatible(r.item->GetOwnerGuid(),ObjectGuid(HIGHGUID_PLAYER,uint32(43)),ObjectGuid(HIGHGUID_PLAYER,r.destination)))throw std::runtime_error("live recovery state changed; manual recovery required");
            }
            entries.push_back(r);
        }
        // Every entry is validated before restoring any. Repeating this repair after
        // a crash is safe: either original/destination owner is accepted independently.
        for(auto& r:entries) {
            CharacterDatabase.DirectPExecute("UPDATE auction SET seller_guid=43 WHERE id=%u AND item_guid=%u AND seller_guid IN (43,%u) AND buyer_guid=0 AND last_bid=0",r.original.Id,r.original.itemGuidLow,r.destination);
            CharacterDatabase.DirectPExecute("UPDATE item_instance SET owner_guid=43 WHERE guid=%u AND owner_guid IN (43,%u)",r.original.itemGuidLow,r.destination);
            if(!LegacyDatabaseMatches(r.original,43,43))throw std::runtime_error("owner compensation unverified");
            if(r.live) {LegacyAuctionDistribution::AssignSeller(*r.live,43,r.account);r.item->SetOwnerGuid(ObjectGuid(HIGHGUID_PLAYER,uint32(43)));}
        }
        if(std::remove(path.c_str())!=0)throw std::runtime_error("cannot clear completed recovery journal");
        sLog.Out(LOG_BASIC,LOG_LVL_MINIMAL,"MaterialSupply: recovered %u pending legacy ownership changes to seller 43.",unsigned(entries.size()));
        return true;
    } catch(std::exception const& error) {
        sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: durable recovery blocked: %s. Preserve %s for manual recovery.",error.what(),path.c_str());return false;
    }
}
// World-thread only. Old auctions are never removed/recreated: SQL changes precisely
// two persisted owner columns. Mixed MyISAM/InnoDB installations require explicit
// compensation and readback; transaction failure alone does not imply rollback.
bool RedistributeLegacy(std::vector<AuctionHouseObject*> const& houses,uint32 anchor,unsigned budget,time_t wall,unsigned& migrated)
{
    static uint32 cursor=0;static uint64 sequence=0;
    if(!RecoverDistribution(&houses))return false;
    if(!sConfig.GetBoolDefault("MaterialSupply.RedistributeLegacy",false) || !budget || anchor!=43)return true;
    auto const& active=MaterialSellers::Active();
    if(active.empty() || std::any_of(active.begin(),active.end(),[anchor](MaterialSellers::Seller const& seller){return seller.guid==anchor;}))return true;
    std::vector<AuctionEntry*> candidates;
    for(auto house:houses)for(auto const& p:*house->GetAuctions())
        if(LegacyAuctionDistribution::Eligible(*p.second,anchor,wall))candidates.push_back(p.second);
    LegacyAuctionDistribution::RotateAfter(candidates,cursor);
    struct Move {AuctionEntry* auction;Item* item;MaterialSellers::Seller seller;};
    std::vector<Move> moves;std::set<std::pair<uint32,uint32>> seenGoods;
    auto matches=[&](Move const& move,uint32 owner)->bool {return LegacyDatabaseMatches(*move.auction,owner,owner);};
    for(auto auction:candidates) {
        cursor=auction->Id;
        auto good=std::make_pair(auction->GetHouseId(),auction->itemTemplate);
        if(seenGoods.count(good))continue;
        auto item=sAuctionMgr.GetAItem(auction->itemGuidLow);
        // AuctionHouseMgr::LoadAuctionItems intentionally loads Item with an empty
        // RAM owner. Persisted owner43 is still mandatory in matches() below.
        if(!item || !LegacyAuctionDistribution::MemoryOwnerCompatible(item->GetOwnerGuid(),ObjectGuid(HIGHGUID_PLAYER,anchor),ObjectGuid(HIGHGUID_PLAYER,anchor)))continue;
        auto const& seller=MaterialSellers::Choose(auction->itemTemplate,auction->GetHouseId(),sequence++);
        Move move{auction,item,seller};
        if(!matches(move,anchor)) {sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: legacy auction %u DB/memory mismatch; migration skipped.",auction->Id);continue;}
        seenGoods.insert(good);moves.push_back(move);if(moves.size()>=budget)break;
    }
    if(moves.empty())return true;
    std::ofstream audit(sConfig.GetStringDefault("MaterialSupply.RedistributionAuditFile","material-redistribution.jsonl"),std::ios::app);
    if(!audit){sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: redistribution audit unavailable; no migration.");return false;}
    for(auto const& move:moves)audit<<nlohmann::json({{"event","planned"},{"time",wall},{"auction",move.auction->Id},{"item_guid",move.auction->itemGuidLow},{"old_owner",anchor},{"new_owner",move.seller.guid},{"old_account",move.auction->ownerAccount},{"new_account",move.seller.account},{"item",move.auction->itemTemplate},{"house",move.auction->GetHouseId()},{"start_bid",move.auction->startbid},{"buyout",move.auction->buyout},{"expiry",move.auction->expireTime},{"deposit",move.auction->deposit}}).dump()<<'\n';
    audit.flush();if(!audit)return false;
    nlohmann::json journal=nlohmann::json::array();
    for(auto const& move:moves)journal.push_back({{"auction",move.auction->Id},{"item_guid",move.auction->itemGuidLow},{"old_owner",anchor},{"new_owner",move.seller.guid},{"old_account",move.auction->ownerAccount},{"item",move.auction->itemTemplate},{"house",move.auction->GetHouseId()},{"start_bid",move.auction->startbid},{"buyout",move.auction->buyout},{"expiry",move.auction->expireTime},{"deposit",move.auction->deposit}});
    auto pendingPath=PendingDistributionPath();std::ofstream pendingFile(pendingPath+".tmp");pendingFile<<journal.dump(2);pendingFile.close();
    if(!pendingFile || std::rename((pendingPath+".tmp").c_str(),pendingPath.c_str())!=0)return false;
    if(!CharacterDatabase.BeginTransaction())return false;
    for(auto const& move:moves) {
        auto a=move.auction;
        CharacterDatabase.PExecute("UPDATE auction a JOIN item_instance i ON i.guid=a.item_guid SET a.seller_guid=%u,i.owner_guid=%u WHERE a.id=%u AND a.item_guid=%u AND a.seller_guid=%u AND i.owner_guid=%u AND a.buyer_guid=0 AND a.last_bid=0 AND a.expire_time>%llu",move.seller.guid,move.seller.guid,a->Id,a->itemGuidLow,anchor,anchor,static_cast<unsigned long long>(wall));
    }
    bool committed=CharacterDatabase.CommitTransactionDirect();
    if(CharacterDatabase.InTransaction())CharacterDatabase.RollbackTransaction();
    bool verified=true;for(auto const& move:moves)if(!matches(move,move.seller.guid))verified=false;
    if(!committed || !verified) {
        // Compensation is essential: auction may be MyISAM while item_instance is InnoDB.
        bool repaired=true;
        for(auto const& move:moves) {
            auto a=move.auction;
            CharacterDatabase.DirectPExecute("UPDATE auction SET seller_guid=%u WHERE id=%u AND item_guid=%u AND seller_guid IN (%u,%u) AND buyer_guid=0 AND last_bid=0",anchor,a->Id,a->itemGuidLow,anchor,move.seller.guid);
            CharacterDatabase.DirectPExecute("UPDATE item_instance SET owner_guid=%u WHERE guid=%u AND owner_guid IN (%u,%u)",anchor,a->itemGuidLow,anchor,move.seller.guid);
            if(!matches(move,anchor))repaired=false;
        }
        audit<<nlohmann::json({{"event",repaired?"compensated":"uncertain_supplier_stopped"},{"time",wall},{"count",moves.size()}}).dump()<<'\n';
        sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: legacy redistribution failed; compensation verified=%u; supplier stopped=%u.",unsigned(repaired),unsigned(!repaired));
        // Keep durable intent even when compensation succeeds: the next recovery
        // verifies database + memory together before clearing it.
        return false;
    }
    for(auto const& move:moves) {
        move.item->SetOwnerGuid(ObjectGuid(HIGHGUID_PLAYER,move.seller.guid));
        LegacyAuctionDistribution::AssignSeller(*move.auction,move.seller.guid,move.seller.account);
        audit<<nlohmann::json({{"event","confirmed"},{"time",wall},{"auction",move.auction->Id},{"new_owner",move.seller.guid}}).dump()<<'\n';++migrated;
    }
    audit.flush();if(!audit){sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: migrated ownership but audit write failed; supplier stopped.");return false;}
    if(std::remove(pendingPath.c_str())!=0){return false;}
    sLog.Out(LOG_BASIC,LOG_LVL_MINIMAL,"MaterialSupply: redistributed %u legacy listings among %u resident sellers without changing prices or IDs.",migrated,unsigned(active.size()));
    return true;
}
void Error(char const* message)
{
    sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: %s; no new listings this cycle.",message);
}
 }
void RecoverLegacyOwnership()
{
    if(!RecoverDistribution(nullptr))throw std::runtime_error("MaterialSupply: unresolved legacy ownership journal; refusing unsafe auction startup");
}
void Update()
{
    if(!sConfig.GetBoolDefault("MaterialSupply.Enable",false))return;
    static auto next=std::chrono::steady_clock::time_point::min();
    auto now=std::chrono::steady_clock::now();if(now<next)return;
    int interval=sConfig.GetIntDefault("MaterialSupply.IntervalSeconds",60);
    int limit=sConfig.GetIntDefault("MaterialSupply.MaxAddsPerTick",30);
    next=now+std::chrono::seconds(60);
    if(interval<60 || interval>86400 || limit<1 || limit>50){Error("invalid interval or addition limit");return;}
    next=now+std::chrono::seconds(interval);
    int sellerConfig=sConfig.GetIntDefault("MaterialSupply.SellerGuid",0);
    if(sellerConfig<=0){Error("missing dedicated seller GUID");return;}
    uint32 seller=uint32(sellerConfig);
    if(!MaterialSellers::Refresh()){Error("invalid seller pool");return;}
    if(!catalog.Load(sConfig.GetStringDefault("MaterialSupply.CatalogFile",""),sConfig.GetStringDefault("MaterialSupply.CatalogStateFile","material-catalog-state.json"))){Error("invalid catalog or missing quota state");return;}
    std::vector<Row> rows;
    if(!ReadRows(sConfig.GetStringDefault("MaterialSupply.ConfigFile","material-supply.csv"),rows)){Error("invalid or missing material CSV (item,stack,target,buyoutCopper)");return;}
    if(!LoadState(sConfig.GetStringDefault("MaterialSupply.StateFile","material-supply-state.json"))){Error("invalid refill state file");return;}
    struct Pool { AuctionHouseEntry const* entry;AuctionHouseObject* house; };
    std::vector<Pool> pools;std::set<AuctionHouseObject*> unique;
    for(uint32 faction:{55u,29u,120u})
    {
        auto entry=sAuctionMgr.GetAuctionHouseEntry(faction);
        auto house=entry ? sAuctionMgr.GetAuctionsMap(entry) : nullptr;
        if(!house){Error("auction house unavailable");return;}
        if(unique.insert(house).second)pools.push_back({entry,house});
    }
    for(auto const& pool:pools)for(auto const& row:rows)
        MaterialPricing::SetBaseline(row.item,pool.entry->houseId,row.price,row.stack,time(nullptr));
    MaterialPricing::Tick(time(nullptr));
    if(CharacterDatabase.InTransaction()){Error("refusing nested character transaction");return;}
    unsigned migrated=0;std::vector<AuctionHouseObject*> migrationHouses;
    for(auto const& pool:pools)migrationHouses.push_back(pool.house);
    if(!RedistributeLegacy(migrationHouses,seller,LegacyAuctionDistribution::Budget(unsigned(limit)),time(nullptr),migrated))return;
    limit-=int(migrated); // Migration shares the maintenance budget; creation keeps at least half.
    struct AuctionCleanup
    {
        void operator()(AuctionEntry* auction) const
        {
            if(auction){sObjectMgr.FreeAuctionID(auction->Id);delete auction;}
        }
    };
    std::vector<std::unique_ptr<Item>> preparedItems;
    std::vector<std::unique_ptr<AuctionEntry,AuctionCleanup>> preparedAuctions;
    std::vector<AuctionHouseObject*> preparedHouses;
    std::map<uint32,unsigned> pendingCatalog;
    unsigned added=0;time_t wall=time(nullptr);
    bool startupCycle=observed.empty();
    // Establish intent for every row even when the per-minute creation budget is exhausted.
    for(auto const& pool:pools)for(auto const& row:rows)
    {
        unsigned own=0;
        for(auto const& p:*pool.house->GetAuctions())if(MaterialSellers::Contains(p.second->owner) && p.second->itemTemplate==row.item && p.second->expireTime>wall)++own;
        std::string key=std::to_string(seller)+":"+std::to_string(pool.entry->houseId)+":"+std::to_string(row.item);
        bool first=observed.insert(key).second;
        if(first && own<row.target)startupQueue.insert(key);
        refill[key]=MaterialSupplyPolicy::Active(refill[key],first,own,row.low,row.target);
    }
    if(!SaveState()){Error("cannot persist refill intent");return;}
    auto report=[&]()
    {
        nlohmann::json reportRows=nlohmann::json::array();unsigned deficit=0,initialDeficit=0,regularDeficit=0;
        for(auto const& pool:pools)for(auto const& row:rows)
        {
            unsigned own=0,total=0,ownUnits=0,totalUnits=0;
            for(auto const& p:*pool.house->GetAuctions())if(p.second->itemTemplate==row.item && p.second->expireTime>wall)
            {
                auto item=sAuctionMgr.GetAItem(p.second->itemGuidLow);if(!item)continue;
                ++total;totalUnits+=item->GetCount();if(MaterialSellers::Contains(p.second->owner)){++own;ownUnits+=item->GetCount();}
            }
            std::string key=std::to_string(seller)+":"+std::to_string(pool.entry->houseId)+":"+std::to_string(row.item);
            if(own>=row.target){refill[key]=false;startupQueue.erase(key);}
            unsigned missing=refill[key] && own<row.target ? row.target-own : 0;deficit+=missing;
            if(startupQueue.count(key))initialDeficit+=missing;else regularDeficit+=missing;
            reportRows.push_back({{"house",pool.entry->houseId},{"item",row.item},{"own_groups",own},{"total_groups",total},{"own_units",ownUnits},{"total_units",totalUnits},{"target_groups",row.target},{"low_water",row.low},{"refill_active",refill[key]},{"queued_groups",missing}});
        }
        nlohmann::json out={{"time",wall},{"startup_recovery",startupCycle||!startupQueue.empty()},{"initial_queued_groups",initialDeficit},{"ongoing_queued_groups",regularDeficit},{"initial_minimum_minutes",((initialDeficit+unsigned(limit)-1)/unsigned(limit))*unsigned(interval)/60},{"ongoing_minimum_minutes",((regularDeficit+unsigned(limit)-1)/unsigned(limit))*unsigned(interval)/60},{"rows",reportRows},{"queued_groups",deficit},{"budget_per_tick",limit},{"interval_seconds",interval},{"minimum_remaining_minutes",((deficit+unsigned(limit)-1)/unsigned(limit))*unsigned(interval)/60},{"estimate_kind",(startupCycle||!startupQueue.empty())?"initial_or_restart_recovery":"ongoing_refill"},{"estimate_excludes", "sales, expiry, catalog cooldown and daily quotas"}};
        std::string path=sConfig.GetStringDefault("MaterialSupply.StatusFile","material-supply-status.json");std::ofstream f(path+".tmp");f<<out.dump(2)<<'\n';f.close();
        if(!f || std::rename((path+".tmp").c_str(),path.c_str()))sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: status save failed.");
        if(!SaveState())sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: final refill state save failed; restart reconstructs inventory.");
    };
    // Rotate traversal: a small cap must not starve later items/houses forever.
    static size_t cursor=0;size_t combinations=pools.size()*rows.size();
    for(size_t walked=0;walked<combinations && added<unsigned(limit);++walked)
    {
        size_t index=cursor++%combinations;Pool const& pool=pools[index%pools.size()];Row const& row=rows[index/pools.size()];
        unsigned count=0;
        for(auto const& pair:*pool.house->GetAuctions())
            if(MaterialSellers::Contains(pair.second->owner) && pair.second->itemTemplate==row.item && pair.second->expireTime>wall)++count;
        std::string key=std::to_string(seller)+":"+std::to_string(pool.entry->houseId)+":"+std::to_string(row.item);
        if(!refill[key])continue;
        uint64 price=MaterialPricing::ListingPrice(row.item,pool.entry->houseId,row.price,wall);
        if(!price || price>100000000){sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: dynamic price outside listing bound; using validated static base for item %u.",row.item);price=row.price;}
        // Hard safety floor applies to static prices and disabled dynamic pricing too.
        // Native deposits are zero here. Only configured nonrefundable costs are added.
        int cost=sConfig.GetIntDefault("MaterialSupply.NonRefundableCostCopperPerListing",0);
        double cutRate=sWorld.getConfig(CONFIG_FLOAT_RATE_AUCTION_CUT);
        double effectiveCut=pool.entry->cutPercent*cutRate/100.;
        if(cost<0 || cost>100000000 || !std::isfinite(cutRate) || cutRate<0 || effectiveCut>=1 ||
           uint64(pool.entry->cutPercent)*100000000ULL>std::numeric_limits<uint32>::max())
        {
            sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: invalid fee configuration; skipping item %u.",row.item);continue;
        }
        AuctionEntry feeProbe{};feeProbe.auctionHouseEntry=pool.entry;
        auto cut=[&](uint32 candidate){feeProbe.bid=candidate;return feeProbe.GetAuctionCut();};
        uint64 vendor=uint64(sObjectMgr.GetItemPrototype(row.item)->SellPrice)*row.stack;
        uint32 safeFloor=AuctionPriceSafety::Floor(vendor,uint64(cost),100000000,cut);
        price=std::max<uint64>(price,safeFloor);
        uint64 actualCut=cut(uint32(price));
        if(!safeFloor || actualCut>price || price-actualCut<vendor+uint64(cost))
        {
            sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSupply: no vendor-safe price within listing bound; skipping item %u.",row.item);continue;
        }
        while(count<row.target && added<unsigned(limit) && catalog.MayAdd(row.item,wall,pendingCatalog[row.item]))
        {
            std::unique_ptr<Item> item(Item::CreateItem(row.item,row.stack));
            if(!item || !SupplyCatalog::Prepare(*item)){Error("item creation or random property failed");return;}
            auto const& listingSeller=MaterialSellers::Choose(row.item,pool.entry->houseId,count);
            item->SetOwnerGuid(ObjectGuid(HIGHGUID_PLAYER,listingSeller.guid));
            std::unique_ptr<AuctionEntry,AuctionCleanup> auction(new AuctionEntry{});
            auction->Id=sObjectMgr.GenerateAuctionID();auction->auctionHouseEntry=pool.entry;
            auction->itemGuidLow=item->GetGUIDLow();auction->itemTemplate=row.item;
            auction->owner=listingSeller.guid;auction->ownerAccount=listingSeller.account;
            auction->startbid=uint32(price);auction->buyout=uint32(price);
            // System stock has no player-funded deposit; do not mint refunded deposits.
            auction->deposit=0;auction->depositTime=wall;auction->expireTime=wall+48*HOUR;
            preparedItems.push_back(std::move(item));
            preparedAuctions.push_back(std::move(auction));
            preparedHouses.push_back(pool.house);
            ++count;++added;++pendingCatalog[row.item];
        }
    }
    if(!added){report();return;}
    // Reserve rare quota before SQL: a crash may consume quota, never overproduce it.
    for(auto const& e:pendingCatalog)catalog.RecordAdded(e.first,wall,e.second);
    if(!catalog.Save()){Error("cannot persist rare quota reservation");return;}
    if(!CharacterDatabase.BeginTransaction()){Error("cannot begin character transaction");return;}
    for(size_t i=0;i<preparedItems.size();++i)
    {
        preparedItems[i]->SaveToDB();preparedAuctions[i]->SaveToDB();
    }
    // Direct returns actual SQL execution success; never expose uncommitted stock.
    if(!CharacterDatabase.CommitTransactionDirect())
    {
        if(CharacterDatabase.InTransaction())CharacterDatabase.RollbackTransaction();
        Error("material listing transaction failed");return;
    }
    for(size_t i=0;i<preparedItems.size();++i)
    {
        MaterialPricing::Listed(preparedAuctions[i]->itemTemplate,preparedAuctions[i]->auctionHouseEntry->houseId,preparedItems[i]->GetCount(),wall);
        sAuctionMgr.AddAItem(preparedItems[i].release());
        preparedHouses[i]->AddAuction(preparedAuctions[i].release());
    }
    report();
    if(added)sLog.Out(LOG_BASIC,LOG_LVL_MINIMAL,"MaterialSupply: pool of %u sellers added %u listings across %u auction pools.",unsigned(MaterialSellers::Active().size()),added,unsigned(pools.size()));
}
}
