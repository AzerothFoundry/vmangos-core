#ifndef MATERIAL_SUPPLY_POLICY_H
#define MATERIAL_SUPPLY_POLICY_H
namespace MaterialSupplyPolicy {
inline bool Active(bool active,bool firstObservation,unsigned count,unsigned low,unsigned target) {
    if(count>=target)return false;
    return active || count<low || firstObservation;
}
}
#endif
