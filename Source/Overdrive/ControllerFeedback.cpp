#include "UObject/WeakObjectPtr.h"
#include "Session.h"
#include "GameFramework/PlayerController.h"
#include "DriveLaunch.h"

namespace OD {
void FSession::ControllerFeedback() {
    if(!PC)return;
    const int Seat=Racers.IsEmpty()?-1:ControlSeat();
    const bool Active=!Bench&&OnPad&&Screen==EScreen::Drive&&Vibration&&Racers.IsValidIndex(Seat)&&
        !Racers[Seat].Foot.Active&&!Racers[Seat].Out&&!Racers[Seat].Done&&Relay.Racing(Seat);
    auto Set=[&](uint64& Handle,float Intensity,bool Heavy) {
        // A short, renewable envelope also expires on its own if gameplay
        // stops ticking during a transition or while the window is inactive.
        if(Intensity<.022f) {
            if(Handle)PC->PlayDynamicForceFeedback(0.f,0.f,Heavy,!Heavy,Heavy,!Heavy,EDynamicForceFeedbackAction::Stop,Handle);
            Handle=0;
        }else {
            Handle=PC->PlayDynamicForceFeedback(Intensity,.085f,Heavy,!Heavy,Heavy,!Heavy,EDynamicForceFeedbackAction::Start,Handle);
        }
    };
    if(!Active){
        if(MotorHeavy||MotorFine){Set(MotorHeavy,0,true);Set(MotorFine,0,false);}
        PadRumble=PadBuzz=LastFall=PadUpdate=0;
        return;
    }
    const auto& LocalCar=Racers[Seat];
    const auto& S=LocalCar.S;
    const float Land=S.Grounded?FMath::Clamp((-LastFall-3.f)*.063f,0.f,.84f):0.f;
    LastFall=float(S.Vel.Z);
    float Slip=0;
    for(const auto& W:S.Wheels)if(W.Contact)Slip=FMath::Max(Slip,FMath::Abs(W.Slip));
    const float Lock=S.Grounded?FMath::Clamp((Slip-.2f)*.45f+(FMath::Abs(S.Slip)-10)*.0055f,0.f,.27f):0;
    const float Tyres=Lock*FMath::Min(1.f,S.Speed*.17f);
    const float Gravel=S.Grounded?S.Roughness*FMath::Min(1.f,S.Speed*.12f):0;
    const float Charge=Count>0&&GridLaunch::Eligible(LocalCar.V,S)&&GridLaunch::Ready(S,LocalCar.V)?.14f:0.f;
    const float Impact=FMath::Clamp(Shake*.95f,0.f,1.f);
    const auto& P=LocalCar.Stint;
    const float Wrench=P.Phase==FStint::Working&&(FMath::Abs(P.Service-.218f)<.101f||FMath::Abs(P.Service-.715f)<.101f)?.21f:0.f;
    const float Low=FMath::Max3(Land,Impact,.24f*Gravel+.52f*Tyres+(S.Boosting?.14f:0.f));
    const float High=FMath::Max3(.61f*Impact,.74f*Gravel+Tyres,FMath::Max(Wrench,Charge));
    PadRumble=FMath::Max(Low,PadRumble-Delta*3.65f);
    PadBuzz=FMath::Max(High,PadBuzz-Delta*7.2f);
    PadUpdate-=Delta;
    if(PadUpdate<=0){
        PadUpdate=.018f;
        const float Strength=Vibration==1?.52f:1.f;
        // Keep hydraulic chatter distinct from the slower loss of drive.
        // Mix after the impact envelope so consecutive pulses stay distinct.
        auto Pulse=[this](float Loss,float Rate,float Peak){
            if(Loss<=.025f)return 0.f;
            const float Phase=FMath::Sin(SimTime*UE_TWO_PI*Rate);
            const float Depth=FMath::Clamp((Loss-.025f)*3.f,0.f,1.f);
            return Peak*FMath::Sqrt(Depth)*(.17f+.83f*FMath::Clamp(.47f+Phase,0.f,1.f));
        };
        const float Brake=Pulse(S.BrakeRelease,8.3f,.32f);
        const float Traction=Pulse(S.TorqueCut,4.7f,.23f);
        Set(MotorHeavy,FMath::Min(1.f,FMath::Max(PadRumble,Traction))*Strength,true);
        Set(MotorFine,FMath::Min(1.f,FMath::Max(PadBuzz,Brake))*Strength,false);
    }
}
}
