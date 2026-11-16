#include "TowerGraveRecoveryPolicy.h"
#include <cassert>
int main(){TowerGraveRecoveryPolicy::State s;
s.Observe(1000,true,{{0,0,0}},true,1000);s.Observe(1001,true,{{0,0,0}},true,1000);assert(s.failures==1);
s.Observe(16000,true,{{0,0,0}},true,16000);s.Observe(31000,true,{{0,0,0}},true,31000);assert(s.Due(31000));
s.Attempt(31000);assert(!s.Due(31001));assert(s.Due(41000));assert(!s.Due(41001));
s.Recovered(41000);assert(s.recoveries==1);s.Observe(50000,true,{{0,0,0}},true,50000);s.Observe(65000,true,{{0,0,0}},true,65000);s.Observe(80000,true,{{0,0,0}},true,80000);assert(!s.Due(80000));
s.Observe(81000,false,{{0,0,0}},true,81000);assert(!s.tracking);
s.Observe(90000,true,{{0,0,0}},true,90000);s.Observe(91000,true,{{4,0,0}},false,0);assert(!s.tracking);
}
