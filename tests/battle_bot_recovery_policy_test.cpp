#include "BattleBotRecoveryPolicy.h"
#include <cassert>
int main(){BattleBotRecoveryPolicy::State s;
s.Observe(1,true,false);s.Failed(100);s.Failed(101);assert(s.failures==1);s.Failed(5100);s.Failed(10100);assert(!s.Due(30099));s.Failed(30100);assert(s.Due(30100));
s.Observe(1,true,true);assert(!s.tracking);s.Failed(40000);s.Failed(45000);s.Failed(50000);s.Observe(1,false,false);assert(!s.Due(80000));
s.Observe(1,true,false);s.Failed(90000);s.Failed(95000);s.Failed(100000);s.Failed(120000);assert(s.Due(120000));s.Recovered(120000);assert(s.recoveries==1);
s.Failed(130000);s.Failed(135000);s.Failed(140000);assert(!s.Due(419999));s.Failed(420000);assert(s.Due(420000));s.Recovered(420000);s.Failed(430000);s.Failed(435000);s.Failed(440000);assert(!s.Due(800000));
s.Observe(2,true,false);assert(s.recoveries==0&&!s.tracking);
}
