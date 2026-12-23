#pragma once
#include "DriveTypes.h"

namespace OD
{
// Distances follow the sampled 3D centre lines. On and Off are measured
// from the GP stripe. Pit and box distances start from Entry instead.
struct FStarling
{
    static constexpr int32 Access=118,GP=119,PitLane=120,Count=16;
    static constexpr double Length=4698.315610995434,On=Length-770.,Off=Length-180.;
    static constexpr double PitLength=606.5019776898595,LimitOn=156.25098884492985,LimitOff=PitLength-LimitOn;
    static constexpr double SpeedLimit=80./3.6;
    static constexpr double GradeZ=22.,MainY=-4010.,FastY=MainY+46.,ServiceY=FastY+8.;
    static constexpr double EntryX=4010.,ExitX=4600.,StripeX=4780.;
    static FVector Entry() { return FVector(EntryX,MainY,GradeZ); }
    static FVector Exit() { return FVector(ExitX,MainY,GradeZ); }
    static FVector Box(int32 Slot) { return FVector(4207.5+13.*Slot,ServiceY,GradeZ); }
    static constexpr double BoxArc(int32 Slot) { return LimitOn+49.5+13.*Slot; }
    static FVector PitAt(double Arc);
};
}
