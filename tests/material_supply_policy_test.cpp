#include "MaterialSupplyPolicy.h"
#include <cassert>
int main(){using MaterialSupplyPolicy::Active;
assert(!Active(false,false,40,40,80));assert(Active(false,false,39,40,80));
assert(Active(true,false,70,40,80));assert(!Active(true,false,80,40,80));
assert(Active(false,true,70,40,80));assert(!Active(false,true,80,40,80));
assert(Active(false,false,19,20,20));assert(!Active(false,false,20,20,20));
// A capped batch reaches 70, remains latched, then reaches 80 next minute.
unsigned stock=20;bool latch=Active(false,false,stock,40,80);
stock+=50;assert(stock==70 && Active(latch,false,stock,40,80));
stock+=10;assert(!Active(latch,false,stock,40,80));
// Restart with no surviving latch still reconstructs partial fill intent.
assert(Active(false,true,70,40,80));
// Healthy stock at the exact low mark never triggers a new refill.
assert(!Active(false,false,40,40,80));
}
