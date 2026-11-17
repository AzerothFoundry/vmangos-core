#ifndef MANGOS_STRICT_JSON_NUMBER_H
#define MANGOS_STRICT_JSON_NUMBER_H
#include <cstdint>
#include <stdexcept>
namespace AuctionConfig
{
template<class Json> uint64_t Unsigned(Json const& value,uint64_t maximum)
{
    if(!value.is_number_integer() || (!value.is_number_unsigned() && value.template get<int64_t>()<0))throw std::runtime_error("expected nonnegative integer");
    auto number=value.template get<uint64_t>();
    if(number>maximum)throw std::runtime_error("integer out of range");
    return number;
}
}
#endif
