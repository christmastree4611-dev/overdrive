#pragma once

#include "DriveTypes.h"
#include "VehicleDamageGeometry.h"

namespace OD::Coachwork::Damage {
inline int Corner(int Wheel,bool Sidecar)
{
    return Sidecar&&Wheel==1?3:Wheel;
}

inline double HubDrop(const FState& S,int Index,double Radius,bool Pneumatic=false)
{
    return Radius*(1.-S.RadiusScale(Index,Pneumatic));
}

// Bend the hub carrier relative to its alignment setting. The disc and the
// caliper share this frame. Only the rotating assembly has radial runout.
inline void BentMount(FTransform& Hub,const FState& S,int Index,bool Bike,bool Caliper,double Spin,bool Pneumatic=false)
{
    const double Amount=S.Bend(Index);
    if (Amount<=0.) return;
    const double Height=Hub.GetTranslation().Z;
    Hub.AddToTranslation(-Z*HubDrop(S,Index,Height,Pneumatic));
    if (Bike||FMath::Abs(Hub.GetTranslation().Y)<.1) return;
    const double Sign=Index%2?-1.:1.;
    const double Toe=FMath::DegreesToRadians(Sign*S.BentToe(Index));
    const double Camber=FMath::DegreesToRadians(Sign*S.BentCamber(Index));
    const double Ripple=Caliper?0.:(.016*Amount*Amount+(Pneumatic?.022*S.Puncture(Index):0.))/(1.+S.Speed*.052);
    Hub.SetRotation(FQuat(Z,Toe+Ripple*FMath::Cos(Spin))*Hub.GetRotation()*
        FQuat(X,Camber+Ripple*FMath::Sin(Spin)));
}

// Keep originals only for sections reaching the tyre shoulder of a damaged
// wheel. Restoring a wheel uses its original vertices, so a repair is exact.
struct FTyreSheet
{
    TArray<FVector> Original;
    int32 Part=0,Section=0;

    bool Keep(const FProcMeshSection& Mesh,double Radius)
    {
        const double Inner=FMath::Square(.757*Radius);
        for (const auto& V:Mesh.ProcVertexBuffer)
        {
            const auto& Q=V.Position;
            if (Q.X*Q.X+Q.Z*Q.Z<Inner) continue;
            Original.Reserve(Mesh.ProcVertexBuffer.Num());
            for (const auto& Point:Mesh.ProcVertexBuffer) Original.Add(Point.Position);
            break;
        }
        return !Original.IsEmpty();
    }
    void Reshape(TArray<P>& Positions,double Radius,double Scale,bool Pedal) const
    {
        Positions=Original;
        if (Scale>=1.||Radius<.001) return;
        const double Neck=Pedal?.899:.757;
        const double Lost=1.-Scale;
        for (P& Q:Positions)
        {
            const double T=FMath::Sqrt(Q.X*Q.X+Q.Z*Q.Z)/Radius;
            if (T<=Neck) continue;
            const double Profile=Sat((T-Neck)/(.978-Neck));
            const double Factor=1.-Ease(Profile)*Lost/T;
            Q.X*=Factor;
            Q.Z*=Factor;
            // Rubber displaced by the shoulder expands across the sidewall.
            Q.Y*=1.+Lost*2.62*FMath::Sin(Half*Profile);
        }
    }
};
}
