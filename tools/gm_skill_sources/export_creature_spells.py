"""Read-only, provenance-preserving NPC/spell index from a server snapshot.

C++ references are deliberately not described as guaranteed casts. Never infer
ownership from a filename or from a spell-hit event (which describes an input).
"""
import collections
import csv
import json
from pathlib import Path
import re
import sys

root, original, out = map(Path, sys.argv[1:])
out.mkdir(parents=True, exist_ok=True)
db = json.loads((root / 'snapshot.json').read_text())
spells = json.loads((original / 'catalog-data.json').read_text())
spell_by_id = {s['id']: s for s in spells}
templates = {}
for c in db['creature_template']:
    if c['patch'] <= 10 and (c['entry'] not in templates or c['patch'] > templates[c['entry']]['patch']):
        templates[c['entry']] = c
locales = {c['entry']: c for c in db['locales_creature']}
maps = collections.defaultdict(set)
for c in db['creature']:
    maps[c['id']].add(c['map'])
map_names = {0:'东部王国',1:'卡利姆多',30:'奥特兰克山谷',33:'影牙城堡',34:'暴风城监狱',36:'死亡矿井',43:'哀嚎洞穴',47:'剃刀沼泽',48:'黑暗深渊',70:'奥达曼',90:'诺莫瑞根',109:'沉没的神庙',129:'剃刀高地',189:'血色修道院',209:'祖尔法拉克',229:'黑石塔',230:'黑石深渊',249:'奥妮克希亚的巢穴',289:'通灵学院',309:'祖尔格拉布',329:'斯坦索姆',349:'玛拉顿',389:'怒焰裂谷',409:'熔火之心',429:'厄运之槌',469:'黑翼之巢',489:'战歌峡谷',509:'安其拉废墟',529:'阿拉希盆地',531:'安其拉神殿',533:'纳克萨玛斯'}
spell_lists = {s['entry']: s for s in db['creature_spells']}
script_tables = {}
for table in ['creature_ai_scripts','creature_spells_scripts','creature_movement_scripts','generic_scripts']:
    grouped = collections.defaultdict(list)
    for s in db[table]: grouped[s['id']].append(s)
    script_tables[table] = grouped
links = collections.defaultdict(set)
unresolved = collections.Counter()

def add(cid, sid, kind, source):
    if cid in templates and sid > 0:
        links[cid, sid].add((kind, source))

def follow_script(cid, table, script_id, chain=()):
    marker = (table, script_id)
    if not script_id or marker in chain or len(chain) >= 12: return
    for s in script_tables[table].get(script_id, []):
        source = ' → '.join(f'{t}:{i}' for t,i in (*chain,marker))
        if s['command'] == 15:
            add(cid, s['datalong'], '数据库施法指令（施法者可重定向）', source)
        elif s['command'] == 39:
            for key in ['datalong','datalong2','datalong3','datalong4']:
                follow_script(cid, 'generic_scripts', s[key], (*chain,marker))
        elif s['command'] == 55:
            for key in ['datalong','datalong2','datalong3','datalong4']:
                follow_list(cid, s[key], (*chain,marker))

def follow_list(cid, list_id, chain=()):
    marker = ('creature_spells', list_id)
    if marker in chain or len(chain) >= 12: return
    s = spell_lists.get(list_id)
    if not s: return
    for i in range(1,9):
        add(cid,s[f'spellId_{i}'],'数据库技能列表',f'creature_spells:{list_id}/spellId_{i}')
        follow_script(cid,'creature_spells_scripts',s[f'scriptId_{i}'],(*chain,marker))

for cid,c in templates.items():
    follow_list(cid,c['spell_list_id'])
    for field in ['spawn_spell_id','totem_spell_id']:
        add(cid,c[field],'出生/图腾法术',f'creature_template:{cid}/{field}')
    for sid in re.findall(r'\d+',c['auras'] or ''):
        add(cid,int(sid),'模板自带光环',f'creature_template:{cid}/auras')
for e in db['creature_ai_events']:
    for key in ['action1_script','action2_script','action3_script']:
        follow_script(e['creature_id'],'creature_ai_scripts',e[key])
for m in db['creature_movement_template']:
    follow_script(m['entry'],'creature_movement_scripts',m['script_id'])
spawn_ids = {s['guid']:s['id'] for s in db['creature']}
for m in db['creature_movement']:
    follow_script(spawn_ids.get(m.get('id',0),0),'creature_movement_scripts',m['script_id'])

def clean_cpp(text):
    return re.sub(r'//[^\n]*|/\*.*?\*/',lambda m:'\n'*m[0].count('\n'),text,flags=re.S)

def block(text, opening):
    depth=1; i=opening+1
    while i<len(text) and depth:
        depth += (text[i]=='{')-(text[i]=='}'); i+=1
    return text[opening+1:i-1],i

registrations = {}
for file in sorted((root/'src/scripts').rglob('*.cpp')):
    text=clean_cpp(file.read_text(errors='replace'))
    constants={}
    local_sources=[text]
    for header in re.findall(r'#include\s+"([^"]+)"',text):
        candidate=file.parent/header
        if candidate.is_file():local_sources.append(clean_cpp(candidate.read_text(errors='replace')))
    for source in local_sources:
        for match in re.finditer(r'\b(SPELL_\w+)\s*=\s*(\d+|0x[0-9a-fA-F]+)\b|#define\s+(SPELL_\w+)\s+(\d+|0x[0-9a-fA-F]+)\b',source):
            symbol,value=match.group(1,2) if match[1] else match.group(3,4)
            constants[symbol]=int(value,0) if value.startswith('0x') else int(value)
    classes={}
    for match in re.finditer(r'\b(?:struct|class)\s+(\w+)\s*:\s*[^;{]+\{',text):
        classes[match[1]]=(match.end()-1,*block(text,match.end()-1))
    for registration in re.finditer(r'\b(\w+)->Name\s*=\s*"([^"]+)"\s*;',text):
        tail=text[registration.end():]
        stop=re.search(r'\b'+re.escape(registration[1])+r'->RegisterSelf\s*\(',tail)
        if not stop:continue
        get_ai=re.search(r'->GetAI\s*=\s*&?(\w+)\s*;',tail[:stop.start()])
        if not get_ai:continue
        factory=re.search(r'\b'+re.escape(get_ai[1])+r'\s*\([^;{}]*\)\s*\{',text)
        if not factory:continue
        body,_=block(text,factory.end()-1)
        ai=re.search(r'\bnew\s+(\w+)\s*\(',body)
        if not ai or ai[1] not in classes:continue
        start,body,_=classes[ai[1]]
        refs=[]
        for match in re.finditer(r'\bSPELL_\w+\b',body):
            if re.search(r'_(?:CASTTIME|COOLDOWN|TIMER|DURATION|COUNT|CHANCE|RADIUS|DISTANCE|MASK|FLAG|FLAGS)$',match[0]):continue
            sid=constants.get(match[0])
            if sid:refs.append((sid,text[:start+1+match.start()].count('\n')+1,match[0]))
            else:unresolved[match[0]]+=1
        # Numeric spell IDs passed directly to the usual casting helpers.
        for match in re.finditer(r'\b(?:CastSpell|DoCastSpellIfCan|DoCast|DoCastVictim|DoCastAOE|DoCastSelf)\s*\(([^;{}]*?)\)',body):
            args=match[1].split(',')
            for arg in args[:2]:
                if re.fullmatch(r'\s*\d+\s*',arg) and int(arg)>1:
                    sid=int(arg)
                    if sid in spell_by_id:refs.append((sid,text[:start+1+match.start()].count('\n')+1,'numeric cast argument'))
        registrations[registration[2]]=(str(file.relative_to(root)),ai[1],refs)

for cid,c in templates.items():
    registration=registrations.get(c['script_name'])
    if not registration:continue
    file,ai,refs=registration
    for sid,line,symbol in refs:
        add(cid,sid,'C++ AI类引用（含检测/移除，不保证施放）',f'{file}:{line} [{ai}/{symbol}]')

rank_names={0:'普通',1:'精英',2:'稀有精英',3:'世界首领',4:'稀有'}
index=[]
for (cid,sid),sources in sorted(links.items()):
    c=templates[cid]; s=spell_by_id.get(sid,{})
    zh=locales.get(cid,{}).get('name_loc4') or c['name']
    index.append({'creature_id':cid,'creature':zh,'english':c['name'],'rank':rank_names.get(c['rank'],str(c['rank'])),'location':' / '.join(map_names.get(m,f'地图 {m}') for m in sorted(maps[cid])),'spell_id':sid,'spell':s.get('name',f'客户端清单无记录 #{sid}'),'effect':s.get('effect','当前客户端法术清单中无此ID，需核对服务端/客户端数据。'),'relation':' / '.join(sorted({x[0] for x in sources})),'source':'\n'.join(x[1] for x in sorted(sources))})
by_spell=collections.defaultdict(list)
for row in index:
    by_spell[row['spell_id']].append(f"{row['creature']} [{row['creature_id']}] ({row['english']})")
for s in spells:s['creatures']='；'.join(by_spell[s['id']])
(out/'catalog-data.json').write_text(json.dumps(spells,ensure_ascii=False))
(out/'creature-spells.json').write_text(json.dumps(index,ensure_ascii=False))
headers=['怪物ID','怪物/Boss中文名','英文名','级别类型','出生地图','法术ID','法术名','效果','关联类型','来源']
with (out/'1.12.1怪物与Boss技能索引.csv').open('w',encoding='utf-8-sig',newline='') as f:
    writer=csv.writer(f);writer.writerow(headers)
    writer.writerows([r[k] for k in ['creature_id','creature','english','rank','location','spell_id','spell','effect','relation','source']] for r in index)
coverage=[]
for cid,c in sorted(templates.items()):
    if not c['script_name'] and not c['spell_list_id']:continue
    coverage.append([cid,locales.get(cid,{}).get('name_loc4') or c['name'],c['name'],c['script_name'],c['spell_list_id'],sum(1 for x in links if x[0]==cid),'已匹配AI类' if c['script_name'] in registrations else ('未自动解析AI类' if c['script_name'] else '数据库配置')])
(out/'coverage.json').write_text(json.dumps(coverage,ensure_ascii=False))
report={'spell_records':len(spells),'creature_spell_pairs':len(index),'creatures_with_links':len({r['creature_id'] for r in index}),'matched_ai_registrations':len(registrations),'unknown_client_spell_ids':len({r['spell_id'] for r in index if r['spell_id'] not in spell_by_id}),'unresolved_cpp_symbols':dict(unresolved),'server_git':db['server_git'],'patch':10}
(out/'validation.json').write_text(json.dumps(report,ensure_ascii=False,indent=2))
print(json.dumps({k:v for k,v in report.items() if k!='unresolved_cpp_symbols'},ensure_ascii=False))
