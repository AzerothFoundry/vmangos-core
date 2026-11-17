#ifndef MATERIAL_PRICING_POLICY_H
#define MATERIAL_PRICING_POLICY_H
#include <algorithm>
#include <cmath>
namespace MaterialPricingPolicy {
// Rate is units sold per exposed unit-hour. Samples below threshold never raise price.
inline double Adjust(double multiplier, double rate, double target, unsigned samples,
                     unsigned minimumSamples, bool noDemand, double floor, double ceiling) {
    if (noDemand) multiplier *= .95;
    else if(samples >= minimumSamples && rate > target) multiplier *= 1.10;
    else if(samples >= minimumSamples && rate < target) multiplier *= .95;
    return std::max(floor, std::min(ceiling, multiplier));
}
inline double Ewma(double old, double observation, double elapsed, double halfLife) {
    double a = 1 - std::exp(-std::log(2.) * elapsed / halfLife);
    return old + a * (observation - old);
}
}
#endif
