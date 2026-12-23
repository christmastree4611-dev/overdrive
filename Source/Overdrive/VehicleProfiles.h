#pragma once

#include "CoreMinimal.h"

namespace OD::Fleet {
// The optional "shape" object in Fleet.json describes a sculpted car shell.
// The four glass positions use signed fractions of half length, rear to nose.
// Body heights and cross-sections are fractions of height and half width.
struct FProfile
{
    FString Family, Lamps, Detail;
    double GlassRear=-.73, RoofRear=-.466, RoofFront=.128, GlassFront=.408;
    double Floor=.147, Waist=.619, Tail=.592, Nose=.449, Cabin=.723, Flare=.056, Bow=.093;
    int32 Doors=2, Wing=0, Number=0, Spokes=6;
    FColor Accent=FColor::White;
    bool Has(const TCHAR* Label) const { return Family==Label || Detail==Label; }
    bool Lamp(const TCHAR* Label) const { return Lamps==Label; }
};
const FProfile* FindShape(const FString& Body);
}
