#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Survey
{
double Contour(int Col,int Row);
bool Covers(double X,double Y);
double Bed(double X,double Y,FVector* N);
void Build(FCity& City);
struct FFrontage { float X,Y,U,V,Width,Depth; };
TConstArrayView<FFrontage> Buildings();
TConstArrayView<FVector2f> Trees();
double Level(double X,double Y);
}
