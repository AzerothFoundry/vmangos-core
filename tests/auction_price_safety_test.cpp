#include "AuctionPriceSafety.h"
#include <cassert>
#include <cstdint>
int main()
{
    using AuctionPriceSafety::Floor;
    auto faction=[](uint32_t price){return price*5u/100u;};
    auto neutral=[](uint32_t price){return price*15u/100u;};
    assert(Floor(10000,0,100000000,faction)==10526);
    assert(Floor(10000,0,100000000,neutral)==11764);
    assert(Floor(10000,100,100000000,faction)==10631);
    assert(Floor(0,0,100000000,faction)==1);
    assert(Floor(100000001,0,100000000,faction)==0);
    assert(Floor(UINT64_MAX,1,100000000,faction)==0);
    assert(Floor(1,UINT64_MAX,100000000,faction)==0);
    assert(Floor(100000000,0,100000000,faction)==0);
    assert(Floor(1,0,100000000,[](uint32_t p){return p;})==0);
    // Native float rounding, normal and neutral pools, whole-stack proceeds.
    for(unsigned percent:{5u,15u})for(uint64_t vendor:{1ULL,99ULL,20000ULL,435400ULL,90000000ULL})
    {
        auto native=[&](uint32_t p){return uint32_t(percent*p*1.f/100.f);};
        auto floor=Floor(vendor,17,100000000,native);
        if(floor)assert(uint64_t(floor)-native(floor)>=vendor+17);
    }
}
