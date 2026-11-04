#!/usr/bin/env python3
"""Read-only static gear audit. Native CanUse/CanEquip and runtime readback still required."""
import argparse,json
from pathlib import Path
WEAPONS={1:{0,1,2,3,4,5,6,7,8,10,13,15,16,18},2:{0,1,4,5,6,7,8},3:{0,1,2,3,6,7,8,10,13,15,18},4:{2,3,4,7,13,15,16,18},5:{4,10,15,19},7:{0,4,5,10,13,15},8:{7,10,15,19},9:{7,10,15,19},11:{4,5,10,13,15}}
ARMOR={1:{0,1,2,3,4,6},2:{0,1,2,3,4,6,7},3:{0,1,2,3},4:{0,1,2},5:{0,1},7:{0,1,2,3,6,9},8:{0,1},9:{0,1},11:{0,1,2,8}}
SLOTS={0:{1},1:{2},2:{3},3:{4},4:{5,20},5:{6},6:{7},7:{8},8:{9},9:{10},10:{11},11:{11},12:{12},13:{12},14:{16},15:{13,17,21},16:{13,14,22,23},17:{15,25,26,28}}
def audit(gears,facts,mapping,builds):
 F={x['entry']:x for x in facts};B={x['id']:x for x in builds};G={x['id']:x for x in gears};result=[]
 assert len(G)==32 and len(mapping)==80
 for g in gears:
  cls=g['class_id'];b=B[g['spec_id']];assert b['class_id']==cls and b['role']==g['role'];slots={x['slot']:x['item'] for x in g['items']};assert len(slots)==len(g['items'])
  assert 15 in slots and all(x in slots for x in (0,2,4,5,6,7,8,9,10,11,12,13,14))
  if F[slots[15]]['inventory_type']==17:assert 16 not in slots
  requirements=[]
  for x in g['items']:
   i=F[x['item']];assert i['required_level']<=60 and i['patch']<=10
   assert i['allowable_class']<0 or i['allowable_class']&(1<<(cls-1)),(g['id'],i['entry'],'class')
   assert i['inventory_type'] in SLOTS[x['slot']],(g['id'],x['slot'],i['entry'],'slot')
   if i['class']==2:assert i['subclass'] in WEAPONS[cls],(g['id'],i['entry'],'weapon')
   if i['class']==4:assert i['subclass'] in ARMOR[cls],(g['id'],i['entry'],'armor')
   assert i['required_honor_rank']<=18
   assert not i['required_skill'] and not i['required_skill_rank'] and not i['required_spell'] and not i['required_city_rank'],(g['id'],i['entry'],'unhandled prerequisite')
   if i['required_reputation_faction']:requirements.append([i['entry'],i['required_reputation_faction'],i['required_reputation_rank']])
   if i['name'].startswith('Grand Marshal'):assert g['team']==469
   if i['name'].startswith('High Warlord'):assert g['team']==67
  if cls==1:assert F[slots[15]]['subclass']==8 and F[slots[15]]['inventory_type']==17
  if b['name'].endswith('Dagger'):assert all(F[slots[k]]['subclass']==15 for k in (15,16))
  if g['role']==4:assert slots[15] in (23454,23464) and slots[16] in (18825,18826,23453,23469)
  result.append(dict(gear_id=g['id'],spec_id=g['spec_id'],slots=len(slots),level_class_slot_weapon_checks=True,reputation_requirements=requirements,native_equipped=False))
 for p in mapping:
  g=G[p['gear_id']];assert p['class_id']==g['class_id'] and p['role']==g['role'] and p['spec_id']==g['spec_id'];bit=1<<(p['race_id']-1)
  for x in g['items']:
   i=F[x['item']];assert i['allowable_race']<0 or i['allowable_race']&bit,(p,i['entry'],'race')
 return result
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--data-dir',type=Path,required=True);a=p.parse_args();d=a.data_dir
 load=lambda n:json.loads((d/n).read_text())
 print(json.dumps(dict(status='STATIC_GEAR_AUDIT_PASS',gear=audit(load('pvp-gear-catalog.json'),load('pvp-gear-item-facts.json'),load('pvp-profile-mapping.json'),load('pvp-build-catalog.json')),native_verified=False),indent=2))
