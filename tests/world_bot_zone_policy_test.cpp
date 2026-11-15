#include "WorldBotZonePolicy.h"
#include <cassert>
int main(){using namespace WorldBotZonePolicy;
 assert(Valid(0,1,1,9,true));assert(Valid(45,0,31,39,true));assert(Valid(267,0,22,29,true));
 assert(!Valid(45,0,30,39,true));assert(!Valid(267,0,20,29,true));assert(!Valid(45,1,30,39,true));assert(!Valid(45,0,20,29,true));assert(!Valid(267,0,22,29,false));assert(!Valid(14,1,20,29,true));
 assert(Camp(45,45));assert(!Camp(45,267));assert(Camp(0,267));
 assert(!Retire(45,39,39));assert(Retire(45,40,39));assert(!Retire(0,40,39));
 assert(Slot(0,"one","r2-c1-b30")=="r2-c1-b30");
 assert(Slot(45,"one","r2-c1-b30")!=Slot(267,"one","r2-c1-b30"));
 assert(Slot(45,"one","r2-c1-b30")!=Slot(45,"two","r2-c1-b30"));
}
