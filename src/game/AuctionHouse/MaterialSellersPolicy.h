#ifndef MATERIAL_SELLERS_POLICY_H
#define MATERIAL_SELLERS_POLICY_H
#include "StrictJsonNumber.h"
#include <vector>
#include <set>
#include <cstdint>
#include <stdexcept>
namespace MaterialSellersPolicy {
template<class Json> std::vector<uint32_t> Parse(Json const& config)
{
    auto const& ids=config.at("seller_guids");
    if(!ids.is_array() || ids.empty() || ids.size()>64)throw std::runtime_error("seller pool requires 1..64 GUIDs");
    std::vector<uint32_t> out;std::set<uint32_t> seen;
    for(auto const& id:ids) {
        uint32_t value=uint32_t(AuctionConfig::Unsigned(id,UINT32_MAX));
        if(!value || !seen.insert(value).second)throw std::runtime_error("zero or duplicate seller GUID");
        out.push_back(value);
    }
    return out;
}
inline size_t Index(uint32_t item,uint32_t house,uint64_t sequence,size_t size)
{
    return size ? size_t((uint64_t(item)+house+sequence)%size) : 0;
}
}
#endif
