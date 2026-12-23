#pragma once
#include "CoreMinimal.h"
namespace OD {
struct FSession;
struct FRacer;
struct FDriftReadout {
    uint16 Chain=0,Best=0;
    uint8 Level=1,Window=0,Clips=0;
    int8 Degrees=0;
};
struct FDriftRun {
    static constexpr float LinkSeconds=1.62f;
    float HighWater=0,Chain=0,Best=0,Metres=0,Window=0,Angle=0,SlideTime=0;
    float SideMetres=0,LastHit=0,BannerTime=0,Lost=0,BrakeTime=0,Cooldown=0,Turn=0;
    int Direction=0,Switches=0,Level=1,Clips=0,Banner=0;
    void Step(FSession& Game,FRacer& R,float Dt);
    void Gate(FSession& Game,FRacer& R,bool Finish);
    void Pilot(FSession& Game,FRacer& R,int Index,float Dt);
    void Bank(FRacer& R,bool LostChain=false);
    FDriftReadout Read()const;
    void Restore(const FDriftReadout& Cue);
};
}
