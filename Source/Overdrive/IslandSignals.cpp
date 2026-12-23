#include "IslandPrivate.h"

namespace OD
{
using namespace Aurora;
namespace
{
// Intersecting avenues never share a green. Each half-cycle contains an
// amber period followed by a short all-red interval before cross traffic.
int32 Phase(int32 Column,int32 Row,float Time)
{
    const double T=FMath::Fmod(FMath::Max(0.,double(Time))+Column*5.+Row*7.,36.);
    const double LaneTime=T<18.?T:T-18.;
    const int32 State=LaneTime<14.?0:LaneTime<16.5?1:2;
    return (T<18.?0:3)+State;
}

int32 LightState(int32 SignalPhase,bool East)
{
    return ((SignalPhase<3)==East)?SignalPhase%3:2;
}
}

float FIsland::StopDistance(FVector Pos,FVector Forward,float Time)
{
    constexpr float Clear=1000000.f;
    if(FMath::Abs(Pos.Z-4.)>3.9 || FMath::Abs(Pos.X)>710. || FMath::Abs(Pos.Y)>510.) return Clear;
    const int32 Column=FMath::RoundToInt((Pos.X+600.)/400.);
    const int32 Row=FMath::RoundToInt((Pos.Y+400.)/400.);
    if(Column<0||Column>3||Row<0||Row>2) return Clear;
    const bool East=FMath::Abs(Forward.X)>.82;
    if(!East&&FMath::Abs(Forward.Y)<.82) return Clear;
    const double X=Column*400.-600.-Pos.X,Y=Row*400.-400.-Pos.Y;
    if(FMath::Abs(East?Y:X)>12.1) return Clear;
    const double Along=East?(Forward.X>0.?X:-X):(Forward.Y>0.?Y:-Y);
    const double Gap=Along-17.78;
    if(Gap<0.||Gap>94.) return Clear;
    return LightState(Phase(Column,Row,Time),East)==0?Clear:float(Gap);
}

void FIslandData::ChangeLights(float Time)
{
    for(int32 ID=0;ID<Signals.Num();++ID)
    {
        FSignalGroup& Group=Signals[ID];
        const int32 Current=Phase(ID%4,ID/4,Time);
        auto* Mesh=Group.Mesh.Get();
        if(!Mesh||Current==Group.Phase) continue;
        Group.Phase=Current;
        auto* Section=Mesh->GetProcMeshSection(0);
        if(!Section||Section->ProcVertexBuffer.Num()!=Group.Direction.Num()*72) continue;
        if(Group.Positions.IsEmpty())
            for(const auto& Vertex:Section->ProcVertexBuffer) Group.Positions.Add(Vertex.Position);
        const FColor On[]={RGB(0x3EFDAB),RGB(0xFFC03D),RGB(0xFD2718)};
        const FColor Off[]={RGB(0x102620),RGB(0x281D16),RGB(0x301515)};
        TArray<FColor> Colors;
        Colors.Reserve(Group.Positions.Num());
        for(const uint8 Axis:Group.Direction)
        {
            const int32 State=LightState(Current,Axis!=0);
            for(int32 K=0;K<3;++K)
            {
                const FColor Lamp=FLinearColor::FromSRGBColor(State==K?On[K]:Off[K]).ToFColor(false);
                for(int32 V=0;V<24;++V) Colors.Add(Lamp);
            }
        }
        Mesh->UpdateMeshSection(0,Group.Positions,{},{},Colors,{});
    }
}
}
