#include "DashShared.h"
namespace OD {
void FSession::DriftHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    const auto& Run=Me().Drift;
    const float X=D.W-350,Y=178;
    int Lead=0;
    for(int I=1;I<Racers.Num();++I)if(!Racers[I].Out&&Score(Racers[I])>Score(Racers[Lead]))Lead=I;
    const bool Grace=Run.Window>0;
    const bool Sliding=Run.Window>FDriftRun::LinkSeconds-.09f;
    D.Box(X,Y,305,174,Panel);D.Box(X,Y,5,174,Sliding?Mint:Lemon);
    D.Text(FString::Printf(TEXT("%d  PTS"),int(Score(Me()))),X+19,Y+11,32,White,0,189);
    D.Text(TEXT("x")+Num(Run.Level),X+286,Y+11,32,Grace?Lemon:Ash,1);
    D.Text(Grace?FString::Printf(TEXT("CHAIN    %d"),int(Run.Chain)):FString::Printf(TEXT("BEST    %d"),int(Run.Best)),X+19,Y+59,18,White);
    D.Text(FString::Printf(TEXT("%d DEG"),int(FMath::Abs(Run.Angle))),X+286,Y+59,18,Sliding?Mint:Ash,1);
    D.Bar(X+19,Y+91,267,6,FMath::Clamp(Run.Window/FDriftRun::LinkSeconds,0.f,1.f),Sliding?Mint:Lemon);
    FString Hint=FString::Printf(TEXT("DRIFT GATES     %d"),Run.Clips);
    if(Run.BannerTime>0) {
        const TCHAR* Words[]={TEXT(""),TEXT("GATE"),TEXT("SWITCH"),TEXT("BANKED"),TEXT("CHAIN LOST")};
        Hint=FString::Printf(TEXT("%s    %s%d"),Words[Run.Banner],Run.Banner==4?TEXT("-"):TEXT("+"),int(Run.LastHit));
    }
    D.Text(Hint,X+19,Y+106,18,Run.BannerTime>0&&Run.Banner==4?Hot:Mint,0,266);
    if(FreestyleEnd) {
        D.Text(FString::Printf(TEXT("FINISH WITHIN   %.1f s"),FMath::Max(0.f,FreestyleEnd-Elapsed)),X+19,Y+137,18,Hot);
    } else {
        const auto& Best=Racers[Lead];
        D.Text(Racers.Num()>1?FString::Printf(TEXT("LEADER   %s    %d"),*Best.Name,int(Score(Best))):TEXT("Keep moving along the route"),X+19,Y+137,17,Ash,0,269);
    }
    if(Elapsed>0&&Elapsed<7&&!Me().Done) {
        const auto Special=Me().V.Ability==TEXT("drift")||Me().V.Body==TEXT("drifttruck");
        FString Key=OnPad?FString(Special?TEXT("B"):TEXT("A")):Bound(Special?EKeys::F:EKeys::SpaceBar).GetDisplayName().ToString();
        D.Box(D.W*.5f-275,D.Ht-96,550,40,Panel);
        D.Text(Key+TEXT(" + steer to slide    /    Link corners within 1.6 s"),D.W*.5f,D.Ht-87,19,White,.5,521);
    }
}
}
