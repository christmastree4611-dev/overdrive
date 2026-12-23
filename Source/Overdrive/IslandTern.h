#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Tern
{
constexpr int32 First=115;
constexpr double Ground=10.46,TrackZ=10.63;
void Earthworks(FCity& City);
void Bowl(FCity& City);
float ReadBowl(FGround& Hit);
void Paddock(FCity& City);
void Build(FCity& City);
}
