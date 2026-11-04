#!/usr/bin/env python3
"""Read-only audit of configured 1.12 PvP talent allocations against operator-owned DBCs.
Never connects to the server or applies SQL. DBC files remain outside the repository.
"""
import argparse,hashlib,json,struct
from pathlib import Path

def rows(path):
 b=path.read_bytes();assert b[:4]==b'WDBC';n,f,size,_=struct.unpack_from('<4I',b,4)
 assert size==f*4 and len(b)>=20+n*size
 return [struct.unpack_from('<'+str(f)+'I',b,20+i*size) for i in range(n)]

def audit(catalog,talents,tabs):
 t={r[0]:r for r in talents};tab={r[0]:r for r in tabs};ids=set();results=[]
 for b in catalog:
  assert b['id'] not in ids;ids.add(b['id']);alloc={r['talentId']:r['rank'] for r in b['talents']}
  assert len(alloc)==len(b['talents']) and sum(alloc.values())==51
  for choice in b['talents']:
   tid,n=choice['talentId'],choice['rank'];r=t[tid];maximum=len([s for s in r[4:9] if s])
   assert 1<=n<=maximum and choice['spellId']==r[3+n]
   assert tab[r[1]][12]&(1<<(b['class_id']-1))
   assert sum(v for k,v in alloc.items() if t[k][1]==r[1] and t[k][2]<r[2])>=5*r[2]
   for i in range(3):assert not r[13+i] or alloc.get(r[13+i],0)>=r[16+i]+1
  learned={}
  for tid,zero_rank in b['learnTalentOrder']:
   r=t[tid];assert zero_rank==learned.get(tid,0)
   assert sum(v for k,v in learned.items() if t[k][1]==r[1] and t[k][2]<r[2])>=5*r[2]
   for i in range(3):assert not r[13+i] or learned.get(r[13+i],0)>=r[16+i]+1
   learned[tid]=zero_rank+1
  assert learned==alloc and len(b['learnTalentOrder'])==51
  assert len(set(b['spells']))==len(b['spells']) and all(0<x<65536 for x in b['spells'])
  assert set(r['spellId'] for r in b['talents']).issubset(b['spells'])
  results.append(dict(id=b['id'],class_id=b['class_id'],points=51,valid_class_rank_tier_prerequisite=True,valid_learn_order=True,spell_rows=len(b['spells']),native_runtime_verified=False))
 return results

if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--catalog',type=Path,required=True);p.add_argument('--talent-dbc',type=Path,required=True);p.add_argument('--talent-tab-dbc',type=Path,required=True);args=p.parse_args()
 result=audit(json.loads(args.catalog.read_text()),rows(args.talent_dbc),rows(args.talent_tab_dbc))
 print(json.dumps(dict(status='STATIC_AUDIT_PASS',builds=result,dbc_sha256={x.name:hashlib.sha256(x.read_bytes()).hexdigest() for x in (args.talent_dbc,args.talent_tab_dbc)},limitations='This validates configuration against native DBC and rank order; it does not execute Player::LearnTalent, equip gear, or certify PvP tactics.'),indent=2))
