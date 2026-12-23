#pragma once
#include "DriveTypes.h"

namespace OD::Winch
{
inline FVector Fairlead(const FState& S)
{
    return S.Pos+S.Rot.RotateVector(FVector(1.81,0,.62));
}

inline FVector Aim(const FState& S,const FControls& C)
{
    const FVector Nose=S.Rot.GetForwardVector();
    return (Nose+S.Rot.GetRightVector()*(C.Turn*.62)+S.Rot.GetUpVector()*(C.Pitch*.34)).GetSafeNormal();
}

inline void Attach(FState& S,const FVector& Anchor,int32 Index=-1)
{
    S.Anchor=Anchor;
    S.Tether=Index;
    S.Engaged=true;
    S.Deployed=0;
    S.Trim=0;
    S.CableLength=float(FVector::Dist(Anchor,Fairlead(S)));
}

inline void Release(FState& S)
{
    S.Engaged=false;
    S.Tether=-1;
    S.Trim=0;
    S.AbilityTime=.38f;
}

inline void Reel(FState& S,const FControls& C,float Dt,FState* Other=nullptr,float MassRatio=0)
{
    if (!S.Engaged)
    {
        S.Deployed=FMath::Max(0.f,S.Deployed-Dt*5.6f);
        if (S.Deployed==0) S.Anchor=FVector::ZeroVector;
        return;
    }
    const FVector Delta=S.Anchor-Fairlead(S);
    const float Length=float(Delta.Size());
    if (!C.Special || Length<4.3f || Length>144.f || S.CrashTime>0)
    {
        Release(S);
        return;
    }
    // Cast first. Take up the slack at the actual distance to the anchor
    // when the head arrives, even when both vehicles are in motion.
    if (S.Deployed<1.f)
    {
        S.Deployed=FMath::Min(1.f,S.Deployed+Dt*226.f/Length);
        S.CableLength=Length;
        return;
    }
    const FVector Axis=Delta/Length;
    const float Rate=float(((Other?Other->Vel:FVector::ZeroVector)-S.Vel)|Axis);
    const float ReelSpeed=38.f+26.f*C.Gas+13.f*float(C.Boost);
    S.CableLength=FMath::Max(4.7f,S.CableLength-Dt*ReelSpeed);
    // A cable can pull but never push. Limit the force for both masses and
    // transfer equal and opposite impulses when the other end is mobile.
    const float Stretch=FMath::Max(0.f,Length-S.CableLength);
    const float MaxPull=28.f/FMath::Max(1.f,MassRatio);
    const float Pull=Stretch>0?FMath::Clamp(Stretch*7.2f+Rate*1.62f,0.f,MaxPull):0.f;
    const FVector Impulse=Axis*(Pull*Dt);
    S.Trim=Pull/MaxPull;
    S.Vel+=Impulse;
    if (Pull>0) S.Pulled=true;
    if (Other)
    {
        Other->Vel-=Impulse*MassRatio;
        if (Pull>0) Other->Pulled=true;
    }
    if (S.Grounded)
        S.Omega+=S.Support*((Impulse|S.Rot.GetRightVector())*.082);
}
}

