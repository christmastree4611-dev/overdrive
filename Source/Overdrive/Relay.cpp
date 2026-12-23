#include "Relay.h"
#include "Arena.h"
#include "DashShared.h"

namespace OD {
int FRelay::GridSize(const FSession& G) {
    if(!G.Online)return 4;
    int Sides[2]={};
    for(int I=0;I<G.NetSize();++I)++Sides[(G.Lobby.Assigned?G.Lobby.Seats[I].Side:I)&1];
    return FMath::Min(16,FMath::Max(2,Sides[0])+FMath::Max(2,Sides[1]));
}
int FRelay::Next(int Side) const {
    if(Leg[Side]+1>=Zones.Num()||Order[Side].IsEmpty())return -1;
    return Order[Side][(Leg[Side]+1)%Order[Side].Num()];
}
int FRelay::Place(const FSession& G,int Side) const {
    if(!G.Racers.IsValidIndex(Carrier[Side])||!G.Racers.IsValidIndex(Carrier[1-Side]))return 1;
    const auto& A=G.Racers[Carrier[Side]];
    const auto& B=G.Racers[Carrier[1-Side]];
    if(A.Done)return B.Done&&B.Time<A.Time?2:1;
    if(B.Done)return 2;
    return A.Distance>=B.Distance?1:2;
}
int FRelay::Driver(const FSession& G) const {
    if(!Active||!G.Racers.Num())return 0;
    const int I=Carrier[G.Me().Team&1];
    return G.Racers.IsValidIndex(I)?I:0;
}
void FRelay::Stage(FSession& G,int I,int At) {
    auto& R=G.Racers[I];
    R.Input={};
    R.AI=FPilotState();
    R.Grace=1;
    R.Blocked=0;
    R.LastGate=G.Elapsed;
    R.S=FState();
    R.S.Grounded=true;
    if(!Zones.IsValidIndex(At)) {
        // Park the spent car well clear of the outgoing lane.
        R.S.Pos=G.Route.Gates.Last().P-FVector::UpVector*105.;
        R.Next=G.Route.Gates.Num()-1;
        return;
    }
    const int Gate=Zones[At];
    auto& Line=G.Route.Gates[Gate];
    auto Forward=(G.Route.Gates[Gate+1].P-Line.P).GetSafeNormal2D();
    auto Right=FVector::UpVector^Forward;
    const float Lane=(R.Team?1.f:-1.f)*(At?5.3f:2.4f);
    R.Next=Gate+1;
    R.S.Pos=Line.P+Forward*(At?7.5:0.)+Right*Lane+FVector::UpVector*.07;
    R.S.Rot=Forward.ToOrientationQuat();
    R.S.Boost=1.f;
    R.Lane=R.Team?2.85f:-2.85f;
}
void FRelay::Begin(FSession& G) {
    Zones.Add(0);
    for(int K=1;K<G.Route.Gates.Num()-1;++K)if(G.Route.Gates[K].Change==TEXT("baton"))Zones.Add(K);
    for(int I=0;I<G.Racers.Num();++I)Order[G.Racers[I].Team&1].Add(I);
    if(!Order[0].Num()||!Order[1].Num()||Zones.Num()<2)return;
    Active=true;
    for(int Team=0;Team<2;++Team) {
        Carrier[Team]=Order[Team][0];
        for(int J=0;J<Order[Team].Num();++J)Stage(G,Order[Team][J],J);
    }
    if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_RELAY begin legs=%d lagoon=%d ember=%d"),Zones.Num(),Order[0].Num(),Order[1].Num());
}
void FRelay::Announce(FSession& G,int Team) {
    if(G.Me().Team!=Team)return;
    const bool Clean=Quality[Team]>.83f;
    const int Now=Driver(G);
    for(int K=0;K<G.Racers.Num();++K)if(K!=Now)G.Racers[K].Art.SetCockpit(false);
    G.Flash=.67f;G.Cut=true;G.WrongWay=0;
    G.Tone(Clean?1120:695,.18f);
    const FString Who=(!G.Online||!Now)?G.Racers[Now].V.Name:G.Racers[Now].Name;
    G.Notify(FString(Clean?TEXT("PERFECT PASS     /     "):TEXT("HANDOFF     /     "))+Who,1.52f);
}
void FRelay::Pass(FSession& G,FRacer& Runner) {
    const int Team=Runner.Team;
    const int Out=Carrier[Team],In=Next(Team);
    if(!G.Racers.IsValidIndex(In)||Out==In)return;
    auto& R=G.Racers[In];
    const auto& Zone=G.Route.Gates[Runner.Next-1];
    const float Lateral=(Runner.S.Pos-Zone.P)|Zone.Y();
    const float Offset=FMath::Abs(Lateral-(Team?3.f:-3.f));
    const float Precision=FMath::Clamp(1.1f-Offset*.145f,0.f,1.f);
    const float Speed=FMath::Clamp(Runner.S.Speed/25.f,.08f,1.f);
    const float Rating=Speed*(.36f+.64f*Precision);
    Quality[Team]=Rating;
    if(Rating>.83f)++Perfect[Team];
    Takeover[Team]=G.Elapsed;
    // The receiver launches from a fixed exchange lane. The incoming line
    // and speed set its rolling start. Recovery penalties follow the baton.
    R.S.Vel=R.S.Rot.GetForwardVector()*FMath::Min(R.V.TopSpeed*.49f,4.5f+21.f*Rating);
    R.S.Speed=R.S.Vel.Size();
    R.S.Grounded=true;
    R.S.Boost=.58f+.42f*Rating;
    R.Penalty=Runner.Penalty;
    R.Distance=Zone.Distance;
    R.LastGate=G.Elapsed;
    R.Blocked=0;R.Grace=.85f;
    R.AI=FPilotState();
    R.Tricks.Reset();
    if(!G.Online&&Team==G.Me().Team)R.Input=Runner.Input;
    if(G.Online&&R.NetSlot>=0) R.Input.Brake=0;
    if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_RELAY team=%d leg=%d from=%d to=%d gate=%d quality=%.2f launch=%.2f t=%.2f"),Team,Leg[Team]+1,Out,In,Runner.Next-1,Rating,R.S.Speed,G.Elapsed);
    Carrier[Team]=In;
    Stage(G,Out,Leg[Team]+Order[Team].Num());
    ++Leg[Team];
    Announce(G,Team);
}
void FRelay::Finish(FSession& G,FRacer& Runner) {
    const int Side=Runner.Team;
    const int Rank=Place(G,Side);
    for(int I:Order[Side]) {
        auto& R=G.Racers[I];
        R.Place=Rank;R.Time=Runner.Time;R.Penalty=Runner.Penalty;
        R.Done=true;R.Next=G.Route.Gates.Num();R.Distance=G.Route.Length;R.LastGate=G.Elapsed;
        R.BestLap=Runner.BestLap;R.PrevLap=Runner.PrevLap;
    }
    if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_RELAY final side=%d time=%.3f perfect=%d place=%d"),Side,Runner.Time,Perfect[Side],Rank);
    if(Side==G.Me().Team)G.WrapUp();
}
void FRelay::Save(FArenaFrame& F) const {
    F.Possession=uint8(Carrier[0]|(Carrier[1]<<4));
    F.Goals[0]=Leg[0];F.Goals[1]=Leg[1];
    F.X=Quality[0];F.Y=Quality[1];F.VX=Perfect[0];F.VY=Perfect[1];
}
void FRelay::Receive(FSession& G,const FArenaFrame& F,int Seat) {
    auto Local=[&](int K){return K==Seat?0:K==0?Seat:K;};
    for(int Team=0;Team<2;++Team) {
        int I=Local((F.Possession>>(Team*4))&15);
        if(!G.Racers.IsValidIndex(I)||!Zones.IsValidIndex(F.Goals[Team]))continue;
        const bool Changed=F.Goals[Team]!=Leg[Team];
        Carrier[Team]=I;
        Leg[Team]=F.Goals[Team];
        Quality[Team]=FMath::Clamp(Team?F.Y:F.X,0.f,1.f);
        Perfect[Team]=int(FMath::Clamp(Team?F.VY:F.VX,0.f,8.f));
        if(Changed) {
            Takeover[Team]=G.Elapsed;Announce(G,Team);
            if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_RELAY received team=%d leg=%d self=%d"),Team,Leg[Team],!I);
        }
    }
}
void FRelay::HUD(FSession& G,AODHUD& H,UCanvas* Canvas) const {
    using namespace Dash;
    const int Team=G.Me().Team,Seat=Driver(G);
    auto& R=G.Racers[Seat];
    if(!G.Route.Gates.IsValidIndex(R.Next))return;
    FPage D(H,Canvas);
    const auto Accent=Team?Hot:Mint;
    const bool Pilot=!G.Online||Seat==0;
    const int K=Leg[Team];
    const int End=Zones.IsValidIndex(K+1)?Zones[K+1]:G.Route.Gates.Num()-1;
    float Range=FMath::Max(0.f,G.Route.Gates[End].Distance-R.Distance);
    const bool Last=End==G.Route.Gates.Num()-1;
    float Y=G.Opt.Telemetry?418:142;
    D.Box(45,Y,337,111,Panel);D.Box(45,Y,6,111,Accent);
    D.Text(Team?TEXT("EMBER"):TEXT("LAGOON"),63,Y+10,21,Accent);
    D.Text(FString::Printf(TEXT("LEG   %d / %d"),K+1,Zones.Num()),367,Y+10,21,White,1);
    D.Text(Pilot?TEXT("You have the baton"):R.Name+TEXT(" has the baton"),63,Y+42,20,Lemon,0,295);
    D.Text(FString::Printf(TEXT("%s     %.0f m"),Last?TEXT("Finish"):TEXT("Handoff"),Range),63,Y+75,18,White);
    D.Text(FString::Printf(TEXT("%d perfect"),Perfect[Team]),367,Y+75,17,Ash,1);
    if(!Last&&Range<175&&Pilot) {
        auto& Z=G.Route.Gates[End];
        const float Aim=FMath::Clamp(float(((R.S.Pos-Z.P)|Z.Y())-(Team?3.:-3.)),-9.f,9.f);
        const float Mid=D.W*.5;
        D.Box(Mid-171,180,342,58,Panel);
        D.Text(Team?TEXT("PASS ON THE RIGHT"):TEXT("PASS ON THE LEFT"),Mid,187,20,White,.5);
        D.Box(Mid-144,220,288,4,Ash);D.Box(Mid-31,215,62,13,Accent);
        D.Box(Mid+Aim*16-4,211,8,21,Lemon);
    }
}
}
