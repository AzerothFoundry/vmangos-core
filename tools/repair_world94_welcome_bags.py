#!/usr/bin/env python3
"""WB94-only repair. Default is read-only dry-run. MyISAM writes are NOT atomic.
If interrupted, keep World paused and inspect the backup/progress before resuming.
Never deletes a character, mail envelope, item instance, spells, or welcome mail.
"""
import argparse,datetime,json,os,re,secrets,subprocess,time
from pathlib import Path
P=argparse.ArgumentParser(description=__doc__)
P.add_argument('--apply',action='store_true',help='apply the reviewed exact WB94 repair after backups and all guards')
A=P.parse_args()
OWNER,ACCOUNT,BIRTH=94,116,1793649321
EXPECTED={6903:(4500,729),6904:(4500,730),6905:(4500,731),6906:(4500,732)}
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
  if len(actor)!=1 or actor[0].get('state')!='offline':reasons.append('World runtime must explicitly show WB94 offline')
 except (OSError,ValueError) as e:reasons.append('Cannot verify World pause/offline status: '+str(e))
 return reasons

def snapshot():
 ids=','.join(map(str,EXPECTED));mids=','.join(str(v[1]) for v in EXPECTED.values())
 char=one(rows('characters',f'guid={OWNER}'),'WB94 character missing')
 require(char['account']==ACCOUNT and char['create_time']==BIRTH and char['name']=='Wbheohgdpbfi' and char['online']==0,'WB94 identity/offline mismatch')
 require(char['level']==60 and char['xp']==0 and char['money']==20000000,'WB94 existing seed progress differs; do not normalize it')
 user=json.loads(sql(f"SELECT JSON_OBJECT('username',a.username,'gmlevel',COALESCE((SELECT MAX(x.gmlevel) FROM realmd.account_access x WHERE x.id=a.id),0)) FROM realmd.account a WHERE a.id={ACCOUNT};"))
 require(re.fullmatch(r'WB[0-9A-F]{12}',user['username']) is not None and user['gmlevel']==0,'Not a dedicated ordinary WB account')
 instances=rows('item_instance',f'owner_guid={OWNER} AND item_id=4500');mailitems=rows('mail_items',f'item_guid IN({ids})');mails=rows('mail',f'id IN({mids})')
 require(len(instances)==4 and {x['guid'] for x in instances}==set(EXPECTED) and len(mailitems)==4 and len(mails)==4,'Only the four original welcome bags may exist')
 require(not rows('character_inventory',f'guid={OWNER} AND bag=0 AND slot BETWEEN 19 AND 22'),'Equipment bag slots must all be empty')
 require(not rows('character_inventory',f'item_guid IN({ids}) OR bag IN({ids})'),'Welcome bags already referenced or contain items')
 require(not rows('auction',f'item_guid IN({ids})') and not rows('character_gifts',f'item_guid IN({ids})'),'Unexpected auction/gift reference')
 for guid,(entry,mid) in EXPECTED.items():
  item=one([x for x in instances if x['guid']==guid],'Bag instance mismatch');mi=one([x for x in mailitems if x['item_guid']==guid],'Welcome attachment mismatch');mail=one([x for x in mails if x['id']==mid],'Welcome envelope mismatch')
  require(item['owner_guid']==OWNER and item['item_id']==4500 and item['count']==1,'Bag owner/type/count mismatch')
  require(mi=={'mail_id':mid,'item_guid':guid,'item_id':4500,'receiver_guid':OWNER},'Original welcome tuple changed')
  require(mail['receiver_guid']==OWNER and mail['sender_guid']==0 and mail['message_type']==0 and mail['stationery']==61 and mail['mail_template_id']==0 and mail['item_text_id']==0 and mail['has_items']==1 and mail['cod']==0 and mail['checked']==0 and mail['deliver_time']==BIRTH and mail['money']==(1000000 if mid==729 else 0) and str(mid-728)+'/4' in mail['subject'] and '16' in mail['subject'],'Not the original native welcome envelope')
  require(len(rows('mail_items',f'mail_id={mid}'))==1,'Additional attachments in welcome envelope')
 prototype=json.loads(sql("SELECT JSON_OBJECT('class',class,'subclass',subclass,'slots',container_slots,'patch',patch) FROM mangos.item_template WHERE entry=4500 AND patch=(SELECT MAX(patch) FROM mangos.item_template WHERE entry=4500 AND patch<=10);"))
 require(prototype['class']==1 and prototype['subclass']==0 and prototype['slots']==16,'4500 is not the ordinary 16-slot bag')
 plan=[{'item_guid':guid,'item_id':4500,'mail_id':EXPECTED[guid][1],'bag':0,'slot':19+i} for i,guid in enumerate(sorted(EXPECTED))]
 return {'character':{x:char[x] for x in ('guid','account','name','create_time','online','level','xp','money')},'account':user,'mail_items':mailitems,'mail':mails,'item_instance':instances,'bag_prototype':prototype,'plan':plan}

def write_json(path,data):
 fd=os.open(path,os.O_WRONLY|os.O_CREAT|os.O_EXCL,0o600)
 with os.fdopen(fd,'w') as f:json.dump(data,f,ensure_ascii=False,indent=2);f.write('\n');f.flush();os.fsync(f.fileno())

def mutate(statement):
 result=sql(statement+'; SELECT ROW_COUNT();')
 require(result=='1','Expected exactly one changed row; got '+repr(result))

try:
 before=snapshot();blockers=pause_guards()
 print(json.dumps({'mode':'APPLY' if A.apply else 'DRY-RUN','apply_blockers':blockers,'identity':before['character'],'plan':before['plan'],'mail_money_to_preserve':{x['id']:x['money'] for x in before['mail']}},ensure_ascii=False,indent=2),flush=True)
 if not A.apply:raise SystemExit(0)
 require(not blockers,'Apply refused: '+'; '.join(blockers))
 # Re-read immediately before taking the immutable backup. No claims of a transaction.
 require(snapshot()==before,'Snapshot changed during review; rerun dry-run')
 folder=Path('/workspace/vmangos/credentials/world-repair-backups');folder.mkdir(mode=0o700,parents=True,exist_ok=True)
 stamp=datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')+'-'+secrets.token_hex(4)
 backup=folder/('world94-owned-mail-'+stamp+'.json');write_json(backup,before);print('BACKUP '+str(backup),flush=True)
 progress=[]
 for item in before['plan']:
  require(not pause_guards(),'World pause/offline guard changed')
  g,e,m,b,s=[item[k] for k in ('item_guid','item_id','mail_id','bag','slot')]
  owner=f'EXISTS(SELECT 1 FROM characters.characters WHERE guid={OWNER} AND account={ACCOUNT} AND create_time={BIRTH} AND online=0 AND level=60 AND xp=0 AND money=20000000)'
  # Add the inventory reference first. Original instance/owner/GUID never changes.
  mutate(f'''INSERT INTO characters.character_inventory(guid,bag,slot,item_guid,item_id)
SELECT {OWNER},{b},{s},mi.item_guid,mi.item_id FROM characters.mail_items mi
JOIN characters.mail ma ON ma.id=mi.mail_id JOIN characters.item_instance ii ON ii.guid=mi.item_guid
WHERE mi.mail_id={m} AND mi.item_guid={g} AND mi.item_id={e} AND mi.receiver_guid={OWNER}
AND ii.owner_guid={OWNER} AND ii.item_id={e} AND ii.count=1
AND ma.receiver_guid={OWNER} AND ma.sender_guid=0 AND ma.message_type=0 AND ma.stationery=61 AND ma.money={1000000 if m==729 else 0} AND ma.cod=0 AND ma.has_items=1 AND ma.mail_template_id=0 AND ma.item_text_id=0 AND ma.checked=0 AND ma.deliver_time={BIRTH}
AND {owner} AND NOT EXISTS(SELECT 1 FROM characters.character_inventory WHERE item_guid={g} OR (guid={OWNER} AND bag={b} AND slot={s}))
''')
  mutate(f'''DELETE FROM characters.mail_items WHERE mail_id={m} AND item_guid={g} AND item_id={e} AND receiver_guid={OWNER}
AND {owner} AND EXISTS(SELECT 1 FROM characters.character_inventory WHERE guid={OWNER} AND bag={b} AND slot={s} AND item_guid={g} AND item_id={e})''')
  mutate(f'''UPDATE characters.mail SET has_items=0 WHERE id={m} AND receiver_guid={OWNER} AND sender_guid=0 AND message_type=0 AND stationery=61 AND money={1000000 if m==729 else 0} AND cod=0 AND has_items=1 AND {owner} AND NOT EXISTS(SELECT 1 FROM characters.mail_items WHERE mail_id={m})''')
  progress.append(item);write_json(folder/('world94-owned-mail-'+stamp+'-step'+str(len(progress))+'.json'),{'completed':progress})
 ids=','.join(map(str,EXPECTED));mids=','.join(str(x[1]) for x in EXPECTED.values())
 after={'inventory':rows('character_inventory',f'item_guid IN({ids})'),'mail_items':rows('mail_items',f'item_guid IN({ids})'),'mail':rows('mail',f'id IN({mids})'),'item_instance':rows('item_instance',f'guid IN({ids})'),'welcome_bag_mail_items':rows('mail_items',f'receiver_guid={OWNER} AND item_id=4500')}
 require(not after['mail_items'] and len(after['inventory'])==4,'Final reference count mismatch')
 for item in before['plan']:require({'guid':OWNER,'bag':item['bag'],'slot':item['slot'],'item_guid':item['item_guid'],'item_id':item['item_id']} in after['inventory'],'Final exact inventory row mismatch')
 require(sorted(after['item_instance'],key=lambda x:x['guid'])==sorted(before['item_instance'],key=lambda x:x['guid']),'Item instances changed unexpectedly')
 current=one(rows('characters',f'guid={OWNER}'),'Character disappeared');require({x:current[x] for x in before['character']}==before['character'],'Character progress/wallet changed')
 for old in before['mail']:
  new=one([x for x in after['mail'] if x['id']==old['id']],'Envelope disappeared');require(new==dict(old,has_items=0),'Envelope fields changed beyond has_items')
 write_json(folder/('world94-owned-mail-'+stamp+'-after.json'),after)
 print('PASS: equipped the four original welcome bags on WB94 without claiming mail money. No item instance, envelope, character or spell deletion; mail money and character wallet/level/XP unchanged.',flush=True)
except Exception as error:
 print('STOP: '+str(error),flush=True)
 if A.apply:print('Keep World paused. MyISAM may contain partial changes; inspect BACKUP and completed-step files. Do not blindly rerun or reset the character.',flush=True)
 raise SystemExit(1)
