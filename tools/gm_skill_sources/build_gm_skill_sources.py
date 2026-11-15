"""Generate private GM skill provenance TSV from a read-only server snapshot.

Use --live HOST to collect a snapshot over SSH using the host's existing mysql
secret mount. No passwords are read into this program or written to the output.
Generated names/DB data must never be committed to the source repository.
"""
import argparse
import collections
import contextlib
import io
import json
from pathlib import Path
import re
import runpy
import subprocess
import shlex
import sys

MAPS={0:'东部王国',1:'卡利姆多',33:'影牙城堡',34:'暴风城监狱',36:'死亡矿井',43:'哀嚎洞穴',47:'剃刀沼泽',48:'黑暗深渊',70:'奥达曼',90:'诺莫瑞根',109:'沉没的神庙',129:'剃刀高地',189:'血色修道院',209:'祖尔法拉克',229:'黑石塔',230:'黑石深渊',249:'奥妮克希亚的巢穴',289:'通灵学院',309:'祖尔格拉布',329:'斯坦索姆',349:'玛拉顿',389:'怒焰裂谷',409:'熔火之心',429:'厄运之槌',469:'黑翼之巢',509:'安其拉废墟',531:'安其拉神殿',533:'纳克萨玛斯'}
INSTANCES=set(MAPS)-{0,1}
LEADERS={1748,2784,3057,3516,4949,7937,7999,10181,10540}
WORLD={6109,12397,14887,14888,14889,14890}
# Known encounter entries cover script-only summoned bosses without database spawns.
# Other boss scripts need a real instance spawn to establish their map.
SUMMONED={11502:409,10184:249,11583:469,15990:533,15727:531,15339:509,14834:309}
TABLES=['creature_template','locales_creature','creature','creature_spells','creature_ai_events','creature_ai_scripts','creature_spells_scripts','creature_movement_scripts','generic_scripts','creature_movement_template','creature_movement']

def collect(host, root, source_root):
    code='''import subprocess,json
client=['docker','exec','vmangos-db','mysql','--defaults-extra-file=/run/secrets/app.cnf','--default-character-set=utf8mb4','--batch','--raw','--skip-column-names','-e']
def query(sql):return subprocess.check_output(client+[sql],text=True).splitlines()
result={}
for table in TABLES:
 cols=[l.split('\\t')[0] for l in query('SHOW COLUMNS FROM mangos.'+table)]
 pairs=','.join("'"+c+"',`"+c+'`' for c in cols)
 result[table]=[json.loads(l) for l in query('SELECT JSON_OBJECT('+pairs+') FROM mangos.'+table)]
result['server_git']=subprocess.check_output(['git','-C',SOURCE_ROOT,'rev-parse','HEAD'],text=True).strip()
result['source_root']=SOURCE_ROOT
result['source_dirty']=bool(subprocess.check_output(['git','-C',SOURCE_ROOT,'status','--porcelain'],text=True).strip())
result['spell_ids']=[int(l) for l in query('SELECT DISTINCT entry FROM mangos.spell_template')]
print(json.dumps(result,ensure_ascii=False))
'''.replace('TABLES',repr(TABLES)).replace('SOURCE_ROOT',repr(source_root))
    data=subprocess.check_output(['ssh','-o','BatchMode=yes','-o','ConnectTimeout=10',host,'python3 -'],input=code.encode(),timeout=180)
    (root/'snapshot.json').write_bytes(data)
    # Audit the exact deployed script checkout, not a potentially newer local copy.
    archive=subprocess.check_output(['ssh','-o','BatchMode=yes',host,'tar -C '+shlex.quote(source_root)+' -czf - src/scripts src/game/Commands/GmInstanceBossCatalog.h src/game/ObjectMgr.h'],timeout=120)
    path=root/'scripts.tar.gz';path.write_bytes(archive)
    subprocess.run(['tar','-xzf',str(path),'-C',str(root)],check=True)

def generate(root,out):
    db=json.loads((root/'snapshot.json').read_text())
    original=out/'spell-input';original.mkdir(exist_ok=True)
    (original/'catalog-data.json').write_text(json.dumps([{'id':x} for x in db['spell_ids']]))
    old=sys.argv;sys.argv=['export_creature_spells.py',str(root),str(original),str(out/'links')]
    (out/'links').mkdir(exist_ok=True)
    try:
        with contextlib.redirect_stdout(io.StringIO()):
            scanner=Path(__file__).with_name('export_creature_spells.py').read_text()
            scanner=scanner.replace(r'SPELL_\w+',r'(?:SPELL_\w+|Spell[A-Z]\w*)')
            state={'__name__':'__main__'}
            exec(compile(scanner,'export_creature_spells.py','exec'),state)
    finally:sys.argv=old
    templates=state['templates'];links=state['links'];maps=state['maps'];regs=state['registrations'];locales=state['locales']
    # Read the project's already-verified encounter directory: this includes
    # rare/quest bosses whose normal elite rank alone does not identify a boss.
    boss_catalog=collections.defaultdict(set)
    catalog=root/'src/game/Commands/GmInstanceBossCatalog.h'
    if catalog.exists():
        for mapid,cid in re.findall(r'\{(\d+),\s*(\d+)\}',catalog.read_text()):boss_catalog[int(cid)].add(int(mapid))
    # This factory dispatches four classes whose implementations are out-of-line.
    # Scan only methods of the proven class and shared base, never all spells in
    # the file (the same file also contains summoned-add AI).
    dragon_dir=root/'src/scripts/world/dragons_of_nightmare'
    factory=dragon_dir/'boss_dragon_of_nightmare.cpp'
    if factory.exists():
        sources=list(dragon_dir.glob('*.cpp'))+list(dragon_dir.glob('*.h'))
        if (root/'src/game/ObjectMgr.h').exists():sources.append(root/'src/game/ObjectMgr.h')
        constants={}
        for file in sources:
            for symbol,value in re.findall(r'\b((?:SPELL_|NPC_)\w+)\s*=\s*(\d+)\b',state['clean_cpp'](file.read_text())):constants[symbol]=int(value)
        factory_text=state['clean_cpp'](factory.read_text())
        for symbol,cls in re.findall(r'case\s+(NPC_\w+)\s*:\s*return new (\w+)\(',factory_text):
            cid=constants.get(symbol)
            if cid not in WORLD:continue
            for file in sources:
                text=state['clean_cpp'](file.read_text())
                for method in re.finditer(r'\b('+re.escape(cls)+r'|boss_dragon_of_nightmareAI)::\w+\s*\([^;{}]*\)\s*\{',text):
                    body,_=state['block'](text,method.end()-1)
                    for use in re.finditer(r'\bSPELL_\w+',body):
                        sid=constants.get(use[0])
                        if sid and sid in db['spell_ids']:
                            proof=f"{file.relative_to(root)}:{text[:method.end()+use.start()].count(chr(10))+1} [{method[1]}/{use[0]}]"
                            links[cid,sid].add(('C++ AI方法引用（含检测/移除，不保证施放）',proof))
    rows=set();roster=[];excluded=[]
    for cid,c in sorted(templates.items()):
        places=set(maps[cid]);script=c['script_name'] or ''
        if cid in SUMMONED:places.add(SUMMONED[cid])
        places.update(boss_catalog[cid])
        leader=cid in LEADERS or bool(c.get('racial_leader'))
        is_boss=bool(boss_catalog[cid]) or c['rank']==3 or bool(c.get('static_flags1',0)&0x10000) or (script.startswith('boss_') and script in regs)
        eligible=[]
        if leader:eligible += [('leader',m) for m in sorted(places or {-1})]
        if is_boss and not leader:
            eligible += [('dungeon',m) for m in sorted(places&INSTANCES)]
        if cid in WORLD:eligible += [('world',m) for m in sorted(places&{0,1} or {1 if cid!=12397 else 0})]
        # Rank=3 includes city characters and many scripted quest actors. Only
        # verified outdoors boss entries enter the world-boss category.
        if not eligible:
            if is_boss:excluded.append({'id':cid,'name':c['name'],'maps':sorted(places),'reason':'no verified instance/world-boss category'})
            continue
        name=locales.get(cid,{}).get('name_loc4') or c['name']
        associated=[(sid,sources) for (entry,sid),sources in links.items() if entry==cid]
        roster.append({'id':cid,'name':name,'english':c['name'],'categories':sorted(set(x[0] for x in eligible)),'maps':sorted(places),'spell_count':len(associated),'script':script,'script_parsed':script in regs})
        for category,mapid in eligible:
            for sid,sources in associated or [(0,{('无已解析技能','roster only; no association parsed')})]:
                proof='; '.join(kind+': '+source for kind,source in sorted(sources))
                row=[category,cid,mapid,MAPS.get(mapid,'位置未确认' if mapid<0 else '地图 '+str(mapid)),name,sid,proof]
                rows.add(tuple(str(x).replace('\t',' ').replace('\n',' ').replace('\r',' ') for x in row))
    target=out/'gm-skill-sources.tsv';target.write_text(''.join('\t'.join(row)+'\n' for row in sorted(rows)))
    report={'source_root':db.get('source_root'),'source_dirty':db.get('source_dirty'),'server_git':db['server_git'],'patch':10,'categories':{cat:sum(cat in r['categories'] for r in roster) for cat in ['leader','dungeon','world']},'roster_count':len(roster),'rows':len(rows),'zero_link_entries':[r['id'] for r in roster if not r['spell_count']],'unresolved_cpp_symbols':dict(state['unresolved']),'excluded_boss_candidates':excluded,'limitations':['C++ references can be casts, tests, or removal, not proven active skills.','Dynamic inherited/callback spell ownership and all script summons are not exhaustively inferred.','Dungeon identity uses verified GmInstanceBossCatalog plus rank/raid-boss/registered boss AI and instance location; not all elites.','World category uses explicit six vanilla outdoor raid bosses; city rank3 and quest actors are excluded.','Database-configured spells may redirect caster; zero linked spells is unknown coverage, not no skills.']}
    (out/'roster.json').write_text(json.dumps(roster,ensure_ascii=False,indent=2)+'\n')
    (out/'report.json').write_text(json.dumps(report,ensure_ascii=False,indent=2)+'\n')
    print(json.dumps({k:v for k,v in report.items() if k in ['server_git','categories','roster_count','rows','zero_link_entries']},ensure_ascii=False))
    return report

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source-root',default='/workspace/vmangos',help='Exact remote source checkout matching the deployed binary; recorded in report.');parser.add_argument('--live');parser.add_argument('--snapshot',type=Path);parser.add_argument('--out',required=True,type=Path)
    args=parser.parse_args();args.out.mkdir(parents=True,exist_ok=True)
    root=args.snapshot or args.out/'snapshot';root.mkdir(parents=True,exist_ok=True)
    if args.live:collect(args.live,root,args.source_root)
    if not (root/'snapshot.json').exists():parser.error('provide --live or a snapshot containing snapshot.json and src/scripts')
    generate(root,args.out)
if __name__=='__main__':main()
