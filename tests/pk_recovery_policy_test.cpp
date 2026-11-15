#include "PKRecoveryPolicy.h"
#include <cassert>
int main(){
 using PKRecoveryPolicy::SupportFloor;
 assert(std::fabs(SupportFloor(15.5167f,20.2769f,15.5167f,-200000.f)-15.5167f)<.001f); // roof + real interior
 assert(std::fabs(SupportFloor(15.5f,15.4f,-200000.f,-200000.f)-15.4f)<.001f); // terrain support
 assert(std::fabs(SupportFloor(15.5f,20.f,14.f,15.45f)-15.45f)<.001f); // dynamic near expected
 assert(!std::isfinite(SupportFloor(15.5f,20.f,20.2769f,-200000.f))); // roof is not support
 assert(!std::isfinite(SupportFloor(15.5f,-200000.f,-200000.f,-200000.f)));
 assert(!std::isfinite(SupportFloor(std::numeric_limits<float>::quiet_NaN(),1,2,3)));
 PKRecoveryPolicy::FailureWindow failure;
 failure.Failed(1000,1,{{0,0,0}});failure.Failed(2000,1,{{1,0,0}});assert(failure.since==1000);
 failure.Observe(1,{{4,0,0}});assert(!failure.tracking&&failure.since==0);
 failure.Failed(90000,1,{{4,0,0}});assert(failure.since==90000); // old failure cannot license new point
 failure.Observe(0,{{4,0,0}});assert(!failure.tracking);
 uint32_t since=0;assert(!PKRecoveryPolicy::DuelForfeitDue(1000,since,true,false));
 assert(!PKRecoveryPolicy::DuelForfeitDue(60999,since,true,false));
 assert(PKRecoveryPolicy::DuelForfeitDue(61000,since,true,false));
 assert(!PKRecoveryPolicy::DuelForfeitDue(61000,since,true,true)); // position / HP progress
 assert(!PKRecoveryPolicy::DuelForfeitDue(121000,since,false,false)); // cast/control/human exclusion
 assert(since==0);
 using PKRecoveryPolicy::Stranded;
 assert(!Stranded(true,true,1000,30999,0,0,500));
 assert(Stranded(true,true,1000,31000,0,0,500));
 assert(!Stranded(false,true,1000,31000,0,0,500));
 assert(!Stranded(true,false,1000,31000,0,0,500));
 assert(!Stranded(true,true,1000,31000,2,0,500));
 assert(!Stranded(true,true,1000,31000,1,201,500));
 assert(Stranded(true,true,1000,31000,1,200,500));
 assert(!Stranded(true,true,1000,31000,1,600,500)); // clock rollback
 assert(Stranded(true,true,0xfffff000u,0xfffff000u+30000u,0,0,500));
}
