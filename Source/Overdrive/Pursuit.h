#pragma once
#include "CoreMinimal.h"

class UCanvas;
class AODHUD;
namespace OD {
struct FSession;
struct FControls;
struct FArenaFrame;
struct FPursuit {
    bool Active=false,Caught=false;
    int Target=-1,Nearest=-1;
    bool PlayerPatrol=false;
    float Channel=0,Heat=0,Stun=0,Jammer=0,Pulse=0,Escape=0,Cool=0,NearestGap=1000,Peak=0;
    void Begin(FSession& G);
    void Drive(FSession& G,int Seat,FControls& Controls,bool AI,float Dt);
    void Advance(FSession& G,float Dt);
    void Finish(FSession& G,bool Stop);
    void Save(FArenaFrame& F) const;
    void Receive(FSession& G,const FArenaFrame& F,int Slot);
    void HUD(FSession& G,AODHUD& H,UCanvas* Canvas) const;
    FVector Aim(const FSession& G) const;
    FString Outcome(int Seat) const;
    bool Won(int Seat) const {return (Seat!=Target)==Caught;}
    int Opponent(const FSession& G,int Seat) const;
};
}
