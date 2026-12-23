#pragma once
#include "IslandStarling.h"

namespace OD
{
// Both circuits maintain identical stall, merge and speed-limit
// distances. Belvedere uses a translated paddock and its own circuit.
struct FBelvedere
{
    static constexpr int32 Access=123,GP=124,PitLane=125,Count=FStarling::Count;
    static constexpr double Length=6933.030823735864,On=Length-770.,Off=Length-180.;
    static constexpr double PitLength=FStarling::PitLength,LimitOn=FStarling::LimitOn,LimitOff=FStarling::LimitOff;
    static constexpr double SpeedLimit=FStarling::SpeedLimit;
    static constexpr double GradeZ=32.,MainY=980.,FastY=MainY+46.,ServiceY=FastY+8.;
    static constexpr double EntryX=6140.,ExitX=6730.,StripeX=6910.;
    static FVector Shift() { return FVector(EntryX-FStarling::EntryX,MainY-FStarling::MainY,GradeZ-FStarling::GradeZ); }
    static FVector Entry() { return FStarling::Entry()+Shift(); }
    static FVector Exit() { return FStarling::Exit()+Shift(); }
    static FVector Box(int32 Slot) { return FStarling::Box(Slot)+Shift(); }
    static constexpr double BoxArc(int32 Slot) { return FStarling::BoxArc(Slot); }
    static FVector PitAt(double Arc) { return FStarling::PitAt(Arc)+Shift(); }
};
}
