#pragma once
#include "DriveTypes.h"

namespace OD::GridLaunch
{
constexpr float Band=.095f;
inline float Sweet(const FSpec& V)
{
    return V.Kind==EKind::Bike?.535f:V.Drive==EDrive::Front?.485f:V.Drive==EDrive::Rear?.56f:.635f;
}
inline bool Ready(const FState& S,const FSpec& V)
{
    return FMath::Abs(S.LaunchCharge-Sweet(V))<=Band;
}
inline float Match(const FState& S,const FSpec& V)
{
    const float Error=FMath::Abs(S.LaunchCharge-Sweet(V));
    return FMath::Clamp(1.f-(Error-Band)*4.2f,0.f,1.f);
}
inline bool Eligible(const FSpec& V,const FState& S)
{
    if (V.Kind!=EKind::Car && V.Kind!=EKind::Bike && V.Kind!=EKind::Amphibian) return false;
    if (V.TopSpeed<18 || V.Ability==TEXT("bike") || V.Body==TEXT("ebike") ||
        V.Ability==TEXT("tank") || V.Ability==TEXT("dozer") || V.Ability==TEXT("icesail")) return false;
    return !S.InWater && !S.Engaged && S.Vel.SizeSquared()<2.25;
}
inline bool Electric(const FSpec& V)
{
    return V.Ability==TEXT("ev") || V.Ability==TEXT("wheelbase") ||
        (V.Kind==EKind::Bike && V.Gears==1 && V.Ability==TEXT("jump"));
}
// During the countdown the wheels are stationary and the clutch is open.
// The accelerator sets the unloaded engine speed or EV torque request.
inline void Stage(FState& S,const FSpec& V,const FControls& C,float Count,float Dt)
{
    if (Count<=0 || Dt<=0 || !Eligible(V,S)) return;
    const bool EV=Electric(V);
    const float Idle=EV?0.f:FMath::Clamp(.12f*V.Redline,290.f,1450.f)/V.Redline;
    const float Goal=FMath::Lerp(Idle,.928f,FMath::Clamp(C.Gas,0.f,1.f));
    const float Gain=FMath::Clamp(FMath::Sqrt(1420.f/V.Mass),.72f,1.39f);
    const float Level=FMath::Max(Idle,S.LaunchCharge);
    const float Rate=Goal>Level?1.36f*Gain:1.02f*Gain;
    S.LaunchCharge=Level+FMath::Clamp(Goal-Level,-Dt*Rate,Dt*Rate);
    S.LaunchTime=Count<=Dt && S.LaunchCharge>Idle+.07f?1.f:0.f;
    if (!EV && V.Engine!=EEngineProfile::Standard)
    {
        S.MotorLoad=FMath::Lerp(S.MotorLoad,C.Gas,FMath::Min(1.f,Dt*10.f));
        if (V.Engine==EEngineProfile::Turbo)
        {
            // Free revs build less pressure than pulling against road load.
            const float Pressure=.57f*S.MotorLoad*FMath::Clamp(2.f*S.LaunchCharge,0.f,1.f);
            S.Pressure=FMath::Lerp(S.Pressure,Pressure,FMath::Min(1.f,Dt*3.8f));
        }
    }
    S.Rpm=EV?0.f:S.LaunchCharge*V.Redline;
    S.Torque=0;
    S.Clutch=0;
}
}
