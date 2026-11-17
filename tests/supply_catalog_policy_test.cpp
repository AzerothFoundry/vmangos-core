#include "../src/game/AuctionHouse/SupplyCatalogPolicy.h"
#include <cassert>
int main()
{
    using namespace SupplyCatalog;
    Rule r;r.rare=true;r.cooldownSeconds=3600;r.dailyLimit=2;
    Usage u;
    assert(CanAdd(r,u,100,0));assert(CanAdd(r,u,100,1));assert(!CanAdd(r,u,100,2));
    Added(u,100,1);assert(!CanAdd(r,u,101,0));assert(CanAdd(r,u,3700,0));
    Added(u,3700,1);assert(!CanAdd(r,u,7400,0));assert(CanAdd(r,u,86401,0));
    Added(u,86401,1);assert(u.count==1);assert(!CanAdd(r,u,50,0));
}
