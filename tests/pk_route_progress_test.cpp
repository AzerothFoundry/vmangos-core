#include "PKRouteProgressPolicy.h"
#include <cassert>
int main(){assert(PKRouteProgressPolicy::Reset(false,0,true));assert(PKRouteProgressPolicy::Reset(true,100,true));assert(PKRouteProgressPolicy::Reset(false,100,false));for(unsigned backoff=5000;backoff<60000;backoff+=5000)assert(!PKRouteProgressPolicy::Reset(false,100,true));}
