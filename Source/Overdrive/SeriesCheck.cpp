#include "Session.h"
#include "OverdriveGame.h"
#if !UE_BUILD_SHIPPING
#include "HAL/PlatformMisc.h"

namespace OD {
void CheckSeries(FSession& G) {
    bool OK=G.Bench&&G.Test==TEXT("series")&&G.Career.Cups.Num()>=10;
    if(!OK){FPlatformMisc::RequestExitWithStatus(false,1);return;}
    int Choice=0;
    FParse::Value(FCommandLine::Get(),TEXT("ODCup="),Choice);
    Choice=FMath::Clamp(Choice,0,G.Career.Cups.Num()-1);
    const int OldChoice=G.Selected;
    const int Rounds=G.Career.Cups[Choice].Races.Num();
    for(int K=0;K<Rounds&&OK;++K) {
        if(K==0||K==1)G.Career.Start(G,Choice);
        else G.Career.ResultAction(G,0);
        G.Count=0;
        OK&=G.Race&&G.Racers.Num()==8&&G.Career.Active()&&G.Stock;
        for(int Step=0;OK&&Step<120*1200&&!G.Finished;++Step) {
            if(G.InStint()&&G.Me().Lap==2&&G.StopsNeeded()&&!G.Me().Stint.Stops&&!G.Me().Stint.InLane()&&!G.Me().Stint.Request)G.PitCall(false,0);
            G.Pilot(G.Me(),0,1.f/120.f);
            G.SimStep(1.f/120.f);
        }
        auto& C=G.Career.Cups[Choice];
        int Score=0;
        for(int I=0;I<8;++I)Score+=C.Points[I];
        OK&=G.Finished&&G.Me().Done&&C.Round==K+1&&Score==58*(K+1);
        if(K==0&&OK) {
            int Points=C.Points[0];
            G.Career.ResultAction(G,1);
            G.Career=FDriverBook();G.Career.Build(G);G.Career.Load(G);
            OK&=G.Career.Cups[Choice].Round==1&&G.Career.Cups[Choice].Points[0]==Points&&G.Career.Tables.Num()==1&&G.Career.XP>0;
            UE_LOG(LogTemp,Display,TEXT("OD_SERIES resume=%d points=%d tables=%d"),OK,G.Career.Cups[Choice].Points[0],G.Career.Tables.Num());
        }
    }
    if(G.Career.Active())G.Career.ResultAction(G,1);
    FDriverBook Loaded;Loaded.Build(G);Loaded.Load(G);
    OK&=G.Selected==OldChoice&&!G.Stock&&!G.Race&&Loaded.Cups[Choice].Complete()&&Loaded.Tables.Num()==Rounds&&Loaded.Finishes==Rounds;
    UE_LOG(LogTemp,Display,TEXT("OD_SERIES_DONE valid=%d titles=%d rounds=%d finishes=%d xp=%d level=%d rank=%d"),OK,Loaded.Cups.Num(),Loaded.Cups[Choice].Round,Loaded.Finishes,Loaded.XP,Loaded.Level(),Loaded.Cups[Choice].Rank(0));
    FPlatformMisc::RequestExitWithStatus(false,OK?0:1);
}
}
#endif
