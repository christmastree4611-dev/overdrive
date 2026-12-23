#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Sakura
{
void Earthworks(FCity& City);
void Build(FCity& City);
void Animate(FIslandData& D,float Time,FVector ViewPos);
void Release(FIslandData& D);
void BuildCanopy(FCity& City,const TArray<FVector>& Road);
void BuildCourt(FCity& City);
void Gate(FCity& City,FVector P,FVector Forward,double HalfSpan);
void Lantern(FCity& City,FVector P,double Radius,bool Light);
}
