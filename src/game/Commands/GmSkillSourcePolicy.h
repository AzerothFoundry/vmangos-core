#pragma once
#include <string>
#include <vector>
#include <map>
#include <set>
#include <istream>
namespace GmSkillSourcePolicy {
inline bool Number(std::string const& s,unsigned max,unsigned& n){if(s.empty()||s.size()>10)return false;unsigned v=0;for(char c:s){if(c<'0'||c>'9'||v>max/10||(v==max/10&&unsigned(c-'0')>max%10))return false;v=v*10+unsigned(c-'0');}n=v;return v<=max;}
inline bool Class(unsigned n){return n==1||n==2||n==3||n==4||n==5||n==7||n==8||n==9||n==11;}
inline bool Race(unsigned n){return n>=1&&n<=8;}
inline unsigned RacialSkill(unsigned race){unsigned const ids[]={0,754,125,101,126,220,124,753,733};return Race(race)?ids[race]:0;}
inline bool Scope(std::string const& text,std::string& kind,unsigned& id){auto p=text.find(':');if(p==text.npos)return false;kind=text.substr(0,p);if(!Number(text.substr(p+1),1000000,id))return false;if(kind=="class")return !id||Class(id);if(kind=="racial")return !id||Race(id);if(kind=="profession")return true;return kind=="source"&&id;}
struct Row {std::string category,mapName,name,evidence;unsigned npc=0,map=0,spell=0;};
inline bool Category(std::string const& s){return s=="leader"||s=="dungeon"||s=="world";}
inline std::vector<Row> Read(std::istream& in){std::vector<Row> rows;std::string line;unsigned count=0;while(std::getline(in,line)&&++count<=1000000){if(line.size()>4096||line.empty()||line[0]=='#')continue;if(line.back()=='\r')line.pop_back();std::vector<std::string> cells;size_t begin=0,pos;while((pos=line.find('\t',begin))!=line.npos){cells.push_back(line.substr(begin,pos-begin));begin=pos+1;}cells.push_back(line.substr(begin));if(cells.size()!=7)continue;Row r;r.category=cells[0];if(!Category(r.category)||!Number(cells[1],1000000,r.npc)||!r.npc||!Number(cells[2],1000000,r.map)||!Number(cells[5],1000000,r.spell)||cells[4].empty())continue;r.mapName=cells[3];r.name=cells[4];r.evidence=cells[6];rows.push_back(r);}return rows;}
inline std::set<unsigned> Spells(std::vector<Row> const& rows,unsigned npc){std::set<unsigned> ids;for(auto const& r:rows)if(r.npc==npc&&r.spell)ids.insert(r.spell);return ids;}
}
