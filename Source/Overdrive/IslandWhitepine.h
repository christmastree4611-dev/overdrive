#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Whitepine
{
constexpr int32 FirstRoad=88,RoadCount=5;
constexpr double ValleyZ=121.,IceZ=118.,TopZ=555.;
double Bank(const TArray<FVector>& Route,int32 I,int32 ID);
double Shore(double X,double Y);
struct FNetwork
{
    FPass Roads[RoadCount];
    TArray<double> Length[RoadCount];
    FNetwork();
    double Nearest(FVector P,int32 ID) const;
    bool Near(FVector P,double Margin,int32 Skip=INDEX_NONE) const;
};
void Earthworks(FCity& City);
void Roads(FCity& City,const FNetwork& Network);
void Lift(FCity& City);
void Village(FCity& City,const FNetwork& Network);
void Timberline(FCity& City,const FNetwork& Network);
void Build(FCity& City);
}
