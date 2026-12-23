#pragma once
#include "DriveTypes.h"
namespace OD {
// Visual inputs are separated from the owner's full precision balance state.
struct FRiderFrame {
    uint8 Charge=0,Effort=0,Pedal=255,Manual=0;
    void Capture(const FState& S) {
        auto Byte=[](float T){return uint8(FMath::RoundToInt(FMath::Clamp(T,0.f,1.f)*255));};
        Charge=Byte(S.HopCharge);Effort=Byte(S.Sprint);
        Pedal=Byte(S.PedalTime);Manual=Byte(S.ManualTime);
    }
    void Apply(FState& S,const FRiderFrame& Next,float U)const {
        auto Mix=[U](float A,float B){return (A+(B-A)*U)/255.f;};
        S.HopCharge=Mix(Charge,Next.Charge);S.Sprint=Mix(Effort,Next.Effort);
        S.ManualTime=Mix(Manual,Next.Manual);
        // When the crank starts a fresh stroke the timer jumps back to zero.
        S.PedalTime=Next.Pedal<Pedal?(U<.5f?Pedal:Next.Pedal)/255.f:Mix(Pedal,Next.Pedal);
    }
};
static_assert(sizeof(FRiderFrame)==4);
}
