#include "MaterialPricingPolicy.h"
#include <cassert>
#include <cmath>
int main() {
 using namespace MaterialPricingPolicy;
 assert(Adjust(1,1,.02,1,5,false,.5,3)==1);
 assert(std::abs(Adjust(1,1,.02,5,5,false,.5,3)-1.1)<1e-9);
 assert(std::abs(Adjust(1,0,.02,0,5,true,.5,3)-.95)<1e-9);
 assert(Adjust(3,1,.02,5,5,false,.5,3)==3);
 assert(Adjust(.5,0,.02,0,5,true,.5,3)==.5);
 assert(std::abs(Ewma(0,1,3600,3600)-.5)<1e-9);
 assert(Ewma(1,0,0,3600)==1);
 // Expensive goods hit the absolute cap; cheap goods hit the percentage cap.
 Limits limits;limits.increaseCopper=100;limits.decreaseCopper=30;
 assert(std::abs(Adjust(1,1,.02,5,5,false,.5,3,10000,limits)-1.01)<1e-9);
 assert(std::abs(Adjust(1,0,.02,5,5,false,.5,3,10000,limits)-.997)<1e-9);
 assert(std::abs(Adjust(1,1,.02,5,5,false,.5,3,100,limits)-1.1)<1e-9);
 assert(std::abs(Adjust(1,0,.02,0,5,true,.5,3,100,limits)-.95)<1e-9);
 assert(Adjust(1,1,.02,1,5,false,.5,3,10000,limits)==1);
 assert(Adjust(1,1,.02,5,5,false,.5,3,0,limits)==1);
 for(double copper:{1.,11.,101.,10001.}) {
   double up=Adjust(1,1,.02,5,5,false,.5,3,copper,limits)*copper;
   double down=Adjust(1,0,.02,0,5,true,.5,3,copper,limits)*copper;
   assert(std::ceil(up-1e-7)-copper<=copper*limits.increasePercent+1e-7);
   assert(copper-std::ceil(down-1e-7)<=copper*limits.decreasePercent+1e-7);
 }
 assert(Adjust(1,1,.02,5,5,false,.5,3,1,limits)==1);
 // Whole-stack rounding preserves a 201c/20 stack baseline without rounding to220c.
 auto stackLimits=limits;stackLimits.increaseCopper*=20;stackLimits.decreaseCopper*=20;
 assert(std::ceil(201*Adjust(1,1,.02,5,5,false,.5,3,201,stackLimits)-1e-7)==221);
 assert(std::ceil(201*Adjust(1,0,.02,0,5,true,.5,3,201,stackLimits)-1e-7)==191);
}
