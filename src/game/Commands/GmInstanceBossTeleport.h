// Native spawns are anchors only; never summon, load or alter an encounter.
#ifndef GM_INSTANCE_BOSS_TELEPORT_H
#define GM_INSTANCE_BOSS_TELEPORT_H
#include "GmInstanceBossCatalog.h"
#include "PathFinder.h"
#include "GridSearchers.h"
#include "VMapFactory.h"
namespace GmInstanceBoss {
struct Spawn { uint32 guid; CreatureData const* data; };
inline std::vector<Spawn> Spawns(uint32 map)
{
    std::vector<Spawn> result;
    auto collect = [&](CreatureDataPair const& pair) {
        if (pair.second.position.mapId == map) result.push_back({pair.first,&pair.second});
        return false;
    };
    sObjectMgr.DoCreatureData(collect);
    std::sort(result.begin(),result.end(),[](Spawn const& a,Spawn const& b){return a.guid<b.guid;});
    return result;
}
inline bool Registered(uint32 map,uint32 entry)
{
    for (auto const& row : GmInstanceBossCatalog) if(row.map==map && row.entry==entry) return true;
    return false;
}
struct CatalogCreature {
    uint32 map;
    bool operator()(Creature* c) const { return Registered(map,c->GetEntry()); }
};
inline std::map<uint32,Creature*> LoadedBosses(Player* self)
{
    std::list<Creature*> creatures; CatalogCreature check{self->GetMapId()};
    MaNGOS::CreatureListSearcher<CatalogCreature> searcher(creatures,check);
    // Entire map coordinate bounds; no-create traversal never loads encounter grids.
    Cell::VisitAllObjects(0.f,0.f,self->GetMap(),searcher,50000,true);
    std::map<uint32,Creature*> result;
    for(auto c:creatures) {
        auto found=result.find(c->GetEntry());
        if(found==result.end() || c->GetObjectGuid()<found->second->GetObjectGuid()) result[c->GetEntry()]=c;
    }
    return result;
}
inline Spawn const* Anchor(std::vector<Spawn> const& spawns,uint32 entry)
{
    for(auto const& spawn:spawns) if(spawn.data->HasCreatureId(entry)) return &spawn;
    return nullptr;
}
struct NearbyCreature {
    float x,y,z;
    bool operator()(Creature* c) const {
        return c->IsAlive() && std::abs(c->GetPositionZ()-z)<20 &&
            std::hypot(c->GetPositionX()-x,c->GetPositionY()-y)<50+c->GetCombatReach();
    }
};
inline bool SafePoint(Player* self,Spawn const& boss,std::vector<Spawn> const& spawns,Movement::Vector3& found)
{
    Map* map=self->GetMap();
    auto vm=VMAP::VMapFactory::createOrGetVMapManager();
    if(!vm->isHeightCalcEnabled() || !vm->isLineOfSightCalcEnabled()) return false;
    auto const& p=boss.data->position;
    if(!MapManager::ExistMapAndVMap(self->GetMapId(),p.x,p.y)) return false;
    // A living, patrolling or fighting boss can no longer be assumed at its spawn.
    Creature* loaded=map->GetCreature(boss.data->GetObjectGuid(boss.guid));
    if(loaded && loaded->IsInCombat()) return false;
    for(float radius : {55.f,65.f,75.f}) for(unsigned i=0;i<16;++i) {
        float angle=p.o+float(i)*float(M_PI)/8;
        float x=p.x+radius*std::cos(angle),y=p.y+radius*std::sin(angle);
        if(!MapManager::ExistMapAndVMap(self->GetMapId(),x,y))continue;
        float z=map->GetHeight(x,y,p.z+3,true,10);
        float collisionGround=vm->getHeight(self->GetMapId(),x,y,p.z+3,10);
        if(!std::isfinite(collisionGround) || std::abs(collisionGround-z)>1)continue;
        if(!std::isfinite(z) || std::abs(z-p.z)>6 || !MapManager::IsValidMapCoord(self->GetMapId(),x,y,z)) continue;
        bool blocked=false;
        for(auto const& spawn:spawns) {
            auto const& q=spawn.data->position;
            if(std::abs(z-q.z)<20 && std::hypot(x-q.x,y-q.y)<50+spawn.data->wander_distance) {blocked=true;break;}
            Creature* c=map->GetCreature(spawn.data->GetObjectGuid(spawn.guid));
            if(c && c->IsAlive() && std::abs(z-c->GetPositionZ())<20 && std::hypot(x-c->GetPositionX(),y-c->GetPositionY())<50+c->GetCombatReach()) {blocked=true;break;}
        }
        if(blocked) continue;
        // Search already loaded cells only, including summoned creatures. Never force grid/Boss loading.
        std::list<Creature*> creatures; NearbyCreature check{x,y,z};
        MaNGOS::CreatureListSearcher<NearbyCreature> searcher(creatures,check);
        Cell::VisitAllObjects(x,y,map,searcher,100,true);
        if(!creatures.empty())continue;
        // Reject walls/closed doors and incomplete, shortcut or non-navmesh paths.
        if(!map->isInLineOfSight(p.x,p.y,p.z+1.5f,x,y,z+1.5f,true,false))continue;
        PathInfo path(self); path.ExcludeSteepSlopes(); path.setPathLengthLimit(120);
        Movement::Vector3 start(p.x,p.y,p.z),end(x,y,z);
        if(!path.calculate(start,end,false,false) || path.getPathType()!=PATHFIND_NORMAL ||
           (path.getActualEndPosition()-end).length()>1 || path.Length()>120)continue;
        found=end;return true;
    }
    return false;
}
}
#endif
