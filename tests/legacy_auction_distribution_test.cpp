#include "LegacyAuctionDistribution.h"
#include <cassert>
#include <vector>
struct Auction {
 unsigned owner=43,ownerAccount=7,bidder=0,bid=0;
 time_t expireTime=200;
 unsigned Id=123,itemGuidLow=456,itemTemplate=2840,startbid=777,buyout=888,deposit=999;
};
int main(){using namespace LegacyAuctionDistribution;Auction a;
 // Native loaded items have RAM owner0 even while their DB owner is43.
 assert(MemoryOwnerCompatible(0u,43u,139u));
 assert(MemoryOwnerCompatible(43u,43u,139u));
 assert(MemoryOwnerCompatible(139u,43u,139u));
 assert(!MemoryOwnerCompatible(999u,43u,139u));
 assert(!MemoryOwnerCompatible(139u,43u,43u));
 assert(Eligible(a,43,100));assert(!Eligible(a,44,100));assert(!Eligible(a,43,200));
 a.bidder=8;assert(!Eligible(a,43,100));a.bidder=0;a.bid=1;assert(!Eligible(a,43,100));a.bid=0;
 a.owner=139;assert(!Eligible(a,43,100));a.owner=43;
 auto before=a;
 assert(RecoveryCompatible(a,before,43,139));
 a.owner=139;assert(RecoveryCompatible(a,before,43,139));
 a.bidder=9;assert(!RecoveryCompatible(a,before,43,139));a.bidder=0;
 a.buyout++;assert(!RecoveryCompatible(a,before,43,139));a.buyout--;
 a.owner=44;assert(!RecoveryCompatible(a,before,43,139));a.owner=43;
 AssignSeller(a,139,30);
 assert(a.owner==139&&a.ownerAccount==30);
 assert(a.Id==before.Id&&a.itemGuidLow==before.itemGuidLow&&a.itemTemplate==before.itemTemplate);
 assert(a.startbid==before.startbid&&a.buyout==before.buyout&&a.expireTime==before.expireTime&&a.deposit==before.deposit);
 assert(a.bidder==before.bidder&&a.bid==before.bid);
 Auction b,c;b.Id=3;c.Id=7;a.Id=11;std::vector<Auction*> queue{&a,&b,&c};
 RotateAfter(queue,7);assert(queue[0]->Id==11&&queue[1]->Id==3&&queue[2]->Id==7);
 RotateAfter(queue,11);assert(queue[0]->Id==3);RotateAfter(queue,0);assert(queue[0]->Id==3);
 assert(Budget(50)==25&&Budget(30)==15&&Budget(1)==0&&Budget(100)==25);
 for(unsigned n=1;n<=50;++n)assert(Budget(n)<=n/2&&n-Budget(n)>0);
}
