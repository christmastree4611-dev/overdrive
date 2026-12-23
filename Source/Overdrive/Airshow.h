#pragma once
#include "Course.h"
namespace OD::Airshow {
constexpr float Tolerance=18.f;
constexpr float Centre=.57f;
// Judge relative to the gate, so a climbing approach keeps its own horizon.
inline float Bank(const FState& S,const FGate& G) {
    const FVector Wing=S.Rot.GetRightVector();
    return float(FMath::RadiansToDegrees(FMath::Atan2(-(Wing|G.Z()),Wing|G.Y())));
}
inline float Error(const FState& S,const FGate& G) {
    return FMath::UnwindDegrees(G.BankTarget-Bank(S,G));
}
inline FString Task(const FGate& G) {
    int Target=FMath::RoundToInt(FMath::Abs(G.BankTarget));
    if(Target==0)return TEXT("LEVEL WINGS");
    if(Target==180)return TEXT("INVERTED");
    return FString(G.BankTarget<0?TEXT("LEFT   "):TEXT("RIGHT   "))+FString::FromInt(Target)+TEXT(" deg");
}
// A held roll key asks for a bank. A deliberate roll against the marker
// leaves the controls entirely with the pilot.
inline bool RequestBank(FControls& Input,const FState& S,const FGate& G) {
    const float Key=Input.Roll;
    const bool Invert=FMath::Abs(G.BankTarget)>170.f;
    if(FMath::Abs(Key)>.05f&&!Invert&&Key*G.BankTarget<=0.f)return false;
    const bool Active=FMath::Abs(Key)>.05f;
    const float Current=Bank(S,G);
    float Need=FMath::UnwindDegrees((Active?G.BankTarget:0.f)-Current);
    if(Invert&&Active&&FMath::Abs(Need)>165)Need=FMath::Sign(Key)*FMath::Abs(Need);
    const float Rate=FMath::RadiansToDegrees(-float(S.Omega|S.Rot.GetForwardVector()));
    Input.HoldRoll=true;
    Input.Roll=FMath::Clamp((Need-.067f*Rate)*.021f,-1.f,1.f);
    return true;
}
inline void Guide(FControls& Input,const FState& S,const FSpec& V,const FCourse& Course,
                  int32 Gate,const FVector& Target,float AutoSpeed) {
    const auto& G=Course.Gates[Gate];
    if(G.HasBank()&&!RequestBank(Input,S,G))return;
    const FVector A=(G.P-Course.Gates[Gate-1].P).GetSafeNormal();
    const FVector Exit=Gate+1<Course.Gates.Num()?(Course.Gates[Gate+1].P-G.P).GetSafeNormal():A;
    const FVector F=S.Rot.GetForwardVector(), U=S.Rot.GetUpVector();
    const FVector Side=(FVector::UpVector^F).GetSafeNormal(), Up=F^Side;
    const float Range=FMath::Max(24.f,S.Speed*.68f);
    const FVector To=Target-S.Pos;
    const float Left=FMath::Max(0.f,float(To|A));
    const FVector Aim=To-Left*A+FMath::Min(Left,Range)*A+FMath::Max(0.f,Range-Left)*Exit;
    const FVector Point=Aim.GetSafeNormal();
    const float Sin=float(U|Side), Cos=float(U|Up);
    const float Agility=V.FlightAgility();
    const float Authority=.61f*Agility/(1.f+S.Speed*.0045f);
    const float Yaw=3.3f*float(Point|Side)-.19f*float(S.Omega|Up);
    const float Pitch=3.3f*float(Point|Up)+.19f*float(S.Omega|Side)+.032f*(1.f-Cos);
    // The AI can bank into the turn until it needs to acquire the marker.
    // Player roll gestures always take effect immediately.
    if(AutoSpeed>0 && (!G.HasBank() || Left>(.74f+FMath::Abs(Error(S,G))*.007f)*FMath::Max(S.Speed,AutoSpeed))) {
        const float Want=FMath::Clamp(Yaw*.85f,-.71f,.71f);
        Input.HoldRoll=true;
        Input.Roll=FMath::Clamp((Want-FMath::Atan2(Sin,Cos))*1.6f,-1.f,1.f);
    }
    // Near knife-edge the elevator turns the aircraft. Resolve the desired
    // rates across both axes and respect the rudder available after banking.
    float Elevator=FMath::Abs(Cos)>.23f?Pitch/Cos:Sin*Yaw+Cos*Pitch;
    const float Rudder=FMath::Clamp(Yaw-Elevator*Sin,Authority*(Sin-1),Authority*(Sin+1));
    Elevator=Sin*(Yaw-Rudder)+Cos*Pitch;
    if(FMath::Abs(Input.Pitch)<.04f)Input.Pitch=FMath::Clamp((Elevator+.99f*float(F.Z))/Agility,-1.f,1.f);
    if(FMath::Abs(Input.Turn)<.04f)Input.Turn=FMath::Clamp(Rudder/Authority-Sin,-1.f,1.f);
}
inline void Assist(FControls& Input,const FState& S,const FSpec& V,const FCourse& Course,int32 Gate) {
    if (Gate>0 && Course.Gates.IsValidIndex(Gate)) Guide(Input,S,V,Course,Gate,Course.Gates[Gate].P,0.f);
}
}
