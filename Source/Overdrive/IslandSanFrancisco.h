#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::SF
{
// Cartesian, measured in metres. City lots and road profiles share this
// interpolation so a Victorian on a grade can place each footing separately.
double Level(double X,double Y);
double Bed(double X,double Y,FVector* Normal);
const TCHAR* District(double X,double Y);
void Build(FCity& City);
using FLine=TArray<FVector>;
FLine GoldenGate(FCity& City);
FLine EastBay(FCity& City);
FLine Marin(FCity& City);
FLine PacificLink(FCity& City);
void Register(FCity& City,const FLine& Path,float Width);
void StreetLamp(FCity& City,FVector Base,FVector Out,FColor Hue);
void Sign(FCity& City,FVector P,FVector Front,const TCHAR* Name);
}
