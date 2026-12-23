#include "DashShared.h"
namespace OD {
namespace {
const FVector Tern(-4680,1252,10.63);
}
void FSession::BowlStart(FRacer& R,int Slot) {
    // Stagger along several diameters. Each one meets the tall, unbroken
    // portion of the lip. Both gaps to the paddock remain open in free drive.
    R.Next=1;
    const float Yaw=90.f+(Slot%2)*180.f+(Slot?float(((Slot*13)%9)-4)*4.2f:0.f);
    R.S.Rot=FRotator(0,Yaw,0).Quaternion();
    R.S.Pos=Tern-R.S.Rot.GetForwardVector()*(Slot?6.+Slot*.65:0.);
    R.S.Pos.Z+=.08;
    R.S.Vel=R.S.Rot.GetForwardVector()*14.;
    R.S.Speed=14;
    R.Lane=Yaw;
    R.Blocked=0;
}
void FSession::BowlControl(FRacer& R,FControls& C,int Slot,bool Bot,float Dt) {
    auto& S=R.S;
    const FVector Local=S.Pos-Tern;
    const float Range=Local.Size2D();
    if(!Online||Hosting) {
        R.LastGate=Elapsed;
        R.Distance=Route.Length*FMath::Clamp(Elapsed/100.f,0.f,1.f);
        if(Range>44.||(Range>32.1&&S.Grounded&&S.Pos.Z<12.)) {
            Respawn(R);
            if(!Slot)Notify(TEXT("OUTSIDE THE BOWL    /    RETURNED"),1.3f);
            C={};return;
        }
    }
    if(!Bot)return;
    C=FControls();
    if(!S.Grounded){
        if(!S.Initialized)C.Gas=1;
        if(S.BowlReturn&&Slot%4==1&&S.AirTime<.30f&&FMath::Abs(S.BowlReturn)>2.6f&&Opt.Skill>0) {
            C.Handbrake=true;C.Pitch=1;
        }
        return;
    }
    const bool HasLip=S.BowlWall>.05f;
    R.Blocked=S.Speed<1.2f?R.Blocked+Dt:0.f;
    if(R.Blocked>2.7f&&Elapsed>3.f&&(!Online||Hosting)){Respawn(R);return;}
    if(HasLip) {
        C.Gas=S.Pos.Z<16.8?1:0;
        return;
    }
    const FVector Axis=FRotator(0,R.Lane,0).Vector();
    const FVector Forward=S.Rot.GetForwardVector();
    const FVector Target=Axis*((Forward|Axis)>0?30.:-30.);
    const FVector Aim=S.Rot.UnrotateVector(Target-Local);
    C.Turn=FMath::Clamp(float(FMath::Atan2(Aim.Y,Aim.X)*2.4-S.Omega.Z*.27),-.38f,.38f);
    const float TargetSpeed=17.3f+(Slot%4)*.57f+Opt.Skill*.36f;
    C.Gas=S.Speed<TargetSpeed?1.f:0.f;
    C.Boost=S.Speed<TargetSpeed-.3f&&S.PedalTime>.43f&&Range<18;
    if(S.Speed>21.f&&Range<17.f)C.Brake=.27f;
}
void FSession::RideLine(FRacer& R,FControls& C,int Slot) {
    const auto& S=R.S;
    if(C.Brake>.09f||!S.Grounded||S.CrashTime>0)return;
    if(R.Next<Route.Gates.Num()-1) {
        const float To=float((NextGate(R).P-S.Pos)|S.Rot.GetForwardVector())/FMath::Max(5.f,S.Speed);
        C.Boost=S.PedalTime>.46f&&To>1.3f;
        const int Cycle=(R.Next+Slot*3)%7;
        const float Late=(Slot?float((R.Next+Slot*7)%5)-2.f:0.f)*(.21f-.058f*Opt.Skill);
        if(Cycle==3||Cycle==5) {
            if(To<1.4f+Late&&To>-.16f) {C.Gas=0;C.Boost=false;C.Pitch=1;}
        }else C.Special=To<.93f+Late&&To>.47f+Late;
    } else if(C.Gas>.65f&&FMath::Abs(C.Turn)<.28f) {
        C.Boost=S.PedalTime>.47f+.02f*(Slot%5);
    }
}
void FSession::CycleGate(FRacer& R,const FGate& G) {
    const auto& S=R.S;
    const bool High=!S.Grounded&&S.Pos.Z>G.P.Z+.36f&&S.CrashTime<=0;
    const int Points=High?200:S.ManualTime>.32f?150:0;
    R.Award+=Points;
    if(&R==&Me()) {
        Notify(High?TEXT("AIR GATE    +200"):Points?TEXT("MANUAL GATE    +150"):TEXT("NO BONUS    /    HOP SOONER"),1.1f);
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_CYCLE n=%d air=%.2f manual=%.2f bonus=%d"),R.Next,S.Pos.Z-G.P.Z,S.ManualTime,Points);
    }
}
void FSession::BowlCard(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    const auto& T=Me().Tricks;
    const float Left=FMath::Max(0.f,100.f-Elapsed);
    int Leader=0;
    for(int I=1;I<Racers.Num();++I)if(!Racers[I].Out&&Score(Racers[I])>Score(Racers[Leader]))Leader=I;
    D.Box(45,39,337,122,Panel);D.Box(45,39,6,122,Mint);
    D.Text(Num(int(Score(Me())))+TEXT(" PTS"),64,49,34,Lemon,0,218);
    D.Text(FString::Printf(TEXT("%d / %d"),Rank(),Racers.Num()),365,54,25,White,1,82);
    D.Text(FString::Printf(TEXT("RETURNS  %d     HOPS  %d     MANUALS  %d"),T.Returns,T.Hops,T.Manuals),64,91,17,White,0,296);
    D.Text(FString::Printf(TEXT("LEADER    %s    %d"),*Racers[Leader].Name,int(Score(Racers[Leader]))),64,124,17,Ash,0,296);
    D.Box(D.W-310,39,265,89,Panel);
    D.Text(FString::Printf(TEXT("%.1f s"),Left),D.W-61,47,37,Left<10?Lemon:White,1);
    D.Text(PB>0?TEXT("PB   ")+Num(int(PB)):TEXT("BEST TRICK   ")+Num(T.Best),D.W-61,94,18,Ash,1);
    D.Bar(D.W-310,128,265,4,Left*.01f,Mint);
    if(Count<=0&&Elapsed<14.f) {
        const TCHAR* Line=Opt.Assist==0?TEXT("Turn assist is off   /   Use air controls to face back into the bowl"):OnPad?TEXT("Sprint with X   /   Release RT as you climb the wall"):TEXT("Tap Shift to sprint   /   Release W as you climb the wall");
        D.Box(D.W*.5f-276,D.Ht-89,552,43,Panel);
        D.Text(Line,D.W*.5f,D.Ht-78,18,White,.5f,526);
    }
}
}
