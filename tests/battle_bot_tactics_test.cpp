// Compile the same production policy, without game-engine adapters:
// c++ -std=c++14 -DBATTLEBOT_TACTICS_POLICY_ONLY -Isrc/game/PlayerBots  
//   src/game/PlayerBots/BattleBotTactics.cpp tests/battle_bot_tactics_test.cpp -o /tmp/battle_bot_tactics_test
#include "BattleBotTactics.h"
#include <cassert>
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
