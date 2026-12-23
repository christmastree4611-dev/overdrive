#pragma once

#include "VehicleDesign.h"

namespace OD::Coachwork::Proa {
inline P RingPin(){return P(.311,-1.362,.327);}
inline P Heel(){return P(2.178,-1.344,1.973);}
inline P Traveler(double Lean){return Y*(FMath::Clamp(Lean/35.,-1.,1.)*.861);}
inline P Seat(){return P(-1.357,0,.931);}
inline P Mast(bool Outboard){return Outboard?P(.319,1.863,.153):P(.389,-1.637,.231);}
inline P Aft(){return P(-3.508,-1.628,.267);}
inline P Clew(){return P(-5.593,0,.869);}
inline P Peak(){return P(-3.737,0,4.853);}
inline P Corner(double Side){return P(-2.601,Side<0.?-1.498:1.883,.439);}
inline bool Moves(int Id){return Id>=ProaFloat&&Id<=ProaSheetOuter;}
inline bool OnCart(int Id){return Id==Occupant||Id==Interior||Id==ExternalSteer||Id==ProaSeat;}
inline FTransform Arm(double Lean,double Rise)
{
    // Balancing the sailing platform lifts or lowers the secondary hull
    // around the root beam. Both crossbeams stay pinned at the main hull.
    const FQuat Roll(X,.033*Sat(Rise)-.067*FMath::Clamp(Lean/35.,-1.,1.));
    const P Pivot=RingPin()*100.;
    return FTransform(Roll,Pivot-Roll.RotateVector(Pivot));
}
inline FTransform Pose(int Id,double Lean,double Rise,double Trim,double Steering,double HeelHeight=0.)
{
    if (Id==ProaFloat) return Arm(Lean,Rise);
    if (Id==ProaSeat) return FTransform(Traveler(Lean)*100.);
    if (Id==ProaBubble)
    {
        // A bubble travels to the high side. Hiking in that direction
        // counteracts the roll and brings it back over the mint centre.
        const double Offset=FMath::Clamp(HeelHeight*2.49,-1.,1.);
        return FTransform((Seat()+Traveler(Lean)+P(-.238,.349*Offset,.197-.059*Offset*Offset))*100.);
    }
    const bool OuterHull=Id==ProaPostR||Id==ProaFoilR||Id==ProaSheetOuter;
    const FTransform Base=OuterHull?Arm(Lean,Rise):FTransform::Identity;
    if (Id==ProaSheetInner||Id==ProaSheetOuter)
    {
        const P Start=Base.TransformPosition(Corner(OuterHull?1.:-1.)*100.)*.01;
        const P End=Heel()+FQuat(Z,FMath::DegreesToRadians(Trim)).RotateVector(Clew());
        return Vale::Span(Start,End);
    }
    const double Drop=.8*Sat(Rise);
    const bool Stern=Id==ProaRudder;
    const P Head=Stern?Aft():Mast(OuterHull);
    const P Top=Base.TransformPosition(Head*100.);
    const bool Spar=Id==ProaPostL||Id==ProaPostR||Stern;
    if (!Spar) return FTransform(Base.GetRotation(),Top-Z*(100.*(.791+Drop)));
    const FQuat Yaw=Stern?FQuat(Z,-.86*FMath::DegreesToRadians(Steering)):FQuat::Identity;
    return FTransform(Yaw,Top,P(1,1,1.+Drop/.791));
}
}
