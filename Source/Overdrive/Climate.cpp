#include "Climate.h"
namespace OD {
namespace {
float Blend(double L,double H,double T){
    const float U=float(FMath::Clamp((T-L)/(H-L),0.,1.));
    return U*U*(3.f-2.f*U);
}
}
float FClimate::RainAt(int Forecast,int Weather,double At) {
    const float Start=Weather*.5f;
    if(!Forecast)return Start;
    float Passing=0;
    if(Forecast==1){
        const double T=FMath::Fmod(At,270.);
        Passing=.59f*(Blend(24,57,T)-Blend(96,123,T))+.35f*(Blend(145,161,T)-Blend(173,204,T));
    } else if(Forecast==2){
        const double T=FMath::Fmod(At,360.);
        Passing=.51f*Blend(9,36,T)+.49f*Blend(42,74,T)-.43f*Blend(130,164,T)-.57f*Blend(178,229,T);
    } else if(Forecast==3) {
        return Start*(1.f-Blend(18,114,At));
    } else {
        // Alternating long and short fronts for an endurance stint.
        const double T=FMath::Fmod(At,1230.);
        Passing=.49f*(Blend(90,135,T)-Blend(309,365,T))+.47f*(Blend(181,218,T)-Blend(250,281,T))
             +.68f*(Blend(610,683,T)-Blend(847,916,T))+.32f*(Blend(933,981,T)-Blend(1012,1050,T));
    }
    return FMath::Clamp(FMath::Lerp(Start,Passing,Blend(0,32,At)),0.f,1.f);
}
void FClimate::Advance(float Dt,int Cycle,int Forecast,int Weather) {
    Age+=Dt;
    if(Cycle){
        Hour+=Dt*(.4/Minutes[Cycle]);
        if(Hour>=24.)Hour-=24.;
    }
    if(Forecast){
        Rain=RainAt(Forecast,Weather,Age);
        const float Target=Saturation(Rain);
        const float Sun=FMath::Clamp(float(6.-FMath::Abs(Hour-12.))*.22f,0.f,1.f);
        const float Rate=Target>Water?.155f:.014f+.012f*Sun;
        Water+=(Target-Water)*FMath::Min(1.f,Dt*Rate);
        if(FMath::Abs(Target-Water)<.0003f)Water=Target;
    }
}
FClimateFrame FClimate::Frame() const {
    return {float(Age),uint16(FMath::RoundToInt(Hour*(65536./24.))),
        uint8(FMath::RoundToInt(Rain*255)),uint8(FMath::RoundToInt(Water*255))};
}
void FClimate::Restore(const FClimateFrame& A,const FClimateFrame& B,float U) {
    int32 Diff=int(B.Solar)-int(A.Solar);
    if(Diff>32768)Diff-=65536;
    if(Diff< -32768)Diff+=65536;
    // Do not swing through several hours of lighting in a single frame when
    // someone pressed the preset hotkey while recording.
    if(FMath::Abs(Diff)>512||FMath::Abs(A.Clock-B.Clock)>2)U=U<.5f?0.f:1.f;
    Age=FMath::Lerp(A.Clock,B.Clock,U);
    Hour=FMath::Fmod(65536.+double(A.Solar)+double(U)*Diff,65536.)*(24./65536.);
    Rain=FMath::Lerp(float(A.Rain),float(B.Rain),U)/255.f;
    Water=FMath::Lerp(float(A.Water),float(B.Water),U)/255.f;
}
float FClimate::StormAge(bool Sound) const {
    if(Rain<.78f)return 60.f;
    const double T=FMath::Fmod(Age,47.);
    static constexpr double Hits[]={5.10,12.74,24.39,29.51,40.23};
    static constexpr double Delays[]={1.42,2.57,1.03,2.88,1.73};
    for(int I=UE_ARRAY_COUNT(Hits)-1;I>=0;--I) {
        const double Relative=T-Hits[I]-(Sound?Delays[I]:0.);
        if(Relative>=0)return float(Relative);
    }
    return 60.f;
}
bool FClimate::Strike() const {
    const float T=StormAge(false);
    return T<.082f||(T>.165f&&T<.216f);
}
FString FClimate::Time() const {
    const int MinutesToday=int(Hour*60.)%1440;
    return FString::Printf(TEXT("%02d:%02d"),MinutesToday/60,MinutesToday%60);
}
FString FClimate::Outlook(int Forecast,int Weather) const {
    const float Next=RainAt(Forecast,Weather,Age+42.);
    if(Next>.78f&&Next>Rain+.17f)return TEXT("STORM APPROACHING");
    if(Next>.16f&&Rain<.08f)return TEXT("RAIN APPROACHING");
    if(Rain>.17f&&Next<.04f)return TEXT("CLEARING");
    if(Rain>.78f)return TEXT("THUNDERSTORM");
    if(Rain>.02f)return TEXT("RAIN");
    if(Water>.12f)return TEXT("DRYING");
    return TEXT("CLEAR");
}
void FDaylight::Evaluate(const FClimate& Air) {
    const double T=Air.Hour;
    const float H=float(12.-FMath::Abs(T-12.));
    Night=1.f-Blend(4.48,6.57,H);
    Gold=Blend(4.82,6.8,H)*(1.f-Blend(7.12,8.99,H));
    Darkness=FMath::Clamp(Night+.65f*Gold,0.f,1.f);
    const float Weather=Air.Clouds();
    const float Warmth=Gold*(1.f-.62f*Weather);
    const auto Palette=[&](FLinearColor Day,FLinearColor Overcast,FLinearColor Dusk,FLinearColor Dark){
        return FMath::Lerp(FMath::Lerp(FMath::Lerp(Day,Overcast,Weather),Dusk,Warmth),Dark,Night);
    };
    Haze=.0145f+FMath::Min(Air.Rain,.5f)*.081f+FMath::Max(Air.Rain-.5f,0.f)*.05f;
    Horizon=Palette({.63,.81,1},{.31,.389,.487},{1,.42,.26},{.014,.028,.063});
    Zenith=Palette({.026,.244,.66},{.11,.165,.24},{.072,.091,.26},{.003,.004,.019});
    SunTint=Palette({1,.89,.77},{.8,.89,1},{1,.48,.24},{.43,.56,1});
    Fill=1.24f-.19f*Gold+1.13f*Night;
    const double Arc=(T-6.)*UE_DOUBLE_PI/12.;
    const double Height=52.*FMath::Sin(Arc);
    const double Azimuth=35.-(T-17.)*15.-32.*FMath::Sin(Arc*2.);
    // Follow the moon when the sun falls below the horizon.
    Direction=FRotator(FMath::Max(.2,FMath::Abs(Height)),Azimuth+(Height<0.?180.:0.),0).Vector();
    const float Level=FMath::Lerp(5.9f-.5f*Gold,1.43f,Night);
    Sunlight=Level*(1.f-.54f*Weather)*Blend(.03,7.4,FMath::Abs(Height));
}
}
