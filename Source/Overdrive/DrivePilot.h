#pragma once
#include "CoreMinimal.h"

namespace OD
{
#if !UE_BUILD_SHIPPING
struct FSession;
void CheckGrid(FSession& Game,const TCHAR* CommandLine,const FString& ForcedVehicle);
#endif
// Stable across restarts, pit exits and spectator changes.
enum class EDriverStyle : uint8 { Balanced, Attacker, Defender, Sprinter, Precision };
inline EDriverStyle DriverStyle(int32 Index)
{
    return EDriverStyle(FMath::Max(Index,0)%5);
}
// Short-lived controller memory. Rebuilt after resets and vehicle changes.
struct FPilotState
{
    int32 Road=-1, Node=0;
    float Lane=0, PassLane=0, PassTime=0, Reverse=0, Recovery=0;
    float PlanTime=0, SpeedLimit=500, ApexOffset=0, FollowingSpeed=500;
    float Lost=0, AvoidTime=0, AvoidLane=0, AvoidSpeed=500;
    int32 TrapTile=-1;
    float TrapSpeed=500, ShoreSpeed=500, Crossing=0;
    bool Boost=false, HasBeam=false, MixedSurface=false;
    float ApproachThrottle=.28f;
    EDriverStyle Style=EDriverStyle::Balanced;
    bool Ready=false, Circuit=false, Rolling=false;
    float TurnSide=0, TurnAhead=500;
    float DefendTime=0, DefendLane=0, DefendCooldown=0;
};
}
