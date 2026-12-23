#pragma once
#include "DriveTypes.h"

namespace OD {
struct FRacer;
// On an active call the driver still owns the car until reaching the
// marked approach. Through the narrow pit lane, the crew guides the car.
struct FStint {
    enum : uint8 {Track,Entering,Working,Leaving};
    enum : uint8 {Medium,Soft,Hard,Wet,Auto};
    int32 DecisionLap=0;
    uint8 Phase=Track,Stops=0,Request=0,Choice=Auto,Set=Auto,Slot=0;
    float Work=0,Duration=0,Service=0,Release=0,LimitPeak=0,EntryTime=0;
    bool InLane() const {return Phase!=Track;}
    bool Called() const {return Request>0||InLane();}
    static const TCHAR* Name(int Code) {
        static const TCHAR* Values[]={TEXT("Medium"),TEXT("Soft"),TEXT("Hard"),TEXT("Wet"),TEXT("Auto")};
        return Values[FMath::Clamp(Code,0,4)];
    }
};
struct FStintFrame {
    uint8 Temp[4]{},Loss[4]{},State=0,Stops=0,Service=0,Plan=0;
    void Capture(const FRacer& R);
    void Apply(FRacer& R,int Seat,bool Local=false) const;
    bool Valid()const {return (Plan&7)<=4&&Stops<=30;}
};
static_assert(sizeof(FStintFrame)==12);
}
