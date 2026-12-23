#include "Career.h"
#include "Arena.h"
#include "Session.h"
#include "OverdriveGame.h"

namespace OD {
void FDriverBook::Finish(FSession& G) {
    Delta=RoundReward=LastMedal=0;
    const bool Series=Active()&&InRace;
    if(G.Bench&&G.Test!=TEXT("series")&&!Series)return;
    const auto& C=G.Route;
    const auto& User=G.Me();
    const bool Complete=User.Done&&!User.Out;
    const int N=G.Racers.Num();
    if(!G.Custom&&C.External.IsEmpty()&&Complete) {
        auto& Event=History.FindOrAdd(C.Title);
        const int Place=User.Place;
        bool Win=N>1&&Place==1;
        if(G.Hunt.Active)Win=G.Hunt.Won(0);
        if(C.Mode==EMode::Metro)Win=User.Time<G.ArrivalTime()&&Place==1;
        if(C.Mode==EMode::Football)Win=G.Arena&&G.Arena->Goals[User.Team]>G.Arena->Goals[1-User.Team];
        if(C.Mode==EMode::Teams)Win=G.CrewPoints(User.Team)>G.CrewPoints(1-User.Team);
        const bool Clean=User.Penalty<=0&&User.S.Damage<.1f;
        const float Metric=G.Score(User);
        if(G.Hunt.Active)LastMedal=Win&&Clean?3:Win?2:1;
        else if(G.WorkZone())LastMedal=User.Time<=G.WorkGold()&&Clean?3:User.Time<=G.WorkGold()*(G.QuarryFull()?1.275f:1.4f)?2:1;
        else if(C.Mode==EMode::Metro)LastMedal=Win&&Clean?3:User.Time<G.ArrivalTime()?2:1;
        else if(N>1)LastMedal=Win&&Clean&&(N>=4||G.GapWon())?3:Win||Place<=3?2:1;
        else if(C.Mode==EMode::Freestyle)LastMedal=User.Tricks.Completed>0&&Clean&&User.Tricks.Landing>=2?3:Metric>200?2:1;
        else if(C.Mode==EMode::Speed)LastMedal=Metric>G.Fleet[StartedWith].TopSpeed*3.45f&&Clean?3:Clean?2:1;
        else if(DriftMode(C.Mode))LastMedal=Metric>C.Length*G.TotalLaps*.8f&&Clean?3:Metric>150?2:1;
        else {
            const double Pace=C.Length*G.TotalLaps/FMath::Max(.1f,User.Time);
            bool Quick=Pace>G.Fleet[StartedWith].TopSpeed*(C.Tiles.Num()?.55:.43);
            LastMedal=Quick&&Clean&&C.Mode==EMode::Trial?3:Clean?2:1;
        }
        if(G.GateRule==1||G.RecoveryRule==1)LastMedal=FMath::Min(LastMedal,2);
        const int Improvement=FMath::Max(0,LastMedal-Event.Medal);
        const float Kilometres=C.Length*G.TotalLaps*.001f;
        Delta=65+FMath::Min(280,int(34*Kilometres))+(Win?82:0)+(Clean?30:0)+
            (G.NewBest?31:0)+Improvement*35+FMath::Min(100,User.Tricks.Score/12);
        if(G.GateRule==2)Delta+=35;
        ++Finishes;++Event.Runs;
        if(Win)++Wins;
        if(User.Tricks.Landing==3&&User.Tricks.Score>0)++Perfect;
        AirRecord=FMath::Max(AirRecord,User.Tricks.Best);
        if(LastMedal==3)++Event.Gold;
        Event.Medal=FMath::Max(Event.Medal,LastMedal);
        if(!Event.BestPlace||Place<Event.BestPlace)Event.BestPlace=Place;
        if(User.BestLap>0&&(!Event.BestLap||User.BestLap<Event.BestLap))Event.BestLap=User.BestLap;
        if(!G.Arena&&!G.GapWon()&&(!G.Hunt.Active||Win)&&Metric>0.f&&G.Fleet.IsValidIndex(StartedWith)) {
            const bool Large=C.Mode==EMode::Speed||PointsMode(C.Mode);
            auto Better=[&](const float A,const float B){return Large?A>B:A<B;};
            auto& Cards=Tables.FindOrAdd(CardKey(C,G.TotalLaps,G.GateRule,G.RecoveryRule));
            const FString& Id=G.Fleet[StartedWith].Id;
            auto* Existing=Cards.FindByPredicate([&](const auto& Entry){return Entry.Vehicle==Id&&(!G.Hunt.Active||bool(Entry.Flags&16)==(G.Hunt.Target==0));});
            if(!Existing||Better(Metric,Existing->Value)) {
                const int Flags=(G.ManualGearbox?1:0)|(Clean?2:0)|(G.TunedRace()?0:4)|(G.Online?8:0)|(G.Hunt.Active&&!G.Hunt.Target?16:0);
                FTimeCard Result{Id,Metric,Flags};
                if(Existing)*Existing=Result;
                else Cards.Add(Result);
                Cards.StableSort([&](const auto& A,const auto& B){return Better(A.Value,B.Value);});
                if(Cards.Num()>5)Cards.SetNum(5);
            }
        }
    }
    if(Series&&N==8) {
        InRace=false;
        auto& Cup=Cups[Running];
        TArray<int32> Order;
        for(int I=0;I<N;++I)Order.Add(I);
        Order.StableSort([&](int X,int Y) {
            const auto& A=G.Racers[X];const auto& B=G.Racers[Y];
            if(G.Arena)return A.Place<B.Place;
            if(A.Out!=B.Out)return B.Out;
            if(A.Out)return A.Time>B.Time;
            if(A.Done!=B.Done)return A.Done;
            if(A.Done)return A.Time<B.Time;
            return A.Distance>B.Distance;
        });
        // Positions are frozen at the player's flag. Drivers on the road
        // are ordered by actual distance. There are no simulated finish times.
        const int Award[]={15,12,10,8,6,4,2,1};
        for(int I=0;I<N;++I) {
            const int Seat=Order[I];
            const int Score=G.Racers[Seat].Out&&!G.Arena?0:Award[I];
            Cup.Points[Seat]+=Score;
            if(!I&&Score)++Cup.Wins[Seat];
            if(Seat==0)RoundReward=Score;
        }
        ++Cup.Round;
        if(Cup.Complete()) {
            const int Place=Cup.Rank(0);
            if(!Cup.Best||Place<Cup.Best)Cup.Best=Place;
            Delta+=Place==1?620:Place<=3?390:175;
        }
        if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_SERIES cup=%s round=%d points=%d total=%d rank=%d delta=%d"),*Cup.Id,Cup.Round,RoundReward,Cup.Points[0],Cup.Rank(0),Delta);
    }
    XP=FMath::Clamp(XP+Delta,0,99000000);
    if(Delta>0||Series)Save(G);
}
}
