#pragma once

#include "VehicleGeometry.h"

namespace OD::Coachwork::BoxStop {
inline double Rise(double Progress)
{
    return Ease((Progress-.2)/.09)-Ease((Progress-.76)/.06);
}
inline double Elevation(double Progress) {return .12*Rise(Progress);}
inline double Travel(double Jounce,double RiseFactor) {return Lerp(Jounce,-.026,RiseFactor);}

// A fresh assembly approaches from the bumper while the discarded one rolls
// towards the centre of the car. Crossing the same path at different times
// keeps the wheel sockets and both mechanics' hands clear.
inline FTransform Transfer(const FTransform& AtHub,double Progress,double Lift,bool Replacement,double Radius,double Spin)
{
    const double T=Replacement?1.-Progress:Progress;
    if (T<=.305) return AtHub;
    const P Seat=AtHub.GetTranslation()*.01;
    const double Along=(Seat.X>=0.?1.:-1.)*(Replacement?1.:-1.);
    const double Side=Seat.Y<0.?-1.:1.;
    const double Extract=Ease((T-.305)/.103);
    const double Roll=Ease((T-.386)/.118);
    const double Clear=Ease((T-.499)/.392);
    const double Ground=Ease((T-.385)/.083);
    const double Free=Ease((T-.329)/.083);
    const double Lane=FMath::Min(.907,FMath::Abs(Seat.X)*.643);
    const double Push=.413*Extract+.294*Roll+4.51*Clear;
    const double Trail=Lane*Roll+.081*Clear;
    const double Turn=Along*Side*1.516*Ease((T-.477)/.104);
    const double RollDistance=Trail+4.51*Clear;
    const FQuat Flat=FQuat::Slerp(AtHub.GetRotation(),FQuat(Y,Spin),Free);
    const FQuat Rotation=FQuat(Z,Turn)*FQuat(Y,-Along*RollDistance/FMath::Max(.081,Radius))*Flat;
    const P Place(Seat.X+Along*Trail,Seat.Y+Side*Push,Lerp(Seat.Z,Radius-Lift,Ground));
    // Off the studs, both wheels stand upright independently of camber or toe.
    return FTransform(Rotation,Place*100.);
}

inline void Hub(FMesh& Mesh,P Center)
{
    const double Radius=Center.Z;
    const P Side=Y*(Center.Y<0.?-1.:1.);
    Center-=Z*.026;
    const P Face=Center+Side*(Radius*.138);
    const double Rotor=Radius*.453;
    Mesh.Rod(Gun,Center-Side*Radius*.219,Face,Radius*.229,14);
    Mesh.Rod(Grey,Face-Side*.022,Face,Rotor,28);
    Mesh.Ring(Alloy,Face,Side,Rotor*.876,Rotor*.021,28,4);
    Mesh.Ring(Gun,Face,Side,Rotor*.539,Rotor*.037,24,4);
    Mesh.Rod(Gun,Face,Face+Side*.023,Rotor*.473,16);
    Mesh.Rod(Alloy,Face+Side*.023,Face+Side*.061,Rotor*.213,10);
    Mesh.Rod(Gun,Face+Side*.059,Face+Side*.064,Rotor*.139,10);
    for (int I=0;I<15;I++)
    {
        const P Radial=FQuat(Y,I*Tau/15.).RotateVector(Z);
        const P Slot=Face+Radial*(Rotor*.742);
        Mesh.Rod(Gun,Slot,Slot+Side*.004,Rotor*.041,5);
        if (I%3) continue;
        const P Stud=Face+Radial*(Rotor*.364);
        Mesh.Rod(Alloy,Stud+Side*.019,Stud+Side*.049,Rotor*.059,6);
    }
    const P Clamp=Face-X*(Rotor*.816);
    Mesh.Press(FFinish(244,76,31),Clamp,P(.31,.447,.877)*Rotor,.012,.467);
    Mesh.Bar(Alloy,Clamp+Side*Rotor*.232-Z*Rotor*.239,
        Clamp+Side*Rotor*.232+Z*Rotor*.239,.009,.013);
}
}
