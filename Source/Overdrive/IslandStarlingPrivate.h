#pragma once
#include "IslandStarling.h"
#include "IslandPrivate.h"

namespace OD::Aurora::Starling
{
constexpr double Half=11.5,ExitHalf=10.5,PitHalf=6.5;
double Bank(const TArray<FVector>& Path,int32 I);
void Earthworks(FCity& City);
void Build(FCity& City);
#if !UE_BUILD_SHIPPING
void Audit(FIsland& Island);
#endif

struct FVenue
{
    FCity& City;
    FIslandData& Land;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Halo=RGB(0xF4D333),Lemon=RGB(0xFFEA63),Cyan=RGB(0x22DFE4),Blue=RGB(0x0773B1);
    const FColor White=RGB(0xF4F3E8),Cream=RGB(0xF3EEE3),Red=RGB(0xDC3B42),Slate=RGB(0x6A7C89);
    const FColor Edge=RGB(0x404D5F),Silver=RGB(0xA3B4BC),Road=RGB(0x454852),Runoff=RGB(0x807E75);
    const FColor Navy=RGB(0x1B2C44),Ink=RGB(0x161C27),Mint=RGB(0x26E18F),Sand=RGB(0xCCAE77);
    void Barrier(FVector A,FVector B,FColor Hue,bool Screen=false);
    void Approach();
    void Circuit();
    void Lane();
    void Mechanics();
    void Lighting();
    void PitComplex();
    void Stadium();
};
}
