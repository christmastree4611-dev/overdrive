#pragma once
#include "CoreMinimal.h"
namespace OD {
struct FSession;
struct FRacer;
struct FGeo;
// A sweep lives in vehicle space, with a short streak of the incoming
// momentum left in world space. It never affects contact or steering.
struct FTransformTrail {
    struct FWave {
        int Index=-1;
        float Age=0;
        FVector From=FVector::ZeroVector,To=FVector::ZeroVector;
        FColor Color;
        uint32 Model=0;
        bool Replay=false;
    };
    TArray<FWave> Waves;
    void Start(FSession& G,FRacer& R,int Previous);
    void Draw(FSession& G,FGeo& Flare,float Dt);
};
}
