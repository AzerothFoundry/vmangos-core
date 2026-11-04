#!/usr/bin/env python3
"""Read-only spell ownership audit; operator supplies original native DBC files."""
import argparse,json,struct
from pathlib import Path
def rows(p):
 b=Path(p).read_bytes();assert b[:4]==b'WDBC';n,f,s,_=struct.unpack_from('<4I',b,4);return [struct.unpack_from('<'+str(f)+'I',b,20+i*s) for i in range(n)]
def main():
 p=argparse.ArgumentParser();p.add_argument('--catalog',required=True);p.add_argument('--talent-dbc',required=True);p.add_argument('--talent-tab-dbc',required=True);p.add_argument('--skill-ability-dbc',required=True);p.add_argument('--skill-race-class-dbc',required=True);p.add_argument('--chain-json',required=True);a=p.parse_args()
 ts=rows(a.talent_dbc);tabs={r[0]:r for r in rows(a.talent_tab_dbc)};abilities=rows(a.skill_ability_dbc);srci=rows(a.skill_race_class_dbc);chain={r[0]:r for r in json.loads(Path(a.chain_json).read_text())};root=lambda s:chain.get(s,[s,0,s])[2]or s
 talentclass={root(s):tabs[t[1]][12] for t in ts for s in t[4:9] if s};result=[]
 for b in json.loads(Path(a.catalog).read_text()):
  bit=1<<(b['class_id']-1);selected={root(x['spellId']) for x in b['talents']};counts={};excluded=[]
  for spell in b['spells']:
   links=[r for r in abilities if r[2]==spell]
   assert not any(r[3] or r[5] for r in links),('race-restricted common spell',spell)
   if root(spell) in talentclass:
    assert root(spell) in selected and talentclass[root(spell)]&bit;kind='selected_talent_or_trained_rank'
   elif any(r[4]&bit and not r[6] for r in links):kind='explicit_owner_class_mask'
   elif any(any(s[1]==r[1] and s[3]&bit for s in srci) for r in links):kind='owner_class_skill_line'
   elif spell==33391 and any(r[1]==762 for r in links):kind='native_level60_riding'
   else:raise AssertionError(('unproven owner spell',b['id'],spell,links))
   counts[kind]=counts.get(kind,0)+1
  result.append(dict(id=b['id'],class_id=b['class_id'],counts=counts,racial_common_spells=0,unproven_owner_spells=0))
 print(json.dumps(dict(status='STATIC_OWNER_AUDIT_PASS',builds=result,native_runtime_verified=False),indent=2))
if __name__=='__main__':main()
