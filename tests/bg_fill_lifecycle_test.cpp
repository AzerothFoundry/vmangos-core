#include "BgFillLifecycle.h"
#include <cassert>
#include <iostream>
using namespace BgFillLifecycle;
int main(){
 Population p;p.target=10;p.humans={{1,0}};p.ownBots={{9,10}};
 auto plan=Decide(p);assert(!plan.cleanup&&!plan.add[0]&&!plan.retire[0]);
 p.humans[0]=2;plan=Decide(p);assert(!plan.cleanup&&plan.retire[0]==1&&plan.retire[1]==0&&plan.budget[0]==8); // late human displaces one own bot only
 p.ownBots[0]=8;assert(!Decide(p).retire[0]);
 p.humans[0]=1;plan=Decide(p);assert(!plan.cleanup&&plan.add[0]==1); // owner left but other human stays
 p.humans={{0,1}};assert(!Decide(p).cleanup); // unrelated human in opposite team is still a participant
 Location q;q.sameQueue=true;q.sameBracket=true;q.invitedInstance=77;
 assert(PendingFor(77,q));q.invitedInstance=88;assert(!PendingFor(77,q));
 q.invitedInstance=0;q.desiredInstance=88;assert(!PendingFor(77,q));
 q.desiredInstance=0;assert(!PendingFor(77,q)); // other unrelated same-bracket queue is not this instance
 q.requestMember=true;assert(PendingFor(77,q));q.cancelled=true;assert(!PendingFor(77,q));
 q.cancelled=false;q.currentInstance=88;assert(!PendingFor(77,q));
 q.currentInstance=0;q.sameQueue=false;assert(!PendingFor(77,q));q.sameQueue=true;q.sameBracket=false;assert(!PendingFor(77,q));
 p.humans={{0,0}};p.pending={{1,0}};assert(!Decide(p).cleanup); // pending initial cohort survives arrival window
 p.pending={{0,0}};assert(Decide(p).cleanup); // genuinely empty, even though bots remain
 p.humans={{1,1}};p.ended=true;assert(Decide(p).cleanup); // normal match end
 p.ended=false;p.humans={{10,0}};p.foreignBots={{1,0}};plan=Decide(p);assert(plan.budget[0]==0&&plan.retire[0]==1&&!plan.add[0]);
 p.humans={{1,0}};p.foreignBots={{0,0}};p.ownBots={{0,0}};plan=Decide(p);assert(plan.add[0]==1&&plan.add[1]==1); // bounded refill, not a new full batch
 std::cout<<"late join / owner leave / foreign queue-instance / scoped cancel / pending / empty / end lifecycle PASS\n";
}
