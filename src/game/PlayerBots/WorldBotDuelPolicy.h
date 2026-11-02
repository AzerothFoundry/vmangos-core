#ifndef WORLD_BOT_DUEL_POLICY_H
#define WORLD_BOT_DUEL_POLICY_H
#include <cmath>
namespace WorldBotDuelPolicy {
inline bool ReturnToCenter(float distance,bool returning){return std::isfinite(distance)&&(distance>60.0f||(returning&&distance>10.0f));}
}
#endif
