#pragma once
#include "CoreMinimal.h"

namespace OD {
struct FSession;
struct FLapTimes {
    float Time=0,Section[3]{};
    int Tyre=-1;
    uint8 Improved=0;
    bool Clean=true;
};
struct FLapBook {
    // Equally spaced distance samples, with bins aligned to the sector beams.
    TArray<float> Plot,Reference;
    TArray<FLapTimes> History;
    FLapTimes Best,Current;
    FString Key,File;
    int Cells=0,Next=1,Sector=0,Scroll=0;
    float Last=0,Stamp=0,Delta=0,Change=0,At=0,Recent=0;
    float Purple[3]{};
    bool Ready=false,Personal=false,Show=false,Report=false,Dirty=false;
    void Begin(int Compound);
    void Advance(float U,float T);
    void Read();
    bool Write()const;
};
}
