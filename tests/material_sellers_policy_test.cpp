#include "MaterialSellersPolicy.h"
#include <nlohmann/json.hpp>
#include <cassert>
#include <array>
int main()
{
    using nlohmann::json;using namespace MaterialSellersPolicy;
    assert(Parse(json::parse("{\"seller_guids\":[43,100,101]}" )).size()==3);
    for(auto input:{"{\"seller_guids\":[]}","{\"seller_guids\":[43,43]}","{\"seller_guids\":[0]}","{\"seller_guids\":[1.0]}","{\"seller_guids\":[-1]}","{\"seller_guids\":[4294967296]}","{\"seller_guids\":true}"}) {
        bool threw=false;try{Parse(json::parse(input));}catch(std::exception const&){threw=true;}assert(threw);
    }
    auto oversized=json::array();for(unsigned i=1;i<=65;++i)oversized.push_back(i);
    bool threw=false;try{Parse(json{{"seller_guids",oversized}});}catch(std::exception const&){threw=true;}assert(threw);
    // One aggregate target of 80, distributed instead of 80 per seller.
    std::array<unsigned,7> counts{};
    for(unsigned n=0;n<80;++n)++counts[Index(2840,2,n,counts.size())];
    unsigned sum=0;for(auto count:counts){assert(count==11 || count==12);sum+=count;}assert(sum==80);
    assert(Index(2840,2,70,7)==Index(2840,2,63,7));
}
