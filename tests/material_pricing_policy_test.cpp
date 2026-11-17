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
}
