#pragma once

#include "DriveTypes.h"
#include "VehicleWindshield.h"

namespace OD::Coachwork {
// Drawn only from inside a wet, glazed cabin. Vertex/index counts stay fixed.
// Arms update at render rate, water evolves in smaller steps and draws at 30 Hz.
struct FRainFilm
{
    TArray<P> Arms,Normals,Water;
    void Build(FMesh& M,const FWindscreen& Shape,P View,double PanelX,double Intensity=.5);
    bool Step(const FState& S,double Dt,double Intensity);
    bool Dry() const {return Wetness<=.001&&Phase==0.;}

private:
    struct FDrop
    {
        double U=0.,V=0.,Size=0.,Age=0.,Life=0.,Slip=0.;
    };
    FWindscreen Pane;
    P Eye=O;
    double DashX=0.;
    P OutsideDash(P Position) const;
    FRandomStream Random{280184};
    static constexpr int Rings=8;
    P Ellipse[Rings];
    TArray<FDrop> Drops;
    TArray<P> ArmPoint,ArmNormal;
    double Length[2]{},Phase=0.,Delay=0.,Angle=.077,Wetness=0.,Dwell=0.;
    void Sweep();
    void Spawn(FDrop& D,double Wait);
    void Stream(const FState& S,double Dt,double Intensity);
    void Picture();
};
}
