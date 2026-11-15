#!/usr/bin/env python3
"""Generate an inert cohort plan, never an installed identity inventory or accounts."""
import argparse,json
from pathlib import Path

def plan():
    profiles=[]
    camps={45:dict(x=-1676.96,y=-2543.34,z=60.6224,radius=66.09,entry=2559),267:dict(x=-679.31,y=-1446.81,z=63.9523,radius=60.0,entry=2350)}
    for zone,level,high in [(45,31,39),(267,22,29)]:
        for faction,races in [('alliance',[(1,1),(1,8),(1,5),(1,4),(1,9)]),('horde',[(5,1),(5,8),(5,5),(5,4),(5,9)])]:
            for n,(race,cls) in enumerate(races,1):
                profiles.append(dict(id=f'zone-{zone}-{faction}-{n}',enabled=False,purpose='grinding',fixed_zone=zone,band_min=level,band_max=high,seed_level=level,starter_gear_id=({1:(63,65),4:(33,34),5:(70,72),8:(49,50),9:(37,38)}[cls][0 if level==22 else 1]),race=race,class_id=cls,map=0,
                    provisioning='not_created',account_id=None,char_guid=None,created_at=None,x=camps[zone]['x'],y=camps[zone]['y'],z=camps[zone]['z'],radius=camps[zone]['radius'],spawn=dict(source_entry=camps[zone]['entry'],validation='catalog_ground_candidate_pending_native_walk_probe'),gear_validation='pending_native_legal_level_equipment',support_validation='pending'))
    return dict(schema_version=1,kind='inert_zone_cohort_plan',enabled=False,deployable=False,profiles=profiles,
        next_steps=['native dedicated WB accounts and characters','verify pristine identity before Bootstrap','choose same-zone native camp and exit route','native level-appropriate PvE equipment, spells and supplies readback','canary one per faction, then five','publish real inventory only after review'])
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('--out',required=True);args=parser.parse_args();out=Path(args.out)
    if out.exists():raise SystemExit('refusing to overwrite existing plan')
    out.write_text(json.dumps(plan(),indent=2)+'\n')
