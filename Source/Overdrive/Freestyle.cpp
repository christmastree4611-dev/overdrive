#include "DashShared.h"
#include "InputCoreTypes.h"
namespace OD {
void FSession::FreestyleTick() {
    const bool Authority=!Online||Hosting;
    if(!FreestyleEnd)return;
    int BestActive=-1;
    for(int I=0;I<Racers.Num();++I) {
        auto& R=Racers[I];
        if(R.Done||R.Out)continue;
        if(Elapsed>=FreestyleEnd&&Authority) {
            if(BowlRace()){R.Done=true;R.Time=FreestyleEnd;R.Distance=Route.Length;}
            else {R.Out=true;R.Time=Elapsed;}
            continue;
        }
        if(BestActive<0||R.Distance>Racers[BestActive].Distance)BestActive=I;
    }
    if(BestActive==-1) {
        if(Authority) {
            if(Bench)for(int I=0;I<Racers.Num();++I)
                UE_LOG(LogTemp,Display,TEXT("OD_STYLE_END event=%d seat=%d time=%.3f score=%.0f completed=%d out=%d"),Event,I,Racers[I].Time,Score(Racers[I]),Racers[I].Tricks.Completed,int(Racers[I].Out));
            if(Bench&&BowlRace())for(int I=0;I<Racers.Num();++I){
                const auto& T=Racers[I].Tricks;
                UE_LOG(LogTemp,Display,TEXT("OD_BOWL seat=%d returns=%d hops=%d manuals=%d best=%d"),I,T.Returns,T.Hops,T.Manuals,T.Best);
            }
            if(Bench&&DriftRace())for(int I=0;I<Racers.Num();++I){
                const auto& D=Racers[I].Drift;
                UE_LOG(LogTemp,Display,TEXT("OD_DRIFT case=%d seat=%d score=%.0f best=%.0f clips=%d switches=%d"),Event,I,Score(Racers[I]),D.Best,D.Clips,D.Switches);
            }
            Watch=0;WrapUp();
        }
        return;
    }
    if(Me().Done&&(!Racers.IsValidIndex(Watch)||Racers[Watch].Done||Racers[Watch].Out)) {
        Watch=BestActive;Cut=true;
    }
}
void FSession::StyleHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    int Leader=0;
    for(int I=1;I<Racers.Num();++I)if(!Racers[I].Out&&Score(Racers[I])>Score(Racers[Leader]))Leader=I;
    D.Box(45,142,337,82,Panel);
    D.Text(FString::Printf(TEXT("STYLE    %d PTS"),int(Score(Me()))),64,153,24,Lemon);
    D.Text(FString::Printf(TEXT("LEADER     %s     %d"),*Racers[Leader].Name,int(Score(Racers[Leader]))),64,190,17,White,0,296);
    if(FreestyleEnd) {
        D.Box(45,232,337,46,Panel);
        D.Text(FString::Printf(TEXT("%s      %.1f s"),Me().Done?*Racers[ViewSeat()].Name:TEXT("FINISH WITHIN"),FMath::Max(0.f,FreestyleEnd-Elapsed)),64,244,18,Me().Done?Mint:Hot);
    }
    if(Route.Tag==TEXT("pedals")&&Count<=0&&!Me().Done) {
        const auto& R=Me();
        if(R.Next>=Route.Gates.Num()-1)return;
        const FVector Rail=(Route.Gates[R.Next].P-Route.Gates[R.Next-1].P).GetSafeNormal();
        const float Seconds=float((NextGate(R).P-R.S.Pos)|Rail)/FMath::Max(3.f,float(R.S.Vel|Rail));
        const FKey Key=Bound(OnPad?EKeys::Gamepad_FaceButton_Right:EKeys::F);
        const FString Name=Key==EKeys::Gamepad_FaceButton_Right?FString(TEXT("B")):Key.GetDisplayName(true).ToString().ToUpper();
        if(Seconds>2.f||Seconds<.04f) {
            if(Elapsed<9.f)D.Text(TEXT("Hold ")+Name+TEXT(" and release in the green zone to hop"),D.W*.5f,D.Ht-80,19,White,.5,495);
            return;
        }
        const bool Coasting=R.S.ManualTime>.08f,Air=!R.S.Grounded;
        const FLinearColor Tint=Coasting||Air?Mint:Seconds>.66f?White:Seconds>.26f?Mint:Lemon;
        const FString Cue=Coasting?TEXT("HOLD MANUAL"):Air?TEXT("IN THE AIR"):Seconds>1.21f?TEXT("GET READY"):Seconds>.66f?TEXT("HOLD ")+Name:TEXT("RELEASE ")+Name;
        const float X=D.W*.5f-155,Y=152;
        D.Box(X,Y,310,64,Panel);
        D.Text(Cue,X+17,Y+10,21,Tint,0,192);
        D.Text(FString::Printf(TEXT("%.2f s"),Seconds),X+292,Y+12,18,White,1);
        D.Box(X+17,Y+43,276,7,Dim(White,.26f));
        D.Box(X+17+138*1.34f,Y+43,138*.40f,7,Mint);
        D.Box(X+14+138*(2-Seconds),Y+39,6,15,Lemon);
    } else if(Elapsed<8&&Count<=0) {
        D.Text(OnPad?TEXT("Hold A + left stick in the air to flip"):TEXT("In the air, hold Space + an arrow to flip or roll"),D.W*.5f,D.Ht-80,19,White,.5,495);
    }
}
}
