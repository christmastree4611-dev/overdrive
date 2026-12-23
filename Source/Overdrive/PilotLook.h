#pragma once

#include "CoreMinimal.h"

namespace OD {
// Transparent fields select the current vehicle's paint and a neutral smoke lens.
// A profile may set either field before constructing its driver's FVehicleArt.
struct FPilotLook
{
    FColor Suit=FColor::Transparent,Visor=FColor::Transparent;
    FPilotLook Resolve(FColor Paint) const
    {
        return {Suit.A?Suit:Paint,Visor.A?Visor:FColor(32,54,77)};
    }
    bool operator==(const FPilotLook& Other) const {return Suit==Other.Suit&&Visor==Other.Visor;}
};

namespace Coachwork {struct FMesh;struct FFinish;}
namespace RacingSuit {
void HelmetShell(Coachwork::FMesh& Mesh,Coachwork::FFinish Paint,FColor Visor,
    FVector Hub,double Size,bool Detailed);
}
}
