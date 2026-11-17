#ifndef LEGACY_AUCTION_DISTRIBUTION_H
#define LEGACY_AUCTION_DISTRIBUTION_H
#include <cstdint>
#include <ctime>
#include <algorithm>
namespace LegacyAuctionDistribution {
// Native auction loading deliberately uses an empty owner GUID. This check is
// only an in-memory compatibility gate: callers must also verify persisted owners.
template<class Guid> bool MemoryOwnerCompatible(Guid const& owner,Guid const& anchor,Guid const& destination) {
    return owner==Guid{} || owner==anchor || owner==destination;
}
template<class Auction> bool Eligible(Auction const& auction,uint32_t anchor,time_t now) {
    return anchor==43 && auction.owner==anchor && auction.bidder==0 && auction.bid==0 && auction.expireTime>now;
}
template<class Auction> void AssignSeller(Auction& auction,uint32_t guid,uint32_t account) {
    auction.owner=guid;auction.ownerAccount=account;
}
template<class Auction> bool RecoveryCompatible(Auction const& live,Auction const& original,uint32_t anchor,uint32_t destination) {
    return (live.owner==anchor || live.owner==destination) && !live.bidder && !live.bid &&
        live.Id==original.Id && live.itemGuidLow==original.itemGuidLow && live.itemTemplate==original.itemTemplate &&
        live.startbid==original.startbid && live.buyout==original.buyout && live.expireTime==original.expireTime && live.deposit==original.deposit;
}
template<class Container> void RotateAfter(Container& candidates,uint32_t cursor) {
    std::sort(candidates.begin(),candidates.end(),[](typename Container::value_type a,typename Container::value_type b){return a->Id<b->Id;});
    auto start=std::upper_bound(candidates.begin(),candidates.end(),cursor,[](uint32_t id,typename Container::value_type a){return id<a->Id;});
    std::rotate(candidates.begin(),start,candidates.end());
}
inline unsigned Budget(unsigned limit){return limit/2<25?limit/2:25;}
}
#endif
