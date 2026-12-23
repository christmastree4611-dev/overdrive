#pragma once
#include "DriveTypes.h"

namespace OD::Hauling
{
constexpr double PinHeight=1.317;
constexpr double CenterToPin=3.396;
constexpr double TandemX=5.87;
constexpr double TowLength=3.21;
constexpr int32 FirstYardLink=-2;
inline FVector Pin(const FState& S,const FSpec& V)
{
    return S.Pos+S.Rot.RotateVector(FVector(-V.Wheelbase*.5,0,2.061*V.WheelRadius+.192));
}
inline FVector Eye(const FState& S)
{
    return S.Pos+S.Rot.GetUpVector()*PinHeight;
}
inline FVector Fairlead(const FState& S)
{
    return S.Pos+S.Rot.RotateVector(FVector(-TowLength,0,1.46));
}
inline FVector RecoveryPoint(const FState& S,const FSpec& V)
{
    return S.Pos+S.Rot.RotateVector(FVector(V.Length*.455,0,FMath::Min(.56,V.Height*.45)));
}
bool Aligned(const FState& S,const FSpec& V,const FState& Trailer);
void Snap(FState& Trailer,const FState& Truck,const FSpec& Tractor);
void Follow(FState& Trailer,const FSpec& Cargo,FState& Truck,const FSpec& Tractor,
    const FControls& Input,const FRules& Rules,float Dt,FProbe Probe);
bool Cable(FState& Truck,const FSpec& Tractor,FState& Car,const FSpec& Other,float Dt);
}

