#pragma once
#include "Course.h"
namespace OD {
struct FSession;
struct FRacer;
class FArenaMesh;
struct FArenaFrame {
    float X=0,Y=0,Z=0,VX=0,VY=0,VZ=0,Pause=0;
    uint8 Goals[2]={0,0};
    uint8 End=0,Possession=255;
};
struct FArena {
    EMode Mode=EMode::Sumo;
    FVector Origin=FVector::ZeroVector;
    FVector Ball=FVector::ZeroVector,Velocity=FVector::ZeroVector;
    FQuat Spin=FQuat::Identity;
    float Duration=90,Clock=0,Pause=0,Ring=55;
    int32 Goals[2]={0,0};
    int32 LastTouch=-1,FocusDriver=-1;
    float Turn[16]={},Cooldown[16]={},Hold[16]={},CrownCharge=0;
    TSharedPtr<FArenaMesh> View;
    void Start(FSession& Game);
    void SetupVisuals(FSession& Game);
    void Render(FSession& Game,float Dt);
    void Clear();
    void Place(FSession& Game,FRacer& R,bool Grid);
    void Drive(FSession& Game,int32 Index,float Dt);
    void Bump(FSession& Game,FRacer& A,FRacer& B,FVector N,double Speed,double Ratio);
    void Advance(FSession& Game,float Dt);
    void PlayBall(FSession& Game,float Dt);
    void Finish(FSession& Game);
    bool Floor(const FVector& Start,const FVector& Down,float Reach,FGround& Out) const;
    FVector Crown() const;
    FVector Objective(const FSession& Game) const;
    float Score(const FRacer& R) const;
    int32 PlaceOf(const FSession& Game,const FRacer& R) const;
    const TCHAR* Hint() const;
    void Save(FArenaFrame& Frame,bool Finished) const;
    void Receive(const FArenaFrame& Frame,FSession& Game);
    void Kickoff(FSession& Game);
};
}
