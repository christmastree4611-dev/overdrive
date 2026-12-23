#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Mirador
{
constexpr int32 Spur=121,Run=122;
constexpr double Peak=181.;
bool Reserved(FVector P,double Buffer);
void Earthworks(FCity& City);
void Build(FCity& City);
struct FHill
{
    FCity& City;
    FIslandData& Data;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Asphalt=RGB(0x444D52),Clay=RGB(0x9D6250),Loam=RGB(0x794531),Shale=RGB(0x766E6A);
    const FColor Timber=RGB(0xA37958),Birch=RGB(0xEAB078),Steel=RGB(0x5F7183),Navy=RGB(0x203140);
    const FColor Orange=RGB(0xFD7132),Sun=RGB(0xFCD069),Milk=RGB(0xFBF0D4),Green=RGB(0x20685F);
    const FColor Sky=RGB(0x68E9E7),Cream=RGB(0xFFF8EB),Dark=RGB(0x1C2B32);
    void Rail(FVector A,FVector B,bool Wood,bool Reflector);
    void Pave(bool Trail);
};
}
