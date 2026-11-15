#include "../src/game/Commands/GmSkillSourcePolicy.h"
#include <cassert>
#include <sstream>
int main(){using namespace GmSkillSourcePolicy;std::string kind;unsigned id;
 assert(Scope("class:8",kind,id)&&kind=="class"&&id==8);assert(Scope("class:0",kind,id));assert(!Scope("class:6",kind,id));assert(!Scope("racial:9",kind,id));assert(Scope("racial:8",kind,id));assert(!Scope("source:0",kind,id));assert(!Scope("source:-1",kind,id));assert(!Scope("source:1000001",kind,id));assert(!Scope("class:9999999999999999999",kind,id));assert(!Scope("class:8:1",kind,id));assert(!Number("9",5,id));assert(Number("5",5,id)&&id==5);assert(!Number("4294967296",4294967295u,id));assert(Number("4294967295",4294967295u,id));assert(RacialSkill(8)==733);assert(RacialSkill(0)==0);
 std::istringstream in("leader\t4949\t1\tKalimdor\tThrall\t123\tDB\nleader\t4949\t1\tKalimdor\tThrall\t123\tCPP reference\nworld\t6109\t1\tKalimdor\tAzuregos\t0\tno links\nleader\twrong\t1\tx\ty\t23\tDB\nunknown\t2\t1\tx\ty\t23\tDB\nleader\t2\t1\tx\ty\t9999999\tDB\n");auto rows=Read(in);assert(rows.size()==3);assert(Spells(rows,4949)==std::set<unsigned>{123});assert(Spells(rows,6109).empty());assert(Spells(rows,999).empty());
}
