#pragma once

#include "VehicleDesign.h"

namespace OD::Coachwork::Flight {
inline void CropNozzle(FMesh& M,double Sign,P Inlet)
{
    const P Jet(-.81,Sign*3.214,1.039);
    const P Axis(.9781476,0,.20791169);
    const P Bend=Jet+Axis*.229;
    M.Rod(Gun,Inlet,Bend,.033,9);
    M.Rod(Grey,Bend,Jet+Axis*.051,.043,10);
    M.Tube(Amber,Jet+Axis*.151,Jet,.039,.067,12);
    M.Rod(Shadow,Jet,Jet-Axis*.006,.052,12);
    M.Ring(Alloy,Jet,Axis,.066,.009,12,5);
}
void Propeller(FDesign& D,P Hub,double Radius,int Count,bool Reverse=false);
void Wing(FDesign& D,P Root,double Span,double Chord,double Tip,double Sweep,double Dihedral,FFinish Skin,double Thickness=.079,bool Stripe=true);
void Tail(FDesign& D,P Foot,double Chord,double Span,double Height,bool Tee=false,bool Twin=false);
void Landing(FDesign& D,double Center,double MainX,double Width,double NoseX,double Wheel,bool Tandem=false);
FMesh& GearLeg(FDesign& D,int Index,P Pivot,P Hub,P Stowed,double Radius,bool Steers);
void Canopy(FDesign& D,P Center,double Length,double Width,double Rise,bool TwoSeats);
}
