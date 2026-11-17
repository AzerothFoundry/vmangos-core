#include <nlohmann/json.hpp>
#include "SupplyCatalogPolicy.h"
#include <fstream>
#include <cassert>
#include <set>
int main(int argc,char** argv){assert(argc==2);std::ifstream f(argv[1]);nlohmann::json rows;f>>rows;std::set<unsigned> classes,ids;
for(auto const& r:rows){unsigned id=r.at("entry");assert(ids.insert(id).second);unsigned cls=r.at("class");classes.insert(cls);assert(SupplyCatalog::CategoryMatches(r.at("kind"),cls,r.at("subclass"),r.at("quality"),r.at("bonding"),r.at("stack"),r.at("inventory_type"),r.at("container_slots")));assert(r.at("max_count")==0&&r.at("start_quest")==0&&r.at("extra_flags")==0);unsigned flags=r.at("flags");assert(!(flags&(1|2|16|0x80000)));assert(r.at("vendor")==1||r.at("vendor_template")==1||r.at("creature")==1||r.at("object")==1||r.at("reference")==1||r.at("item")==1);}
for(unsigned cls:{0u,1u,2u,4u,6u,7u,9u,11u})assert(classes.count(cls));
}
