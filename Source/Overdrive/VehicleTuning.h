#pragma once

#include "DriveTypes.h"

namespace OD {
// The kit attaches to bodywork at both ends of a road vehicle.
bool SupportsBumper(const FSpec& Vehicle);
// 0 keeps the factory livery. 1..99 replaces all existing team numerals.
bool SupportsNumber(const FSpec& Vehicle);

// Keep handling and visible spring perch adjustment in lockstep.
inline float RideOffset(const FSpec& V,int32 Ride)
{
    if (Ride<1||Ride>4||
        (V.Kind!=EKind::Car&&V.Kind!=EKind::Bike&&V.Kind!=EKind::Amphibian)) return 0.f;
    const auto& Ability=V.Ability;
    if (Ability==TEXT("bike")||Ability==TEXT("tank")||Ability==TEXT("dozer")||
        Ability==TEXT("monowheel")||Ability==TEXT("icesail")||Ability==TEXT("sled")||
        Ability==TEXT("snowbike")||Ability==TEXT("sidecar")||V.Body==TEXT("ebike")||
        V.Body==TEXT("semitrailer")) return 0.f;
    const int32 Steps=Ride>2?Ride-2:-Ride;
    const float Height=Steps*FMath::Min(V.Travel*.2f,.039f);
    return FMath::Max(Height,-FMath::Min(.165f*V.WheelRadius,.052f*V.Height));
}
}
