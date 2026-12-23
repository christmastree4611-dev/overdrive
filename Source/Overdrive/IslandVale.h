#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Vale
{
constexpr int32 FirstRoad=103,Count=5;
constexpr double CenterX=-4250.;
inline FVector At(double X,double Y,double Z) { return FVector(CenterX+X,Y,Z); }
double Elevation(double X,double Y);
double Canal(double X);
double Coast(double X,double Y);
double Camber(const TArray<FVector>& Path,int32 I,int32 ID);
void Earthworks(FCity& City);
void Build(FCity& City);
FColor FieldColor(double X,double Y,double F);

struct FValley
{
    FCity& City;
    FIslandData& Data;
    FPass Route[Count];
    TArray<FVector> Parcels;
    explicit FValley(FCity& In);
    bool Clear(FVector P,double Radius,int32 Skip=INDEX_NONE) const;
    bool Available(FVector P,double Radius) const;
    void Pave();
    void Bridges();
    void Harvest();
    void CropPlot();
    void Villages();
    void Orchard();
};
}
