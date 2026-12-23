#pragma once
#include "DriveTypes.h"

class AODHUD;
class UCanvas;

namespace OD {
constexpr int32 HaulCapacity=5;

// The wire and replay representation is independent of render components.
// Angles are signed half-turns, velocities cm/s and ride heights 2 mm steps.
struct FHaulPose
{
    float X=0,Y=0,Z=0;
    int16 Pitch=0,Yaw=0,Roll=0,VX=0,VY=0,VZ=0;
    uint16 Spin=0;
    int8 Ride[4]={};
    uint8 Gear=255, Type=0; // Empty, box, platform, tanker, two recovery cars.
    int8 Driver=-1;
    uint8 Tension=0,Deployed=0,Flags=0;
};
struct FHaulFrame
{
    FHaulPose Unit[HaulCapacity];
};
static_assert(sizeof(FHaulPose)==36 && sizeof(FHaulFrame)==180);

struct FTowScene;
struct FTowWorld
{
    TSharedPtr<FTowScene> Scene;

    static FVector Yard() {return FVector(4150,2938,14.03);}
    static FVector Approach(bool Recovery=false) {return FVector(4146,Recovery?2949:2927,14.17);}
    static bool Tractor(const FSpec& V)
    {
        return V.Body==TEXT("tractor6") || V.Body==TEXT("semi") || V.Id==TEXT("hammer");
    }
    void Build(FSession& Game);
    void Clear(FSession& Game);
    void Respawn(FSession& Game,int32 Index);
    void Step(FSession& Game,float Dt);
    void Render(FSession& Game,float Dt);
    void Draw(FSession& Game,AODHUD& HUD,UCanvas* Canvas) const;
    bool Coupled(int32 Driver) const;
    FHaulFrame Capture() const;
    void Apply(const FHaulFrame& Frame,int32 LocalSlot=0);
};
}

