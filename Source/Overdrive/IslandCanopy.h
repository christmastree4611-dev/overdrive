#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Canopy
{
void Pine(FCity& City,FVector P,double H,double Tint);
void Oak(FCity& City,FVector P,double H,FColor Hue,double Phase,bool Fork);
void Build(FCity& City);
}
