#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::London
{
double Level(double X,double Y);
double Bed(double X,double Y,FVector* Normal);
const TCHAR* District(double X,double Y);
void Build(FCity& City);
void Landmarks(FCity& City);
}
