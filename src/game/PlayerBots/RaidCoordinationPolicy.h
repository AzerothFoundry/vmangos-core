#ifndef RAID_COORDINATION_POLICY_H
#define RAID_COORDINATION_POLICY_H
#include <cmath>
namespace RaidCoordinationPolicy
{
// Hysteresis is relative to the responsible tank, not the highest unrelated tank.
inline bool HoldDamage(float damageThreat, float tankThreat, bool melee, bool held)
{
    if (!std::isfinite(damageThreat) || !std::isfinite(tankThreat) || tankThreat <= 0)
        return true;
    float stop = melee ? 0.95f : 1.10f;
    if (damageThreat >= tankThreat * stop)
        return true;
    if (damageThreat < tankThreat * (stop - 0.15f))
        return false;
    return held;
}
} // namespace RaidCoordinationPolicy
#endif
