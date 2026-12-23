#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Basalt
{
constexpr int32 FirstRoad=100,Count=3;
double Bank(const TArray<FVector>& Path,int32 I,int32 ID);
struct FWorks
{
    FCity& City;
    FIslandData& Data;
    FPass Road[Count];
    TArray<double> Chain[Count];
    explicit FWorks(FCity& In);
    bool Near(FVector P,double Margin,int32 Skip=INDEX_NONE) const;
    void GradePit();
    void Pave();
    void Plant();
};
}
