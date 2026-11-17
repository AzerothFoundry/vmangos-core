#ifndef MATERIAL_SELLERS_H
#define MATERIAL_SELLERS_H
#include "MaterialSellersPolicy.h"
#include "Database/DatabaseEnv.h"
#include "Config/Config.h"
#include "World.h"
#include "Log.h"
#include <nlohmann/json.hpp>
#include <memory>
#include <map>
#include <fstream>
#include <algorithm>
#include <cctype>
namespace MaterialSellers {
struct Seller { uint32 guid,account; };
struct Registry { bool validated=false;std::vector<Seller> active;std::set<uint32> owned; };
inline Registry& Data(){static Registry registry;return registry;}
inline bool Refresh()
{
    auto& registry=Data();registry=Registry{};
    try {
        int anchor=sConfig.GetIntDefault("MaterialSupply.SellerGuid",0);
        if(anchor<=0)throw std::runtime_error("missing legacy seller GUID");
        std::vector<uint32> ids;
        std::string path=sConfig.GetStringDefault("MaterialSupply.SellersFile","");
        if(path.empty())ids.push_back(uint32(anchor));
        else {std::ifstream f(path);if(!f)throw std::runtime_error("missing sellers file");nlohmann::json j;f>>j;ids=MaterialSellersPolicy::Parse(j);}
        std::set<uint32> all(ids.begin(),ids.end());all.insert(uint32(anchor));
        std::map<uint32,Seller> checked;
        for(uint32 guid:all) {
            std::unique_ptr<QueryResult> character(CharacterDatabase.PQuery("SELECT account,name FROM characters WHERE guid=%u AND deleted_time IS NULL",guid));
            if(!character)throw std::runtime_error("missing/deleted seller character");
            uint32 account=character->Fetch()[0].GetUInt32();std::string name=character->Fetch()[1].GetCppString();
            std::unique_ptr<QueryResult> login(LoginDatabase.PQuery("SELECT a.username, COALESCE((SELECT MAX(aa.gmlevel) FROM account_access aa WHERE aa.id=a.id AND aa.RealmID IN (-1,%u)),0) FROM account a WHERE a.id=%u",realmID,account));
            if(!login || login->Fetch()[1].GetUInt32()!=SEC_PLAYER)throw std::runtime_error("seller is not ordinary account");
            std::string username=login->Fetch()[0].GetCppString();
            for(auto* text:{&name,&username})std::transform(text->begin(),text->end(),text->begin(),[](unsigned char c){return std::toupper(c);});
            if(name=="ROOT" || username=="ROOT" || username.find("SERVICE")!=std::string::npos)throw std::runtime_error("protected seller account");
            checked.emplace(guid,Seller{guid,account});
        }
        for(uint32 guid:ids)registry.active.push_back(checked.at(guid));
        registry.owned=std::move(all);registry.validated=true;return true;
    } catch(std::exception const& error) {
        registry=Registry{};sLog.Out(LOG_BASIC,LOG_LVL_ERROR,"MaterialSellers: invalid seller pool: %s; system listing/pricing disabled.",error.what());return false;
    }
}
inline bool EnsureValidated(){return Data().validated || Refresh();}
inline bool Contains(uint32 guid){return Data().validated && Data().owned.count(guid)!=0;}
inline std::vector<Seller> const& Active(){return Data().active;}
inline Seller const& Choose(uint32 item,uint32 house,uint64 sequence)
{
    auto const& pool=Active();return pool.at(MaterialSellersPolicy::Index(item,house,sequence,pool.size()));
}
}
#endif
