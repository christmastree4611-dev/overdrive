#pragma once

#include "VehicleDesign.h"

namespace OD::Coachwork {
// Cockpit-only geometry. The offsets are relative to the driver's eye and the
// same moving grips anchor the animated gloves and both two-link arm chains.
struct FControlRig
{
    enum EPart { Fascia, Steering, ArmLeft, ArmRight, CuffLeft, CuffRight, Speed, Tach, Charge, Count };
    enum class EStyle : uint8 { Street, Race, Classic, Utility, Marine, Air, Bar };
    struct FPose { FTransform Transform[Count]; };
    EStyle Style=EStyle::Street;
    EKind Kind=EKind::Car;
    P Eye=O,Panel=O,Center=O;
    FFinish Paint=White,Accent=White;
    double Reach=0.,Scale=1.,Radius=.17,Hand=1.,SpeedLimit=1.,RPM=1.,Limit=35.;
    bool IsBike=false,HandlebarMirror=false,Pedal=false,Gauges=false,Sticks=false,Drift=false,WingCar=false;
    double MirrorSpace=0.;
    void Set(const FDesign& D);
    void Build(FMesh (&Meshes)[Count]) const;
    FPose Pose(const FState& S) const;
    void RearView(FMesh& Mesh) const;
    FTransform RearPose(double Fov) const;
private:
    P Dial(double Sign) const;
    P Grip(double Sign) const;
    P Wrist(double Sign) const;
    void Glove(FMesh& M,double Sign) const;
    void Rim(FMesh& M) const;
    void Yoke(FMesh& M) const;
    void Handlebar(FMesh& M) const;
    void GaugesAndTrim(FMesh& M) const;
    void Analogue(FMesh& M) const;
    void Sleeve(FMesh& M,bool Upper) const;
};
}
