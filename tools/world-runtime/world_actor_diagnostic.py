#!/usr/bin/env python3
"""Read persisted native actor snapshots; never call SOAP, SQL or log into a client."""
import argparse
import json
import math
from pathlib import Path
import time

def diagnose(status, profiles, now, stamp, observer=None):
    configured={int(p['char_guid']):p for p in profiles['profiles']}
    actors=[]
    for actor in status['profiles']:
        guid=int(actor['char_guid']); profile=configured.get(guid)
        row=dict(actor); identity=actor.get('identity') or {}
        row['identity_matches_config']=bool(profile and identity.get('account_id')==profile.get('account_id') and identity.get('created_at')==profile.get('created_at')) if identity else None
        row['snapshot_age_seconds']=max(0,now-stamp)
        row['verification']={'runtime_identity':row['identity_matches_config'], 'talents51':actor.get('spent_talent_points')==51 and actor.get('free_talent_points')==0 if actor.get('level')==60 else None,'visible_to_observer':None}
        if observer and actor.get('map')==observer[0] and actor.get('position'):
            row['observer_distance_3d']=math.dist(actor['position'],observer[1:])
        row['visibility_limit']='Distance/WHO/snapshot do not prove client create, LOS, model rendering or visual visibility.'
        actors.append(row)
    return {'source':'native status snapshot; no active queries','snapshot_age_seconds':max(0,now-stamp),'counts':status['counts'],'actors':actors}

def main():
    p=argparse.ArgumentParser();p.add_argument('--status',default='/workspace/vmangos/run/world-bots-status.json');p.add_argument('--profiles',default='/workspace/vmangos/_install/etc/world-bot-profiles.json');p.add_argument('--observer',nargs=4,type=float,metavar=('MAP','X','Y','Z'));p.add_argument('--guid',type=int);a=p.parse_args()
    status=Path(a.status);report=diagnose(json.loads(status.read_text()),json.loads(Path(a.profiles).read_text()),time.time(),status.stat().st_mtime,a.observer)
    if a.guid: report['actors']=[r for r in report['actors'] if int(r['char_guid'])==a.guid]
    print(json.dumps(report,ensure_ascii=False,indent=2))
if __name__=='__main__': main()
