#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Tandem
{
constexpr int32 First=108;
constexpr double CX=-540.,CY=-2790.;
constexpr double HalfWidth=12.,ExitWidth=11.;
inline FVector Home() { return FVector(CX,CY,0.); }
inline FVector Mirror(FVector P) { return FVector(2.*CX-P.X,2.*CY-P.Y,P.Z); }
double Camber(const TArray<FVector>& Line,int32 I);
void Earthworks(FCity& City);
void Build(FCity& City);
struct FCircuit
{
    FCity& City;
    FIslandData& Land;
    TArray<FVector> Laps,Entry,RightEdge;
    TArray<double> Along;
    int32 Half=0;
    const FColor Oxide=RGB(0xCB4526),Amber=RGB(0xF5A630),Blue=RGB(0x129DB1),Aqua=RGB(0x18EDDF);
    const FColor Ink=RGB(0x203142),Steel=RGB(0x586375),Pearl=RGB(0xD3DED7),Cream=RGB(0xFFF2CF);
    explicit FCircuit(FCity& In);
    void Rail(FVector P,FVector Q,FColor Signal,bool Reflector);
    void Exit();
    void Pavement();
    void Stands();
};
}
