#pragma once

#include "Foot.h"
#include "PilotLook.h"
#include "VehicleGeometry.h"

namespace OD::RacingSuit {
// Every moving part has an independent rigid transform. Distances remain in
// metres until binding a mesh to the world or to the native review harness.
enum EJoint
{
    Hips,Chest,Helmet,Thigh,Calf,Heel,Toe,Arm,Cuff,Hand,
    SideCount=7,Parts=Thigh+2*SideCount
};
struct FHandTarget
{
    FVector Grip=FVector::ZeroVector;
    FQuat Frame=FQuat::Identity;
    bool Attached=false;
};
struct FSample
{
    FHandTarget Palms[2];
    FVector Floor=FVector::UpVector;
    FVector Travel=FVector::ForwardVector;
    double Speed=0.,Time=0.,Phase=0.,Wave=0.,Pitch=0.,Glance=0.;
    double Crouch=0.,Landing=0.,Leap=0.,Lift=0.,Aim=0.,Recoil=0.,Exhausted=0.;
    double PitchLoad=0.,RollLoad=0.,TurnRate=0.,Wet=0.;
    bool Grounded=false,Seated=false;
};
struct FPose
{
    FTransform Bone[Parts];
    void Evaluate(const FSample& S);
private:
    void Set(int Index,FVector At,FQuat Q=FQuat::Identity);
    FVector Bend(int Index,FVector Start,FVector Goal,FVector Pole,double A,double B);
    void Sleeve(int Index,FVector Start,FVector Palm,FVector Pole,const FHandTarget& Grip,double Sign);
};
void BuildSuit(Coachwork::FMesh (&Meshes)[Parts],const FPilotLook& Style);
}
