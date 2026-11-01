#include "RaidCoordinationPolicy.h"
#include <cassert>
#include <limits>
int main()
{
    using RaidCoordinationPolicy::HoldDamage;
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
