#include "RaidCoordinationPolicy.h"
#include <cassert>
#include <limits>
int main()
{
    assert(RaidCoordinationPolicy::InsideAutoRegion(45,30));
    assert(!RaidCoordinationPolicy::InsideAutoRegion(45.1f,30));
    assert(!RaidCoordinationPolicy::InsideAutoRegion(45,30.1f));
    assert(!RaidCoordinationPolicy::InsideAutoRegion(-1,1));
    assert(!RaidCoordinationPolicy::InsideAutoRegion(std::numeric_limits<float>::infinity(),1));
    using RaidCoordinationPolicy::HoldDamage;
    using RaidCoordinationPolicy::AuthorizedPack;
    assert(AuthorizedPack(11671,11671,15));
    assert(!AuthorizedPack(11671,11671,15.1f));
    assert(AuthorizedPack(11988,11672,80));
    assert(!AuthorizedPack(11988,11672,80.1f));
    assert(!AuthorizedPack(12056,11671,1));
    assert(!AuthorizedPack(11671,11672,1));
    assert(HoldDamage(0, 0, true, false));
    assert(!HoldDamage(94, 100, true, false));
    assert(HoldDamage(96, 100, true, false));
    // A fluctuation below stop does not immediately resume an already throttled actor.
    assert(HoldDamage(90, 100, true, true));
    assert(!HoldDamage(79, 100, true, true));
    assert(!HoldDamage(105, 100, false, false));
    assert(HoldDamage(111, 100, false, false));
    assert(HoldDamage(100, 100, false, true));
    assert(!HoldDamage(94, 100, false, true));
    assert(HoldDamage(0, std::numeric_limits<float>::quiet_NaN(), false, false));
    // Tank dies/resets threat; the actor waits until the successor has built a lead.
    assert(HoldDamage(100, 0, false, false));
    assert(!HoldDamage(100, 150, false, true));
}
