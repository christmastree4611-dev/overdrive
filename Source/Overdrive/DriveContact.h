#pragma once
#include "DriveTypes.h"

namespace OD {
// Normal points A to B. PointA/B are positions on each shell in world metres.
// Hit is the closing speed at contact in m/s. Ratio is A's share of a
// translational impact and lets the arena mode layer its own knockback.
struct FVehicleContact
{
    FVector Normal=FVector::ForwardVector;
    FVector PointA=FVector::ZeroVector, PointB=FVector::ZeroVector;
    double Hit=0, Ratio=0;
};

// Call once per eligible pair, after both fixed steps. Resolves overlap even
// when separating. Returns true only when an impact applied an impulse.
bool ResolveContact(FState& A,const FSpec& VA,FState& B,const FSpec& VB,float Dt,FVehicleContact& Out);
}

