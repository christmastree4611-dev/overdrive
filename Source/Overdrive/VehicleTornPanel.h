#pragma once

#include "DriveTypes.h"
#include "VehicleDamageGeometry.h"

namespace OD::Coachwork::Damage {
// A short length of torn fascia, still attached by its innermost fastener.
// Coordinates are in the body frame, with one local spring for each end.
struct FTornStrip
{
    int32 Seed=0;
    P Pivot=O,Out=X;
    double Sign=1.,Severity=0.,Limit=0.;
    double Roll=0.,Speed=0.,Twist=0.,TwistSpeed=0.,Time=0.;
    FTransform Pose(double Ride) const;
    void Advance(const FState& S,double Dt);
};

// Project a small regular grid onto the distorted shell. The longest run of
// adjacent paint samples gives a continuous strip, even across mesh seams.
// Nothing is selected on a grille, open wheel or gap in the bodywork.
struct FStripSearch
{
    bool Begin(const FShape& Shape,bool Front);
    void Collect(const FSheet& Sheet,const FProcMeshSection& Mesh,const FSurface& Surface,P Origin);
    bool Build(FMesh& Loose,FMesh& Backing,FTornStrip& Strip) const;
private:
    struct FCell
    {
        double Depth=-20.;
        FColor Paint;
    };
    static constexpr int Across=21, Up=11;
    FCell Grid[Across][Up];
    P Out=X,Along=Y,Start=O;
    int32 Seed=0;
    bool Torn=false;
    double Unit=1.,Step=.051,Sign=1.,Severity=0.;
    P Position(int I,int J) const;
};
}
