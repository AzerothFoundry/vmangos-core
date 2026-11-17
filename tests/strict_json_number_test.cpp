#include "../dep/include/nlohmann/json.hpp"
#include "../src/game/AuctionHouse/StrictJsonNumber.h"
#include <cassert>
int main()
{
    using nlohmann::json;
    assert(AuctionConfig::Unsigned(json::parse("4294967295"),4294967295ULL)==4294967295ULL);
    for(auto input:{"-1","-4294967295","4294967296","1.5","true","\"1\"","18446744073709551615"})
    {
        bool threw=false;try{AuctionConfig::Unsigned(json::parse(input),4294967295ULL);}catch(std::runtime_error const&){threw=true;}
        assert(threw);
    }
    assert(AuctionConfig::Unsigned(json::parse("0"),2)==0);
}
