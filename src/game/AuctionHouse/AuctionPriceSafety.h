#ifndef MANGOS_AUCTION_PRICE_SAFETY_H
#define MANGOS_AUCTION_PRICE_SAFETY_H
#include <cstdint>
#include <algorithm>
namespace AuctionPriceSafety
{
// Tax must be the native auction cut function for this pool. Fees are actual
// nonrefundable costs; refundable deposits must not be charged twice.
template<class Cut> uint32_t Floor(uint64_t vendorStack,uint64_t costs,uint32_t maximum,Cut cut)
{
    if(vendorStack>maximum || costs>maximum-vendorStack)return 0;
    uint64_t required=vendorStack+costs;
    auto enough=[&](uint32_t price){uint64_t fee=cut(price);return fee<=price && uint64_t(price)-fee>=required;};
    if(!maximum || !enough(maximum))return 0;
    uint32_t low=1,high=maximum;
    while(low<high)
    {
        uint32_t middle=low+(high-low)/2;
        if(enough(middle))high=middle;else low=middle+1;
    }
    // Check actual integer/float native rounding, never merely a ratio estimate.
    return enough(low)?low:0;
}
}
#endif
