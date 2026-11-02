#!/usr/bin/env python3
"""WB86-only repair. Default is read-only dry-run. MyISAM writes are NOT atomic.
If interrupted, keep World paused and inspect the backup/progress before resuming.
Never deletes a character, mail envelope, item instance, spells, or welcome mail.
"""
import argparse,datetime,json,os,re,secrets,subprocess,time
from pathlib import Path
P=argparse.ArgumentParser(description=__doc__)
P.add_argument('--apply',action='store_true',help='apply the reviewed exact WB86 repair after backups and all guards')
A=P.parse_args()
OWNER,ACCOUNT,BIRTH=86,108,1793648898
EXPECTED={2686:(16478,768),2688:(16480,767),2689:(16477,766),2690:(20041,765),2691:(16479,764),2692:(16483,763),2693:(18445,762),2694:(16484,761)}
SUBJECT='This item(s) have problems with equipping/storing in inventory.'
CONFIG=Path('/workspace/vmangos/_install/etc/world-bots.json')
STATUS=Path('/workspace/vmangos/run/world-bots-status.json')
CLIENT=['docker','exec','-i','vmangos-db','mysql','--defaults-extra-file=/run/secrets/app.cnf','--batch','--raw','--skip-column-names']
def sql(query):
 r=subprocess.run(CLIENT,input=query+'\n',text=True,capture_output=True)
 if r.returncode:raise RuntimeError('Database command failed: '+r.stderr.strip())
 return r.stdout.strip()
def rows(table,where):
 assert table in ('characters','character_inventory','item_instance','mail','mail_items','character_gifts','auction')
 fields=[x.split('\t')[0] for x in sql('SHOW COLUMNS FROM characters.'+table+';').splitlines()]
 assert all(re.fullmatch('[A-Za-z_][A-Za-z0-9_]*',x) for x in fields)
 expr=','.join("'"+x+"',`"+x+'`' for x in fields)
 return [json.loads(x) for x in sql('SELECT JSON_OBJECT('+expr+') FROM characters.'+table+' WHERE '+where+';').splitlines() if x]
def require(ok,message):
 if not ok:raise RuntimeError(message)
def one(values,message):
 require(len(values)==1,message);return values[0]
def pause_guards():
 reasons=[]
 try:
  config=json.loads(CONFIG.read_text());status=json.loads(STATUS.read_text())
  if config.get('enabled') is not False:reasons.append('World config must be paused (enabled=false)')
  if status.get('enabled') is not False:reasons.append('World runtime must acknowledge paused')
  if status.get('revision')!=config.get('revision'):reasons.append('World runtime revision is stale')
  if time.time()-STATUS.stat().st_mtime>30:reasons.append('World runtime status older than 30 seconds')
  actor=[x for x in status.get('profiles',[]) if x.get('char_guid')==OWNER]
  if len(actor)!=1 or actor[0].get('state')!='offline':reasons.append('World runtime must explicitly show WB86 offline')
 except (OSError,ValueError) as e:reasons.append('Cannot verify World pause/offline status: '+str(e))
 return reasons

def snapshot():
 ids=','.join(map(str,EXPECTED));mids=','.join(str(v[1]) for v in EXPECTED.values())
 char=one(rows('characters',f'guid={OWNER}'),'WB86 character missing or ambiguous')
 require(char['account']==ACCOUNT and char['create_time']==BIRTH and char['name']=='Wbjhfamlblbd','WB86 identity/birth mismatch')
 require(char['online']==0,'WB86 database online flag is not zero')
 user=json.loads(sql(f"SELECT JSON_OBJECT('username',a.username,'gmlevel',COALESCE((SELECT MAX(x.gmlevel) FROM realmd.account_access x WHERE x.id=a.id),0)) FROM realmd.account a WHERE a.id={ACCOUNT};"))
 require(re.fullmatch(r'WB[0-9A-F]{12}',user['username']) is not None and user['gmlevel']==0,'Not the dedicated ordinary WB account')
 instances=rows('item_instance',f'guid IN({ids})');mailitems=rows('mail_items',f'item_guid IN({ids})');mails=rows('mail',f'id IN({mids})')
 require(len(instances)==8 and len(mailitems)==8 and len(mails)==8,'Original eight items/mail tuples must all exist; partial repair needs manual backup review')
 require(not rows('character_inventory',f'item_guid IN({ids})'),'Original mail items already have inventory references; stop, inspect partial repair')
 require(not rows('auction',f'item_guid IN({ids})') and not rows('character_gifts',f'item_guid IN({ids})'),'Original item has an unexpected auction/gift reference')
 for guid,(entry,mid) in EXPECTED.items():
  item=one([x for x in instances if x['guid']==guid],'Item instance mismatch')
  mi=one([x for x in mailitems if x['item_guid']==guid],'Mail item mismatch')
  mail=one([x for x in mails if x['id']==mid],'Mail envelope mismatch')
  require(item['owner_guid']==OWNER and item['item_id']==entry and item['count']==1,'Item owner/type/count mismatch')
  require(mi=={'mail_id':mid,'item_guid':guid,'item_id':entry,'receiver_guid':OWNER},'Original mail tuple changed')
  require(mail['receiver_guid']==OWNER and mail['sender_guid']==OWNER and mail['message_type']==0 and mail['stationery']==61 and mail['mail_template_id']==0 and mail['subject']==SUBJECT and mail['item_text_id']==0 and mail['money']==0 and mail['cod']==0 and mail['checked']==4 and mail['has_items']==1,'Not the expected self-owned native inventory-return mail')
  require(len(rows('mail_items',f'mail_id={mid}'))==1,'Envelope has additional attachments')
 prototype=json.loads(sql("SELECT JSON_OBJECT('class',class,'subclass',subclass,'slots',container_slots,'patch',patch) FROM mangos.item_template WHERE entry=4500 AND patch=(SELECT MAX(patch) FROM mangos.item_template WHERE entry=4500 AND patch<=10);"))
 require(prototype['class']==1 and prototype['subclass']==0 and prototype['slots']==16,'4500 is not the verified ordinary 16-slot bag')
 bagrefs=rows('character_inventory',f'guid={OWNER} AND bag=0 AND slot BETWEEN 19 AND 22')
 require(len(bagrefs)==4 and len({x['slot'] for x in bagrefs})==4,'Four equipped seed bags must exist')
 bagids=','.join(str(x['item_guid']) for x in bagrefs);bags=rows('item_instance',f'guid IN({bagids})')
 for ref in bagrefs:
  bag=one([x for x in bags if x['guid']==ref['item_guid']],'Bag instance missing')
  require(ref['item_id']==4500 and bag['item_id']==4500 and bag['owner_guid']==OWNER and bag['count']==1,'Bag ownership/type mismatch')
 occupied=rows('character_inventory',f'bag IN({bagids})')
 require(all(x['guid']==OWNER and 0<=x['slot']<16 for x in occupied),'Foreign or invalid bag occupancy')
 used={(x['bag'],x['slot']) for x in occupied};require(len(used)==len(occupied),'Duplicate occupied bag slots')
 free=[(ref['item_guid'],slot) for ref in sorted(bagrefs,key=lambda x:x['slot']) for slot in range(16) if (ref['item_guid'],slot) not in used]
 require(len(free)>=8,'Eight empty ordinary 4500 bag slots required')
 plan=[{'item_guid':guid,'item_id':EXPECTED[guid][0],'mail_id':EXPECTED[guid][1],'bag':bag,'slot':slot} for guid,(bag,slot) in zip(sorted(EXPECTED),free)]
 welcome=rows('mail_items',f'receiver_guid={OWNER} AND item_id=4500')
 return {'character':{x:char[x] for x in ('guid','account','name','create_time','online')},'account':user,'mail_items':mailitems,'mail':mails,'item_instance':instances,'bag_prototype':prototype,'bag_inventory':bagrefs,'bag_instances':bags,'bag_occupancy':occupied,'welcome_bag_mail_items':welcome,'plan':plan}

def write_json(path,data):
 fd=os.open(path,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600)
 with os.fdopen(fd,'w') as f:json.dump(data,f,ensure_ascii=False,indent=2);f.write('\n');f.flush();os.fsync(f.fileno())

def mutate(statement):
 result=sql(statement+'; SELECT ROW_COUNT();')
 require(result=='1','Expected exactly one changed row; got '+repr(result))

try:
 before=snapshot();blockers=pause_guards()
 print(json.dumps({'mode':'APPLY' if A.apply else 'DRY-RUN','apply_blockers':blockers,'identity':before['character'],'plan':before['plan'],'welcome_bag_mail_untouched':[x['item_guid'] for x in before['welcome_bag_mail_items']]},ensure_ascii=False,indent=2),flush=True)
 if not A.apply:raise SystemExit(0)
 require(not blockers,'Apply refused: '+'; '.join(blockers))
 # Re-read immediately before taking the immutable backup. No claims of a transaction.
 require(snapshot()==before,'Snapshot changed during review; rerun dry-run')
 folder=Path('/workspace/vmangos/credentials/world-repair-backups');folder.mkdir(mode=0o700,parents=True,exist_ok=True)
 stamp=datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')+'-'+secrets.token_hex(4)
 backup=folder/('world86-owned-mail-'+stamp+'.json');write_json(backup,before);print('BACKUP '+str(backup),flush=True)
 progress=[]
 for item in before['plan']:
  require(not pause_guards(),'World pause/offline guard changed')
  g,e,m,b,s=[item[k] for k in ('item_guid','item_id','mail_id','bag','slot')]
  owner=f'EXISTS(SELECT 1 FROM characters.characters WHERE guid={OWNER} AND account={ACCOUNT} AND create_time={BIRTH} AND online=0)'
  # Add the inventory reference first. Original instance/owner/GUID never changes.
  mutate(f'''INSERT INTO characters.character_inventory(guid,bag,slot,item_guid,item_id)
SELECT {OWNER},{b},{s},mi.item_guid,mi.item_id FROM characters.mail_items mi
JOIN characters.mail ma ON ma.id=mi.mail_id JOIN characters.item_instance ii ON ii.guid=mi.item_guid
WHERE mi.mail_id={m} AND mi.item_guid={g} AND mi.item_id={e} AND mi.receiver_guid={OWNER}
AND ii.owner_guid={OWNER} AND ii.item_id={e} AND ii.count=1
AND ma.receiver_guid={OWNER} AND ma.sender_guid={OWNER} AND ma.message_type=0 AND ma.stationery=61 AND ma.money=0 AND ma.cod=0 AND ma.has_items=1 AND ma.mail_template_id=0 AND ma.item_text_id=0 AND ma.checked=4 AND ma.subject='{SUBJECT}'
AND {owner} AND NOT EXISTS(SELECT 1 FROM characters.character_inventory WHERE item_guid={g} OR (bag={b} AND slot={s}))
AND EXISTS(SELECT 1 FROM characters.character_inventory bagref JOIN characters.item_instance bi ON bi.guid=bagref.item_guid WHERE bagref.guid={OWNER} AND bagref.bag=0 AND bagref.slot BETWEEN 19 AND 22 AND bagref.item_guid={b} AND bagref.item_id=4500 AND bi.owner_guid={OWNER} AND bi.item_id=4500)''')
  mutate(f'''DELETE FROM characters.mail_items WHERE mail_id={m} AND item_guid={g} AND item_id={e} AND receiver_guid={OWNER}
AND {owner} AND EXISTS(SELECT 1 FROM characters.character_inventory WHERE guid={OWNER} AND bag={b} AND slot={s} AND item_guid={g} AND item_id={e})''')
  mutate(f'''UPDATE characters.mail SET has_items=0 WHERE id={m} AND receiver_guid={OWNER} AND sender_guid={OWNER} AND message_type=0 AND stationery=61 AND money=0 AND cod=0 AND has_items=1 AND {owner} AND NOT EXISTS(SELECT 1 FROM characters.mail_items WHERE mail_id={m})''')
  progress.append(item);write_json(folder/('world86-owned-mail-'+stamp+'-step'+str(len(progress))+'.json'),{'completed':progress})
 ids=','.join(map(str,EXPECTED));mids=','.join(str(x[1]) for x in EXPECTED.values())
 after={'inventory':rows('character_inventory',f'item_guid IN({ids})'),'mail_items':rows('mail_items',f'item_guid IN({ids})'),'mail':rows('mail',f'id IN({mids})'),'item_instance':rows('item_instance',f'guid IN({ids})'),'welcome_bag_mail_items':rows('mail_items',f'receiver_guid={OWNER} AND item_id=4500')}
 require(not after['mail_items'] and len(after['inventory'])==8,'Final reference count mismatch')
 for item in before['plan']:require({'guid':OWNER,'bag':item['bag'],'slot':item['slot'],'item_guid':item['item_guid'],'item_id':item['item_id']} in after['inventory'],'Final exact inventory row mismatch')
 require(sorted(after['item_instance'],key=lambda x:x['guid'])==sorted(before['item_instance'],key=lambda x:x['guid']),'Item instances changed unexpectedly')
 require(sorted(after['welcome_bag_mail_items'],key=lambda x:x['item_guid'])==sorted(before['welcome_bag_mail_items'],key=lambda x:x['item_guid']),'Welcome mail changed')
 for old in before['mail']:
  new=one([x for x in after['mail'] if x['id']==old['id']],'Envelope disappeared');require(new==dict(old,has_items=0),'Envelope fields changed beyond has_items')
 write_json(folder/('world86-owned-mail-'+stamp+'-after.json'),after)
 print('PASS: restored original eight items to WB86 bags. No item instance, envelope, character, spell or welcome-mail deletion.',flush=True)
except Exception as error:
 print('STOP: '+str(error),flush=True)
 if A.apply:print('Keep World paused. MyISAM may contain partial changes; inspect BACKUP and completed-step files. Do not blindly rerun or reset the character.',flush=True)
 raise SystemExit(1)
