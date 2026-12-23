#include "IslandPrivate.h"

namespace OD
{
using namespace Aurora;

float FIsland::BridgeAge() const
{
    return Data ? Data->Bascule.Age : -1.f;
}

bool FIsland::TryBascule(FVector Pos,FVector Vel)
{
    if(!Data || Data->Bascule.Age>=0.f || Pos.X< -2020. || Pos.X> -1790. ||
       Pos.Y<2026. || Pos.Y>2036. || Vel.X<32. || FMath::Abs(Vel.Y)>13. ||
       Pos.Z<5. || Pos.Z>19.) return false;
    SetBridgeAge(0.f);
    return true;
}

void FIsland::SetBridgeAge(float Age)
{
    if(!Data) return;
    FBascule& Lift=Data->Bascule;
    Lift.Age=(Age>=0.f&&Age<23.f)?Age:-1.f;
    const double Pose=Lift.Age<0.f?0.:Ramp(0.,2.3,Lift.Age)*Ramp(23.,20.,Lift.Age);
    if(Pose==Lift.Pose || Lift.FirstFace==INDEX_NONE) return;
    Lift.Pose=Pose;
    Lift.Dirty=true;
    // The east tongue recesses under the fixed deck. Both moving surfaces
    // stay inside their stowed XY bounds and retain the original hash entries.
    const FVector Across=FVector::RightVector*14.;
    const auto Panel=[&](int32 I,FVector A,FVector Axis)
    {
        const FVector N=Axis^Across;
        const double Inv=N.Z>.0001?1./N.Z:0.;
        const FVector Normal=Inv>0.?N.GetSafeNormal():FVector::ZeroVector;
        Data->Surfaces[I]={A,Axis,Axis+Across,Normal,Inv,ESurface::Asphalt};
        Data->Surfaces[I+1]={A,Axis+Across,Across,Normal,Inv,ESurface::Asphalt};
    };
    Panel(Lift.FirstFace,Lift.Hinge-Across*.5,Lift.Tilt().RotateVector(FVector::ForwardVector*64.));
    Panel(Lift.FirstFace+2,Lift.Tongue()-Across*.5,FVector::ForwardVector*(40.*(1.-Pose)));
}

void FIslandData::RenderLift()
{
    FBascule& Lift=Bascule;
    if(!Lift.Dirty) return;
    if(Lift.Decks[0].IsValid())
        Lift.Decks[0]->SetWorldLocationAndRotation(Lift.Hinge*100.,Lift.Tilt());
    if(Lift.Decks[1].IsValid())
        Lift.Decks[1]->SetWorldLocation(Lift.Tongue()*100.);
    if(Lift.Decks[2].IsValid())
        Lift.Decks[2]->SetWorldScale3D(FVector(1.,1.,1.+36.*FMath::Tan(.166*Lift.Pose)/4.25));
    if(Lift.Decks[3].IsValid())
        Lift.Decks[3]->SetVisibility(Lift.Pose>.04);
    Lift.Dirty=false;
}
}
