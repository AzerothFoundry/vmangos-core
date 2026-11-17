#ifndef MATERIAL_PRICING_POLICY_H
#define MATERIAL_PRICING_POLICY_H
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace MaterialPricingPolicy {
// Rate is units sold per exposed unit-hour. Samples below threshold never raise price.
struct Limits {
    double increasePercent=.10, decreasePercent=.05;
    uint64_t increaseCopper=10000, decreaseCopper=5000;
};
inline double Adjust(double multiplier, double rate, double target, unsigned samples,
                     unsigned minimumSamples, bool noDemand, double floor, double ceiling,
                     double baseUnit=1000, Limits limits=Limits{}) {
    if(baseUnit<=0)return multiplier;
    double price=std::ceil(baseUnit*multiplier-1e-7);
    if(noDemand || (samples>=minimumSamples && rate<target))
        price-=std::floor(std::min(price*limits.decreasePercent,double(limits.decreaseCopper))+1e-7);
    else if(samples>=minimumSamples && rate>target)
        price+=std::floor(std::min(price*limits.increasePercent,double(limits.increaseCopper))+1e-7);
    return std::max(floor,std::min(ceiling,price/baseUnit));
}
inline double Ewma(double old, double observation, double elapsed, double halfLife) {
    double a = 1 - std::exp(-std::log(2.) * elapsed / halfLife);
    return old + a * (observation - old);
}
}
#endif
