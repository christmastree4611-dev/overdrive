#include "DashShared.h"
namespace OD {
namespace SpeedFuse {
constexpr float Warmup=8.f,Seconds=5.f;
struct FBand {
    int Now=43,Next=43;
    float Before=0;
    FBand(const FSession& G,const FRacer& R) {
        const auto& Road=G.Route;
        const bool Ramp=Road.Tag==TEXT("redline");
        const bool Pulse=Road.Tag==TEXT("surge");
        // Targets are posted in whole km/h. Even a kart must have a
        // reasonable chance on an open-class grid.
        const int Ceiling=FMath::Max(10,FMath::FloorToInt(R.V.TopSpeed*2.28f));
        const float Fraction=R.Distance/FMath::Max(Road.Length*G.TotalLaps,1.f);
        const int Zones=Ramp?6:Pulse?9:1;
        const int Zone=FMath::Clamp(FMath::FloorToInt(Fraction*Zones),0,Zones-1);
        auto Minimum=[&](int I){
            const int Values[9]={55,92,62,104,48,85,70,96,60};
            return FMath::Min(Ceiling,Ramp?60+26*I:Pulse?Values[I]:43);
        };
        Now=Minimum(Zone);
        Next=Minimum(FMath::Min(Zone+1,Zones-1));
        Before=FMath::Max(0.f,(Zone+1)*Road.Length*G.TotalLaps/Zones-R.Distance);
    }
};
}
void FSession::FuseTone(float Prior,float Now) {
    if(Now<=Prior)return;
    const int Beat=Prior>=3.5f?5:Prior>=2.f?3:2;
    if(Prior==0||int(Prior*Beat)!=int(Now*Beat))Tone(465.f+131.f*Now,.098f);
}
bool FSession::FuseStep(FRacer& R,float Dt) {
    using namespace SpeedFuse;
    if(Elapsed<Warmup)return false;
    const FBand Band(*this,R);
    const float Prior=R.Fuse;
    // Recovering may reposition a driver. The five-second fuse keeps running
    // until the car is back over the line, including during contact immunity.
    bool Slow=R.S.Speed*3.6f<Band.Now;
    R.Fuse=FMath::Clamp(Prior+Dt*(Slow?1.f:-1.25f),0.f,Seconds);
    if(&R==&Me())FuseTone(Prior,R.Fuse);
    if(Bench&&Slow&&Prior==0)UE_LOG(LogTemp,Display,TEXT("OD_FUSE seat=%d at=%.2f target=%d speed=%.1f"),int(&R-Racers.GetData()),Elapsed,Band.Now,R.S.Speed*3.6);
    if(R.Fuse<Seconds)return false;
    R.Out=true;R.Time=R.LastGate=Elapsed;
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_FUSE_OUT seat=%d at=%.3f target=%d"),int(&R-Racers.GetData()),Elapsed,Band.Now);
    FusePop(R);
    if(&R==&Me())WrapUp();
    else Notify(R.Name.ToUpper()+TEXT("    /    FUSE OUT"),1.4f);
    return true;
}
void FSession::FuseHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace SpeedFuse;
    using namespace Dash;
    FPage D(H,Canvas);
    const auto& R=Me();
    if(R.Out||R.Done)return;
    const FBand Band(*this,R);
    const bool Slow=R.S.Speed*3.6f<Band.Now;
    const bool ArmedNow=Elapsed>=Warmup;
    const bool Alert=ArmedNow&&Slow;
    auto Limit=[&](int Kmh){return Num(Opt.Units?FMath::CeilToInt(Kmh*.621371f):Kmh)+(Opt.Units?TEXT(" MPH"):TEXT(" KM/H"));};
    const float Y=Opt.Telemetry?420:141;
    const auto Colour=Alert?Hot:!ArmedNow?Lemon:Mint;
    D.Box(45,Y,337,91,Panel);D.Box(45,Y,6,91,Colour);
    D.Text(TEXT("MINIMUM"),64,Y+11,19,Ash);
    D.Text(Limit(Band.Now),365,Y+7,26,Colour,1);
    D.Bar(64,Y+46,301,6,1.f-R.Fuse/Seconds,Colour);
    if(!ArmedNow)D.Text(FString::Printf(TEXT("Arms in %.1f s"),Warmup-Elapsed),64,Y+60,19,Lemon);
    else if(Alert)D.Text(FString::Printf(TEXT("ACCELERATE     /     %.1f s LEFT"),Seconds-R.Fuse),64,Y+60,20,Hot,0,302);
    else if(Band.Now!=Band.Next)
        D.Text(FString::Printf(TEXT("NEXT    %s     /    %.0f m"),*Limit(Band.Next),Band.Before),64,Y+60,18,White,0,302);
    else D.Text(R.Fuse>0?TEXT("Fuse cooling"):TEXT("Above minimum"),64,Y+60,18,White);
    if(Alert&&R.Fuse>.75f) {
        const float X=D.W*.5f,T=D.Ht-211;
        const float Pulse=.7f+.3f*FMath::Sin(R.Fuse*R.Fuse*2.8f);
        D.Box(X-153,T,306,54,Dim(Ink,.85f));D.Box(X-153,T,5,54,Dim(Hot,Pulse));
        D.Text(TEXT("SPEED UP"),X-137,T+10,26,Hot);
        D.Text(FString::Printf(TEXT("%.1f s"),Seconds-R.Fuse),X+137,T+6,31,White,1);
    }
}
}
