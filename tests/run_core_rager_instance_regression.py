from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
s=(root/'src/scripts/eastern_kingdoms/burning_steppes/molten_core/boss_golemagg.cpp').read_text()
a=s.index('                case EVENT_CHECK_LEASH:');a=s.index('{',a);depth=1;b=a+1
while depth:
 if s[b]=='{':depth+=1
 if s[b]=='}':depth-=1
 b+=1
actual=s[a:b]
fixture=r'''
#include <cassert>
constexpr unsigned DATA_GOLEMAGG=1;unsigned Seconds(unsigned n){return n;}
struct CreatureAI{virtual ~CreatureAI()=default;};struct boss_golemaggAI:CreatureAI{unsigned evades=0;void EnterEvadeMode(){++evades;}};
struct Creature{CreatureAI* ai=nullptr;float distance=0;CreatureAI* AI(){return ai;}float GetDistance2d(Creature*){return distance;}};
struct Map{Creature* boss=nullptr;Creature* GetCreature(unsigned){return boss;}};
struct Instance{Map* instance=nullptr;unsigned GetData64(unsigned){return 1;}};
struct Events{unsigned repeated=0;void Repeat(unsigned n){repeated=n;}};
struct AI{Instance* m_pInstance=nullptr;Creature* m_creature=nullptr;Events m_CombatEvents;void Leash()
'''+actual+r'''
};
int main(){Creature mob;AI ai;ai.m_creature=&mob;ai.Leash();assert(ai.m_CombatEvents.repeated==3);
Instance instance;ai.m_pInstance=&instance;ai.Leash();assert(ai.m_CombatEvents.repeated==3);
Map map;instance.instance=&map;ai.Leash();
Creature boss;boss_golemaggAI controller;boss.ai=&controller;map.boss=&boss;mob.distance=101;ai.Leash();assert(controller.evades==1);
mob.distance=99;ai.Leash();assert(controller.evades==1);
}
'''
with tempfile.TemporaryDirectory() as d:
 p=Path(d);(p/'test.cpp').write_text(fixture);subprocess.run(['c++','-std=c++14','-Wall','-Wextra','-Werror',str(p/'test.cpp'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
print('PASS production Core Rager leash: absent controller/map/boss safe, real raid leash preserved')
