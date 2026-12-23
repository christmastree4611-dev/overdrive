#pragma once
#include "CoreMinimal.h"

namespace OD {
// The road and the air are independent. Tape and wire share this fixed-size
// sample, so replays also capture manual weather changes and standing water.
struct FClimateFrame {
    float Clock=0;
    uint16 Solar=0;
    uint8 Rain=0,Water=0;
    bool Valid() const {return Clock>=0 && Clock<1.e7f;}
};
static_assert(sizeof(FClimateFrame)==8);

struct FClimate {
    double Hour=9.2,Age=0;
    float Rain=0,Water=0;
    static constexpr double Preset[]={9.2,17.,0.,7.};
    static constexpr int Minutes[]={0,60,24,8,3};
    static float Saturation(float Rainfall) {
        return Rainfall<=.5f?Rainfall*1.62f:.81f+(Rainfall-.5f)*.38f;
    }
    void SetTime(int Light){Hour=Preset[FMath::Clamp(Light,0,3)];}
    void SetRain(int Weather){Age=0;Rain=.5f*Weather;Water=Saturation(Rain);}
    float Clouds() const {return Saturation(Rain);}
    bool Lamps() const {return Hour<7.65||Hour>=16.35||Rain>.12f;}
    static float RainAt(int Forecast,int Weather,double At);
    void Advance(float Delta,int Cycle,int Forecast,int Weather);
    FClimateFrame Frame() const;
    void Restore(const FClimateFrame& A,const FClimateFrame& B,float U);
    // Light and thunder use the same irregular timeline. The audio reaches
    // the car later, with shorter delays for nearby strikes.
    float StormAge(bool Sound) const;
    bool Strike() const;
    FString Time() const;
    FString Outlook(int Forecast,int Weather) const;
};
struct FDaylight {
    FLinearColor Horizon,Zenith,SunTint;
    FVector Direction;
    float Haze=0,Night=0,Gold=0,Darkness=0,Sunlight=0,Fill=0;
    void Evaluate(const FClimate& Air);
};
}
