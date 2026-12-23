#pragma once
#include "IslandBelvedere.h"
#include "IslandPrivate.h"

namespace OD::Aurora::Belvedere
{
constexpr double Half=13.25,EntryHalf=11.7;
double CrossSlope(double X);
double EstateTilt(int32 I);
void EstateTerrain(FCity& City);
void Earthworks(FCity& City);
void Build(FCity& City);
#if !UE_BUILD_SHIPPING
void Audit(FIsland& Island);
void EstateAudit(FIsland& Island);
#endif

struct FLayout
{
    TArray<FVector> P,Across;
    TArray<double> S;
    FLayout();
};
const FLayout& Lap();

struct FDowns
{
    FCity& City;
    FIslandData& Land;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Cream=RGB(0xF9ECCD),White=RGB(0xFCF9EB),Gold=RGB(0xEFC762),Chrome=RGB(0xC6CCCB);
    const FColor Scarlet=RGB(0xBD3527),Emerald=RGB(0x105343),Fir=RGB(0x234537),Mint=RGB(0x73E8BA);
    const FColor Navy=RGB(0x243745),Slate=RGB(0x566065),Iron=RGB(0x263235),Steel=RGB(0x788989);
    const FColor Gravel=RGB(0xC6A476),Tarmac=RGB(0x474A4F),Lawn=RGB(0x6C933C);
    const FColor Brick=RGB(0xAF6242),Stone=RGB(0xBFA07B),Oak=RGB(0x95643E),Glass=RGB(0x39566F);
    void Rail(FVector A,FVector B,FColor Hue,bool Fence=false);
    void Viaduct();
    void Circuit();
    void Lane();
};
}
