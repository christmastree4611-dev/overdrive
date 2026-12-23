#pragma once
#include "DriveTow.h"
#include "VehicleArt.h"

namespace OD {
struct FHaulUnit
{
    FSpec V;
    FState S;
    uint8 Type=0, ArtType=0;
    int32 Driver=-1;
    float LostTime=0, Tension=0, Deployed=0;
    bool Moved=false;
    AActor* Actor=nullptr;
    FVehicleArt Art;
    FVector Display=FVector::ZeroVector;
    FQuat Orientation=FQuat::Identity;
    bool Trailer() const {return Type>0 && Type<=3;}
};
struct FTowScene
{
    FHaulUnit Assets[HaulCapacity];
    AActor* Markings=nullptr;
    TArray<uint8> Held;
    int32 Mode=-1;
    void Prepare(FSession& Game);
    void Park(FSession& Game,int32 Slot);
    void Couple(FSession& Game,int32 Slot);
    void Release(FSession& Game,int32 Driver);
    void Operate(FSession& Game,int32 Driver,float Dt);
    void Integrate(FSession& Game,int32 Slot,float Dt);
};
}

