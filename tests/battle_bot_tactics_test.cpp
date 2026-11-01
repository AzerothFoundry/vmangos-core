// Compile the same production policy, without game-engine adapters:
// c++ -std=c++14 -DBATTLEBOT_TACTICS_POLICY_ONLY -Isrc/game/PlayerBots  
//   src/game/PlayerBots/BattleBotTactics.cpp tests/battle_bot_tactics_test.cpp -o /tmp/battle_bot_tactics_test
#include "BattleBotTactics.h"
#include <cassert>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
using namespace BattleBotTactics;
int main()
{
    // Tiers are assigned by the engine adapter (AB capper/human/ordinary).
    Rank capper{100,0,9,false,0}, human{80,1,0,true,9000}, close{70,2,0,false,0};
    assert(Better(capper,human));assert(Better(human,close));
    Rank farHealer{60,2,1,true,9999};assert(Better(close,farHealer));
    Rank healer{80,2,0,true,0}, damage{90,2,0,false,9000};
    assert(Better(healer,damage));
    Rank damageMore{91,2,0,false,9001};assert(Better(damageMore,damage));
    Rank tie{89,2,0,false,9000};assert(Better(tie,damage));assert(!Better(damage,tie));
    assert(!ShouldSwitch(damage,damage,99999));
    assert(!ShouldSwitch(tie,damage,1999));assert(ShouldSwitch(tie,damage,2000));
    assert(ShouldSwitch(capper,damage,0));assert(!ShouldSwitch(damage,capper,99999));
    assert(DistanceBucket(9.99f)==1);assert(DistanceBucket(10)==2);
    assert(DistanceBucket(-1)==0);assert(DistanceBucket(std::numeric_limits<float>::infinity())==std::numeric_limits<unsigned>::max());
    // A high-priority distant rescue is ineligible for a defender before ranking.
    assert(InGuardLeash(30));assert(!InGuardLeash(30.01f));assert(!InGuardLeash(NAN));
    std::array<bool,5> owned{{true,true,false,false,false}};
    GuardCandidate a,b,c;a.guid=10;b.guid=11;c.guid=12;c.healer=true;
    a.distance.fill(100);b.distance.fill(10);c.distance.fill(1);
    auto guards=AssignGuards(owned,Assignments{}, {a,b,c});
    assert(guards[0]==11 && guards[1]==10 && !guards[2]);
    // Sticky ownership avoids reshuffling every second as actors move.
    a.distance.fill(0);b.distance.fill(900);
    assert(AssignGuards(owned,guards,{a,b,c})==guards);
    b.alive=false;auto replaced=AssignGuards(owned,guards,{a,b,c});
    assert(replaced[0]==12 && replaced[1]==10);
    auto left=AssignGuards(owned,guards,{a,c});assert(left==replaced);
    owned[1]=false;auto lost=AssignGuards(owned,replaced,{a,b,c});assert(lost[1]==0);
    auto shortage=AssignGuards({{true,true,true,true,true}},Assignments{}, {a});
    unsigned count=0;for(auto guid:shortage)if(guid){++count;assert(guid==10);}assert(count==1);
    assert(WsgPriority(true,true,true)==0);
    assert(WsgPriority(false,true,true)==1);
    assert(WsgPriority(false,false,true)==2);
    assert(WsgPriority(false,false,false)==3);
    assert(WsgAttackAllowed(false,false,50));
    assert(WsgAttackAllowed(true,true,10));assert(!WsgAttackAllowed(true,true,10.01f));
    assert(!WsgAttackAllowed(true,false,2));assert(!WsgAttackAllowed(false,true,NAN));
    assert(WsgStandOff(WsgTask::Recover,true)==25 && WsgStandOff(WsgTask::Recover,false)==10);
    assert(WsgStandOff(WsgTask::Recover,true,true)==3 && WsgStandOff(WsgTask::Recover,false,true)==3);
    assert(WsgStandOff(WsgTask::Escort,true)==18 && WsgStandOff(WsgTask::Midfield,true)==28);
    Rank flag{1,WsgPriority(true,false,false),9,false,0};
    Rank carrierAttacker{2,WsgPriority(false,true,true),0,false,0};
    Rank playerAttacker{3,WsgPriority(false,false,true),0,true,9999};
    assert(Better(flag,carrierAttacker) && Better(carrierAttacker,playerAttacker));
    assert(ShouldSwitch(flag,playerAttacker,0));
    std::vector<WsgCandidate> roster={{1,1,false},{2,8,false},{3,9,false},{4,4,false},{5,11,false},{6,3,false},{7,7,false},{8,1,false},{9,5,true},{10,11,true}};
    auto squads=AssignWsgSquads(roster);
    unsigned flagCount=0,midCount=0,flagHeal=0,midHeal=0;
    for(auto const& c:roster)if(squads.at(c.guid)==WsgSquad::Flag){++flagCount;if(c.healer)++flagHeal;}else{++midCount;if(c.healer)++midHeal;}
    assert(flagCount==5 && midCount==5 && flagHeal==1 && midHeal==1);
    assert(squads.at(4)==WsgSquad::Flag && squads.at(5)==WsgSquad::Flag && squads.at(6)==WsgSquad::Flag);
    std::reverse(roster.begin(),roster.end());assert(AssignWsgSquads(roster)==squads);
    assert(AssignWsgSquads({}).empty());
    assert(AssignWsgSquads({{1,1,false}}).at(1)==WsgSquad::Flag);
    auto odd=AssignWsgSquads({{1,1,false},{2,1,false},{3,1,false},{4,5,true},{5,7,true}});
    unsigned oddFlags=0;for(auto const& a:odd)if(a.second==WsgSquad::Flag)++oddFlags;assert(oddFlags==3);
    assert(PlanWsgTask(WsgSquad::Flag,false,false,false)==WsgTask::Capture);
    assert(PlanWsgTask(WsgSquad::Midfield,false,false,false)==WsgTask::Midfield);
    assert(PlanWsgTask(WsgSquad::Flag,false,false,true)==WsgTask::Recover);
    assert(PlanWsgTask(WsgSquad::Midfield,false,false,true)==WsgTask::Midfield);
    assert(PlanWsgTask(WsgSquad::Flag,false,true,true)==WsgTask::Recover);
    assert(PlanWsgTask(WsgSquad::Midfield,false,true,true)==WsgTask::Midfield);
    assert(PlanWsgTask(WsgSquad::Flag,false,true,true,2)==WsgTask::Escort);
    assert(PlanWsgTask(WsgSquad::Flag,false,true,true,4)==WsgTask::Midfield);
    assert(PlanWsgTask(WsgSquad::Flag,true,true,true)==WsgTask::Return);
    // Escort attacks are constrained to the carrier, not just distance to bot.
    assert(WsgObjectiveCombatAllowed(WsgTask::Escort,30,30,false));
    assert(!WsgObjectiveCombatAllowed(WsgTask::Escort,30.1f,10,true));
    assert(!WsgObjectiveCombatAllowed(WsgTask::Escort,10,31,false));
    assert(WsgObjectiveCombatAllowed(WsgTask::Escort,10,31,true));
    assert(!WsgObjectiveCombatAllowed(WsgTask::Recover,45.1f,10,true));
    assert(!WsgObjectiveCombatAllowed(WsgTask::Midfield,90,90,false));
    assert(!WsgObjectiveCombatAllowed(WsgTask::Escort,NAN,10,true));
    assert(WsgNeedsRegroup(WsgTask::Escort,30.1f));
    assert(WsgNeedsRegroup(WsgTask::Recover,31));
    assert(!WsgNeedsRegroup(WsgTask::Escort,30));
    assert(!WsgNeedsRegroup(WsgTask::Midfield,100));
    std::array<AbState,5> nodes;nodes.fill(AbState::Neutral);
    std::array<float,5> costs{{50,30,20,100,70}};
    assert(AbAdvanceNode(true,nodes,costs,4)==0);
    assert(AbAdvanceNode(false,nodes,costs,4)==2);
    nodes[0]=AbState::FriendlyContested;assert(AbAdvanceNode(true,nodes,costs,4)==1);
    nodes[1]=AbState::FriendlyOccupied;assert(AbChooseSide(nodes,costs,-1)==4);
    assert(AbAdvanceNode(true,nodes,costs,4)==4);
    costs[3]=1;assert(AbChooseSide(nodes,costs,4)==4); // shared sticky third point
    costs[4]=INFINITY;assert(AbChooseSide(nodes,costs,4)==3);costs[4]=70;
    nodes[3]=AbState::FriendlyContested;assert(AbChooseSide(nodes,costs,-1)==3);
    assert(AbAdvanceNode(true,nodes,costs,3)==2); // wood secured: enemy home before neutral mine
    nodes[3]=AbState::EnemyContested;assert(AbAdvanceNode(true,nodes,costs,3)==3); // retake chosen third
    nodes[0]=AbState::EnemyContested;assert(AbAdvanceNode(true,nodes,costs,3)==0);
    nodes[0]=AbState::FriendlyOccupied;nodes[1]=AbState::EnemyOccupied;assert(AbAdvanceNode(true,nodes,costs,3)==1);
    nodes[1]=nodes[2]=nodes[3]=AbState::FriendlyOccupied;assert(AbAdvanceNode(true,nodes,costs,3)==4);
    nodes.fill(AbState::FriendlyOccupied);assert(AbAdvanceNode(true,nodes,costs,3)==-1);
    assert(AbSecured(AbState::FriendlyContested));assert(!AbSecured(AbState::EnemyContested));
    assert(AbAdvanceAttackAllowed(55,false));assert(!AbAdvanceAttackAllowed(56,false));assert(AbAdvanceAttackAllowed(99,true));
    assert(WsgSupportEligible(100,1500));assert(!WsgSupportEligible(100.1f,1500));
    assert(WsgSupportEligible(500,1233.88f));assert(!WsgSupportEligible(500,1450));
    Rank body{500,3,15,false,0},pet{501,0,0,false,99999};pet.playerBody=false;
    assert(Better(body,pet));assert(!Better(pet,body));assert(ShouldSwitch(body,pet,0));
    assert(!WsgObjectiveCombatAllowed(WsgTask::Midfield,81,10,false));
    assert(!MountSavesTime(3,7,14,0));assert(!MountSavesTime(20,7,14,3));
    assert(MountSavesTime(100,7,14,3));assert(!MountSavesTime(100,14,14,0));
    assert(!MountSavesTime(100,20,14,3));assert(!MountSavesTime(NAN,7,14,3));
    assert(MountSavesTime(100,7,14,0));assert(!MountSavesTime(100,7,14,10));
    assert(!RouteNeedsRefresh(true,10,6000));assert(!RouteNeedsRefresh(true,0,5999));
    assert(RouteNeedsRefresh(true,0.9f,6000));assert(RouteNeedsRefresh(false,10,0));
    RollingDamage window;
    window.Add(1,10,100,1000);window.Add(1,10,200,2000);window.Add(2,10,999,2000);
    assert(window.Get(1,10,15999)==300);assert(window.Get(1,10,16000)==200);
    assert(window.Get(1,10,17000)==0);assert(window.Get(2,10,17000)==0);
    window.Add(1,10,0,20000);window.Add(1,0,999,20000);assert(window.Get(1,10,20000)==0);
    window.Add(1,10,0xffffffffu,20001);window.Add(1,10,0xffffffffu,20002);
    assert(window.Get(1,10,20003)==8589934590ull);assert(window.Get(1,11,20003)==0);
    window.Prune(35002);assert(window.Get(1,10,35002)==0);
    std::cout<<"PASS: production priority/stable-target/hysteresis, guard assignment/leash, 15-second effective-damage window\n";
}
