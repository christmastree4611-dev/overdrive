#pragma once
#include "IslandPrivate.h"

namespace OD::Aurora::Skyport
{
void Build(FCity& City);
#if !UE_BUILD_SHIPPING
void Audit(FIsland& World);
#endif
}
