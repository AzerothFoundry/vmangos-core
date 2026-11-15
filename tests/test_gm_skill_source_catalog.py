"""Synthetic provenance/classification fixture; contains no exported game data."""
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('gm_sources',ROOT/'tools/gm_skill_sources/build_gm_skill_sources.py')
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)

class SourceCatalogTests(unittest.TestCase):
    def test_registered_class_not_file_ownership_and_zero_link_roster(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp)/'snapshot';out=Path(temp)/'out';out.mkdir();(root/'src/scripts').mkdir(parents=True)
            def creature(cid,rank=0,script='',leader=0):
                return dict(entry=cid,patch=10,name='Fixture '+str(cid),rank=rank,script_name=script,racial_leader=leader,spell_list_id=0,spawn_spell_id=0,totem_spell_id=0,auras='',static_flags1=0)
            data={table:[] for table in module.TABLES}
            data.update(server_git='fixture',spell_ids=[42,43],creature_template=[creature(1748,3,leader=1),creature(200,1,'boss_fixture'),creature(201,1),creature(6109,3,'boss_fixture')],creature=[dict(guid=1,id=200,map=36),dict(guid=2,id=201,map=36),dict(guid=3,id=1748,map=0),dict(guid=4,id=6109,map=1)])
            (root/'snapshot.json').write_text(json.dumps(data))
            (root/'src/scripts/boss_fixture.cpp').write_text('''enum { SpellOnlyBoss = 42, SPELL_ONLY_ADD = 43 };
struct FixtureAI : ScriptedAI { void Update() { DoCast(SpellOnlyBoss); } };
struct AddAI : ScriptedAI { void Update() { DoCast(SPELL_ONLY_ADD); } };
CreatureAI* GetFixture(Creature* c) { return new FixtureAI(c); }
void Register() { Script* s; s->Name="boss_fixture";s->GetAI=&GetFixture;s->RegisterSelf(); }
''')
            report=module.generate(root,out)
            rows=[line.split('\t') for line in (out/'gm-skill-sources.tsv').read_text().splitlines()]
            self.assertTrue(any(r[0]=='leader' and r[1]=='1748' and r[5]=='0' for r in rows))
            self.assertTrue(any(r[0]=='dungeon' and r[1]=='200' and r[5]=='42' for r in rows))
            self.assertTrue(any(r[0]=='world' and r[1]=='6109' for r in rows))
            self.assertFalse(any(r[1]=='201' or r[5]=='43' for r in rows))
            before=(out/'gm-skill-sources.tsv').read_bytes();module.generate(root,out)
            self.assertEqual(before,(out/'gm-skill-sources.tsv').read_bytes())
            self.assertEqual(report['categories'],dict(leader=1,dungeon=1,world=1))

if __name__=='__main__':unittest.main()
