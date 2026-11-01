#ifndef RAID_COORDINATION_POLICY_H
#define RAID_COORDINATION_POLICY_H
#include <cmath>
namespace RaidCoordinationPolicy
{
inline bool InsideAutoRegion(float anchorDistance, float tankDistance)
{
    return std::isfinite(anchorDistance) && std::isfinite(tankDistance) && anchorDistance >= 0 && tankDistance >= 0 &&
           anchorDistance <= 45 && tankDistance <= 30;
}

inline bool AuthorizedPack(unsigned target, unsigned other, float distance)
{
    if (!std::isfinite(distance) || distance < 0)
        return false;
    return (target == 11671 && other == 11671 && distance <= 15) ||
           (target == 11988 && other == 11672 && distance <= 80);
}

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
