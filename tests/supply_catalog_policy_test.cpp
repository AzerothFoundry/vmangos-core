#include "../src/game/AuctionHouse/SupplyCatalogPolicy.h"
#include <cassert>
int main()
{
    using namespace SupplyCatalog;
    assert(KindLimit("recipe")==20 && KindLimit("equipment")==2 && KindLimit("rare_boe")==2);
    assert(KindLimit("quest")==0 && KindLimit("GM")==0);
    assert(CategoryMatches("container",1,0,2,2,1,18,16));
    assert(CategoryMatches("container",1,2,2,2,1,18,24));
    assert(!CategoryMatches("container",1,0,2,2,1,18,0));
    assert(!CategoryMatches("container",1,4,2,2,1,18,16));
    assert(CategoryMatches("ammunition",6,2,1,0,200,24,0));
    assert(CategoryMatches("ammunition",6,3,1,0,200,24,0));
    assert(!CategoryMatches("ammunition",6,0,1,0,200,24,0));
    assert(!CategoryMatches("ammunition",6,2,1,0,200,0,0));
    assert(CategoryMatches("quiver",11,2,2,2,1,18,16));
    assert(CategoryMatches("quiver",11,3,2,2,1,18,16));
    assert(!CategoryMatches("quiver",11,0,2,2,1,18,16));
    assert(CategoryMatches("trade_goods",7,0,1,0,20,0,0));
    assert(CategoryMatches("trade_goods",7,3,1,0,20,0,0));
    assert(CategoryMatches("trade_goods",5,0,1,0,20,0,0));
    assert(!CategoryMatches("trade_goods",7,4,1,0,20,0,0));
    assert(CategoryMatches("recipe",9,8,2,0,1,0,0));
    assert(!CategoryMatches("recipe",9,8,2,1,1,0,0)); // pickup binding
    assert(!CategoryMatches("recipe",9,8,2,4,1,0,0)); // quest binding
    assert(!CategoryMatches("recipe",9,10,2,0,1,0,0));
    assert(!CategoryMatches("recipe",9,8,2,0,2,0,0));
    assert(CategoryMatches("equipment",2,7,2,2,1,13,0));
    assert(CategoryMatches("equipment",4,1,3,2,1,5,0));
    assert(!CategoryMatches("equipment",2,7,4,2,1,13,0));
    assert(CategoryMatches("rare_boe",2,7,4,2,1,13,0));
    assert(!CategoryMatches("recipe",9,8,5,0,1,0,0)); // artifact/test tier
    Rule r;r.rare=true;r.cooldownSeconds=3600;r.dailyLimit=2;
    Usage u;
    assert(CanAdd(r,u,100,0));assert(CanAdd(r,u,100,1));assert(!CanAdd(r,u,100,2));
    Added(u,100,1);assert(!CanAdd(r,u,101,0));assert(CanAdd(r,u,3700,0));
    Added(u,3700,1);assert(!CanAdd(r,u,7400,0));assert(CanAdd(r,u,86401,0));
    Added(u,86401,1);assert(u.count==1);assert(!CanAdd(r,u,50,0));
}
