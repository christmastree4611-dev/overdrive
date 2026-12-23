#include "DashShared.h"
namespace OD {
namespace {
const TCHAR* SpeedKey(int Direction){return Direction>0?TEXT("Crosswind_3km_East"):TEXT("Crosswind_3km_West");}
}
void FSession::SectorReset(FRacer& R) {
    R.Sector=FSpeedSector();
    R.SectorAt=-100;
    if(&Me()!=&R)return;
    R.Sector.BestEast=Records.FindRef(SpeedKey(1));
    R.Sector.BestWest=Records.FindRef(SpeedKey(-1));
    if(!Headless)Island.ShowSector(R.Sector);
}
void FSession::SectorStep(FRacer& R,float Dt) {
    auto& M=R.Sector;
    if(R.Foot.Active||R.V.Air()||R.V.Sea()||R.V.Kind==EKind::Hover) { M.Cancel();return; }
    const int Before=M.Serial;
    const bool WasActive=M.Active,User=&R==&Me();
    M.Measure(R.S.Pos,R.S.Grounded,Dt);
    if(User&&!WasActive&&M.Active)Tone(790,.16f);
    if(Before==M.Serial){
        if(WasActive&&!M.Active&&SectorRace()&&(!Online||Hosting)) {
            Respawn(R);
            if(User)Notify(TEXT("Section lost    /    Stay on the tarmac"));
        }
        return;
    }
    if(SectorRace()&&(!Online||Hosting))R.Award=M.Average;
    R.SectorAt=Total;
    if(User) {
        const auto Key=SpeedKey(M.Direction);
        const bool Improved=Records.FindRef(Key)<M.Average;
        if(Improved&&!Online&&!Bench) {
            Records.Add(Key,M.Average);
            WriteProfile();
        }
        if(!Headless)Island.ShowSector(M);
        Tone(Improved?1420:940,.24f);
    }
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_SECTOR side=%d race=%d pos=%.2f average=%.3f exit=%.3f seconds=%.4f distance=%.2f score=%.3f"),
        M.Direction,SectorRace(),R.S.Pos.X,M.Average,M.ExitSpeed,M.Seconds,M.Progress,R.Award);
}
void FSession::SectorHUD(AODHUD& H,UCanvas* Canvas,const FRacer& R) const {
    using namespace Dash;
    if(R.V.Air()||R.V.Sea()||R.V.Kind==EKind::Hover||R.Foot.Active)return;
    const auto& M=R.Sector;
    const auto P=R.S.Pos;
    const bool Shown=(!M.Active&&M.Serial>0&&Total-R.SectorAt<7.f&&M.Direction);
    const int Dir=M.Active||Shown?M.Direction:R.S.Rot.GetForwardVector().X>0?1:-1;
    const double Distance=Dir>0?M.West-P.X:P.X-M.East;
    if(!M.Active&&!Shown&&(!SectorRace()&&(Distance<0||Distance>730||FMath::Abs(P.Y-M.CenterY)>16.||
        FMath::Abs(P.Z-M.Deck(P.X))>3.||FMath::Abs(R.S.Rot.GetForwardVector().X)<.72)))return;
    FPage D(H,Canvas);
    const float X=45,Y=Opt.Telemetry?418.f:Race?150.f:115.f;
    auto Speed=[&](float V) {return FString::Printf(TEXT("%.1f %s"),V*(Opt.Units?.621371f:1.f),Opt.Units?TEXT("MPH"):TEXT("KM/H"));};
    const float Best=Dir>0?M.BestEast:M.BestWest;
    const auto Accent=Shown||M.Active?Mint:Lemon;
    D.Box(X,Y,373,111,Panel);D.Box(X,Y,5,111,Accent);
    D.Text(Dir>0?TEXT("EASTBOUND    /    3 KM"):TEXT("WESTBOUND    /    3 KM"),X+18,Y+9,17,Accent);
    D.Text(Shown?TEXT("COMPLETE"):M.Active?Time(M.Seconds):TEXT("APPROACH"),X+355,Y+9,17,White,1);
    D.Text(Shown||M.Active?TEXT("AVERAGE"):TEXT("START IN"),X+17,Y+35,23,White);
    D.Text(Shown||M.Active?Speed(M.Average):FString::Printf(TEXT("%.0f m"),FMath::Max(0.,Distance)),X+355,Y+33,27,White,1,194);
    D.Bar(X+18,Y+69,337,4,(M.Active||Shown)?M.Progress/float(M.Length):0.f,Accent);
    D.Text(Best>0?TEXT("BEST   ")+Speed(Best):FString(TEXT("Stay on the road")),X+18,Y+81,17,Ash,0,172);
    if(Shown||M.Active)D.Text(Shown?TEXT("EXIT   ")+Speed(M.ExitSpeed):FString::Printf(TEXT("%.0f m LEFT"),M.Length-M.Progress),X+355,Y+81,17,Ash,1,168);
}
}
