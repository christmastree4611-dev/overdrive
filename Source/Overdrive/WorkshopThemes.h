#pragma once
#include "CoreMinimal.h"
namespace OD::Creation {
inline constexpr const TCHAR* Roadsets[]={TEXT("Stunt"),TEXT("Asphalt"),TEXT("Rally"),TEXT("Winter"),TEXT("Dunes"),TEXT("Mixed"),TEXT("Ice racing")};
inline constexpr const TCHAR* Places[]={TEXT("Skyline"),TEXT("Strait"),TEXT("Outback"),TEXT("Sunset Mile"),TEXT("Airport"),TEXT("Snowcap")};
inline const FVector Anchors[]={{-1730,-320,295},{-1860,-1560,163},{-1520,1630,348},{-2200,-645,204},{-2300,-40,151},{-2320,-3000,567}};
inline constexpr int Accent[][2]={{0,4},{3,6},{2,3},{4,5},{1,7},{6,7}};
}
