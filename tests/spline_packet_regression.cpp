// Native serialization regression. See run_spline_packet_regression.py.
#include "MoveSpline.h"
#include "packet_builder.h"
#include "WorldPacket.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
char const* g_mainLogFileName = nullptr;
using namespace Movement;
static void require(bool ok, char const* why) { if (!ok) { std::cerr << why << "\n"; std::exit(1); } }
static bool near(Vector3 a, Vector3 b) { return (a-b).length() < 0.01f; }
struct Packet { Vector3 start; uint32 duration; std::vector<Vector3> nodes; int last; };
static Packet packet(MoveSpline const& spline, unsigned budget=80)
{
    WorldPacket wire;
    Packet p;
    p.last = PacketBuilder::WriteMonsterMove(spline, wire, spline._currentSplineIdx()+1, budget);
    uint32 id, flags, count; uint8 type;
    wire >> p.start.x >> p.start.y >> p.start.z >> id >> type >> flags >> p.duration >> count;
    require(type==0, "unexpected facing");
    Vector3 dest; wire >> dest.x >> dest.y >> dest.z;
    for (uint32 i=1; i<count; ++i) {
        uint32 packed; wire >> packed;
        auto sign=[](uint32 v,unsigned bits) { return int32(v << (32-bits)) >> (32-bits); };
        Vector3 offset(sign(packed&2047,11)*.25f, sign((packed>>11)&2047,11)*.25f, sign(packed>>22,10)*.25f);
        p.nodes.push_back(dest-offset);
    }
    p.nodes.push_back(dest);
    require(wire.rpos()==wire.size(), "unparsed bytes");
    return p;
}
static void verify(MoveSpline const& spline, Packet const& p)
{
    require(near(p.start,spline.ComputePosition()), "packet starts at stale origin");
    int first=spline._currentSplineIdx()+1;
    for (unsigned i=0;i<p.nodes.size();++i)
        require(near(p.nodes[i],spline.getPath()[first+i]), "omitted or reordered unvisited corner");
    int end=first+int(p.nodes.size())-1;
    require(p.duration==uint32(spline._Spline().length(end)-spline.timePassed()), "duration does not match transmitted endpoint");
    double length=(p.nodes[0]-p.start).length();
    for(unsigned i=1;i<p.nodes.size();++i) length+=(p.nodes[i]-p.nodes[i-1]).length();
    require(std::abs(length*1000/p.duration-7.0)<.06, "wire movement accelerated");
}
int main()
{
    MoveSplineInitArgs args; args.velocity=7; args.splineId=123;
    // Alternating right angle corners expose endpoint skipping; all pack offsets are representable.
    for(int i=0;i<201;++i) args.path.push_back(Vector3((i+1)/2, i/2, 0));
    MoveSpline spline; spline.Initialize(args);
    Packet initial=packet(spline); verify(spline,initial);
    require(initial.nodes.size()==80 && initial.last==81, "80 endpoint budget not honored");
    spline.updateState(spline._Spline().length(78)+71);
    Packet continuation=packet(spline); verify(spline,continuation);
    require(continuation.nodes.size()==80 && continuation.last==158, "continuation budget wrong");
    spline.updateState(spline._Spline().length(156)+71-spline.timePassed());
    Packet tail=packet(spline); verify(spline,tail); require(tail.last==-1,"tail should finish");
    std::cout << "201-node path: initial=" << initial.duration << "ms, continuation=" << continuation.duration << "ms, tail=" << tail.duration << "ms; speed matches 7 yd/s (integer segment timing); all corners retained\n";
    for (unsigned count : {80u, 81u, 82u}) {
        MoveSplineInitArgs boundary = args; boundary.path.resize(count);
        MoveSpline check; check.Initialize(boundary);
        Packet p = packet(check); verify(check,p);
        require(p.nodes.size()==std::min(count-1,80u), "budget boundary count wrong");
        require((p.last==-1)==(count<=81), "budget boundary completion wrong");
    }
    // Same geometry and timestamps with a nonzero public path offset must be identical.
    args.path_Idx_offset=900; MoveSpline offset; offset.Initialize(args); offset.updateState(spline.timePassed());
    verify(offset,packet(offset));
    args.path_Idx_offset=0; args.path.resize(3); MoveSpline shortPath; shortPath.Initialize(args);
    Packet shortPacket=packet(shortPath); verify(shortPath,shortPacket);
    require(shortPacket.nodes.size()==2 && shortPacket.last==-1,"short path lost first corner");
    shortPath.updateState(71); verify(shortPath,packet(shortPath));
    args.path.resize(2); MoveSpline oneSegment; oneSegment.Initialize(args); verify(oneSegment,packet(oneSegment));
    verify(oneSegment,packet(oneSegment,1));
    std::cout << "80/81/82-node boundaries, 2/3-node paths and offset=900: passed\n";
}
