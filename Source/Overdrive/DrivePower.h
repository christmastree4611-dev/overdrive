#pragma once
#include "DriveLaunch.h"

namespace OD::Powertrain
{
// Torque fraction at 0, 20, 40, 60, 80 and 100% redline. Power and peak
// torque remain properties of the individual engine. Rates are in 1/s.
struct FBand
{
    float Torque[6];
    float Pickup, Spin; // Induction response and crankshaft speed response.
    float Takeup, Overrun; // Clutch engagement as a redline fraction, coast torque factor.
    float Shift, Kick; // Shift duration multiplier and full-pedal downshift threshold.
};
inline const FBand& Band(EEngineProfile Kind)
{
    static constexpr FBand Profiles[]=
    {
        {{1.f,1.f,1.f,1.f,1.f,1.f},      0.f,19.f,.41f,1.f,1.f,.81f}, // Original
        {{.56f,.76f,.93f,1.f,.94f,.84f},11.f,16.f,.40f,.91f,1.22f,.75f}, // Classic
        {{.64f,.84f,.99f,1.f,.98f,.88f},21.f,20.f,.43f,.94f,1.f,.79f}, // Turbo
        {{.40f,.57f,.76f,.94f,1.f,.96f},36.f,27.f,.51f,1.19f,.64f,.91f}, // Race
        {{.74f,.94f,1.f,.99f,.95f,.82f}, 8.f,13.f,.36f,1.16f,1.28f,.74f}, // Diesel
        {{.71f,.88f,.99f,1.f,.91f,.78f},15.f,17.f,.38f,1.12f,1.06f,.77f}, // Muscle
        {{.43f,.59f,.74f,.89f,1.f,.98f},29.f,30.f,.48f,.69f,.86f,.90f} // Rotary
    };
    return Profiles[static_cast<uint8>(Kind)];
}

inline float Shape(EEngineProfile Kind,float X)
{
    if (Kind==EEngineProfile::Standard)
        return FMath::Clamp(1.f-1.02f*(X-.61f)*(X-.61f),.5f,1.f);
    const auto& Values=Band(Kind).Torque;
    const float Point=5.f*FMath::Clamp(X,0.f,1.f);
    const int32 I=FMath::Min(4,int32(Point));
    return FMath::Lerp(Values[I],Values[I+1],Point-I);
}

// Steady full-throttle crankshaft torque before drivetrain losses. The
// power ceiling and redline are vehicle-specific and include garage tuning.
inline float TorqueAt(const FSpec& V,float Rpm,bool Electric)
{
    const float X=FMath::Clamp(Rpm/V.Redline,0.f,1.f);
    float Fraction=Electric?1.f:Shape(V.Engine,X);
    if (!Electric && V.Engine!=EEngineProfile::Standard)
    {
        // A high-output variant may need a flatter curve past peak torque
        // to reach its rated power before the limiter, even after upgrades.
        const bool HighRev=V.Engine==EEngineProfile::Race || V.Engine==EEngineProfile::Rotary;
        if (X>=(HighRev?.8f:.6f))
        {
            const float Rated=V.Power*1000.f/(V.Torque*V.Redline*.10472f*.971f);
            Fraction=FMath::Max(Fraction,FMath::Min(1.f,Rated));
        }
    }
    const float Ceiling=V.Power*1000.f/FMath::Clamp(Rpm*.10472f,1.f,10000.f);
    return FMath::Clamp(V.Torque*Fraction,0.f,Ceiling);
}
inline float TorqueAt(const FSpec& V,float Rpm)
{
    return TorqueAt(V,Rpm,GridLaunch::Electric(V));
}

// Spool against exhaust load. A short interruption when the clutch opens
// preserves most of the pressure, a longer lift vents it before tip-in.
inline float Request(FState& S,EEngineProfile Kind,float X,float Pedal,float Dt)
{
    if (Kind==EEngineProfile::Standard)
    {
        S.MotorLoad=Pedal;
        return Pedal;
    }
    const auto& B=Band(Kind);
    const float Pickup=B.Pickup*(Pedal>S.MotorLoad?1.f:2.3f);
    S.MotorLoad=FMath::Lerp(S.MotorLoad,Pedal,1.f-FMath::Exp(-Dt*Pickup));
    float Demand=FMath::Min(Pedal,FMath::Lerp(Pedal,S.MotorLoad,.64f));
    if (Kind==EEngineProfile::Turbo)
    {
        const float Load=S.MotorLoad*FMath::Clamp((X-.105f)*2.55f,0.f,1.f);
        const float Target=S.ShiftTime>0?.62f*Load:Load;
        const float Rate=Target>S.Pressure?2.7f+2.8f*X:6.6f;
        S.Pressure=FMath::Lerp(S.Pressure,Target,1.f-FMath::Exp(-Dt*Rate));
        Demand*=1.f-.28f*(1.f-S.Pressure)*FMath::Clamp(1.64f*(Pedal-.26f),0.f,1.f);
    }
    return Demand;
}
}
