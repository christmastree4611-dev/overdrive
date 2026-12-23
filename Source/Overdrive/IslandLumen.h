#pragma once
#include "IslandPrivate.h"

// The road plan is built from identical control points during earthworks and
// construction. Rendering, tyre probes and the creator all use the same grade.
namespace OD::Aurora::Lumen
{
constexpr int32 FirstRoad=79;
constexpr int32 RoadCount=9;
double Bank(const TArray<FVector>& Route,int32 I,int32 ID);
struct FNetwork
{
    FPass Roads[RoadCount];
    FNetwork();
    bool Near(FVector P,double Margin,int32 Skip=INDEX_NONE) const;
    void Lay(FCity& City) const;
    void Art(FCity& City) const;
};
void Earthworks(FCity& City);
void Cableway(FCity& City);
void YachtClub(FCity& City);
void Hillsides(FCity& City,const FNetwork& Network);
void Build(FCity& City);
}
