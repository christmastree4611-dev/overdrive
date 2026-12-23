#pragma once

#include "VehicleGeometry.h"

namespace OD::Coachwork {
// Sample the actual moulded front glass while its designer's surface function
// is available. Coordinates (u,v) run up the pane and across the car.
struct FWindscreen
{
    P Grid[3][5]{};
    P Up=Z,Normal=X;
    double Width=0.,Height=0.;
    template <typename FPoint>
    void Capture(FPoint Point)
    {
        for (int I=0;I<3;I++) for (int J=0;J<5;J++) Grid[I][J]=Point(.5*I,.25*J);
        Width=(Grid[0][4]-Grid[0][0]).Size();
        Up=Grid[2][2]-Grid[0][2];
        Height=Up.Size();
        Up.Normalize();
        Normal=(Y^Up).GetSafeNormal();
    }
    bool Valid() const {return Width>.5&&Height>.2&&Normal.X>.09;}
    P Sample(double U,double V) const
    {
        U=2.*Sat(U); V=4.*Sat(V);
        const int I=FMath::Min(1,int(U)),J=FMath::Min(3,int(V));
        return FMath::Lerp(
            FMath::Lerp(Grid[I][J],Grid[I][J+1],V-J),
            FMath::Lerp(Grid[I+1][J],Grid[I+1][J+1],V-J),U-I);
    }
};
}
