#pragma once
#include "CoreMinimal.h"

namespace OD::Aurora
{
struct FCity;
struct FPond;

// Centre is ground level. All positions and the outside radius use island metres.
TSharedPtr<FPond> MakePond(FCity& City,FVector Centre,double Radius=12.5);
void AnimatePond(const TSharedPtr<FPond>& Pond,float Time,FVector ViewPos);
}
