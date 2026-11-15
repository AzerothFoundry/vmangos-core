#pragma once
namespace PartyBotEngagementPolicy {
inline bool Combat(bool own,bool group){return own||group;}
inline bool Regroup(bool ranged,bool pursued,bool casting,bool controlled,bool foreignMotion,bool nearTank){return ranged&&pursued&&!casting&&!controlled&&!foreignMotion&&!nearTank;}
inline bool TotemLeaving(bool combat,bool moving,bool leaderAway){return !combat&&moving&&leaderAway;}
inline unsigned RescueTier(bool endangered,bool healer){return endangered?0:healer?1:2;}
}
