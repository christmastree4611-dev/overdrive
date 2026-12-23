#include "ClubLeague.h"
#include "Session.h"
#include "Arena.h"
#include "OverdriveGame.h"

namespace OD {
bool FLeagueTable::Valid(const FSession& G)const {
    if(!Series)return !Round&&!Field&&!Awarded;
    if(!G.Career.Cups.IsValidIndex(Series-1)||!G.Career.Cups[Series-1].Races.IsValidIndex(Round-1))return false;
    if(Field>16||Awarded>1||Seconds>30||(Field&&Field<G.NetSize())||(Awarded&&!Field))return false;
    for(int I=0;I<Field;++I)if(Wins[I]>Round||Points[I]>25*Round||Gain[I]>25||Place[I]>Field)return false;
    return true;
}
bool FClubLeague::Final(const FSession& G)const {
    return Active()&&Table.Round>=G.Career.Cups[Table.Series-1].Races.Num();
}
FString FClubLeague::Title(const FSession& G)const {
    if(!Active())return {};
    const auto& C=G.Career.Cups[Table.Series-1];
    return C.Title+FString::Printf(TEXT("    /    %d of %d"),Table.Round,C.Races.Num());
}
int FClubLeague::Seat(const FSession& G,int Local)const {
    if(G.Hosting)return Local;
    const int Self=G.Me().NetSlot;
    return Self<1?Local:Local==0?Self:Local==Self?0:Local;
}
int FClubLeague::Grid(int Slot,int Size)const {
    if(!Active()||Size<2||Table.Round<2)return Slot;
    // Move the front half back, with an additional row of rotation each round.
    return (Slot+(Table.Round-1)*FMath::Max(1,(Size/2)|1))%Size;
}
FString FClubLeague::Name(const FSession& G,int Slot)const {
    if(Slot<G.NetSize())return G.SeatName(Slot);
    const int Local=Seat(G,Slot);
    return G.Racers.IsValidIndex(Local)?G.Racers[Local].Name:FString::Printf(TEXT("Rival %02d"),Slot+1);
}
TArray<int> FClubLeague::Standing()const {
    TArray<int> Out;
    for(int I=0;I<Table.Field;++I)Out.Add(I);
    Out.StableSort([&](int A,int B) {
        if(Table.Points[A]!=Table.Points[B])return Table.Points[A]>Table.Points[B];
        if(Table.Wins[A]!=Table.Wins[B])return Table.Wins[A]>Table.Wins[B];
        return Table.Place[A]<Table.Place[B];
    });
    return Out;
}
void FClubLeague::Start(FSession& G,int Index) {
    if(!G.Hosting||!G.Career.Cups.IsValidIndex(Index)||G.Career.Cups[Index].Races.IsEmpty())return;
    if(G.Race)G.FreeDrive();
    *this=FClubLeague();
    Table.Series=Index+1;Table.Round=1;
    G.StartEventSetup(G.Career.Cups[Index].Races[0]);
    G.LeagueChanged();
}
void FClubLeague::GridReady(FSession& G) {
    Table.Field=uint8(G.Racers.Num());Table.Awarded=0;Table.Seconds=0;
    Deadline=0;ShowTable=true;
    for(auto& V:Table.Gain)V=0;
    if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_CUP_GRID round=%d event=%d total=%d pole=%d"),Table.Round,G.Event,Table.Field,Grid(0,Table.Field));
}
void FClubLeague::Tick(FSession& G) {
    if(!Active()||!G.Hosting||!G.Race||Table.Awarded||G.Count>0||G.Racers.Num()!=Table.Field)return;
    int ActiveSeats=0,Players=0,Arrived=0;
    for(const auto& R:G.Racers) {
        if(R.Done&&!R.Out)++Arrived;
        if(!R.Done&&!R.Out){++ActiveSeats;if(R.NetSlot>=0)++Players;}
    }
    // Finishers can watch. Racing humans get thirty seconds after the
    // first flag. Remaining AI get a shorter window once all humans finish.
    if(ActiveSeats) {
        if(G.Arena||G.StyleRace()||G.Hunt.Active||G.Relay.Active||(!Arrived&&Players))return;
        const float CloseAt=G.Elapsed+(Players?30.f:8.f);
        if(Deadline<=0||CloseAt<Deadline)Deadline=CloseAt;
        Table.Seconds=uint8(FMath::Clamp(FMath::CeilToInt(Deadline-G.Elapsed),0,30));
        if(G.Elapsed<Deadline)return;
        for(auto& R:G.Racers)if(!R.Done&&!R.Out){R.Out=true;R.Time=G.Elapsed;R.LastGate=G.Elapsed;}
        if(!G.Finished)G.WrapUp();
    }
    if(!G.Finished)return;
    TArray<int> Order;
    for(int I=0;I<Table.Field;++I)Order.Add(I);
    Order.StableSort([&](int A,int B) {
        const auto& X=G.Racers[A];const auto& Y=G.Racers[B];
        if(G.Arena)return X.Place<Y.Place;
        if(X.Out!=Y.Out)return Y.Out;
        if(G.StyleRace()&&G.Score(X)!=G.Score(Y))return G.Score(X)>G.Score(Y);
        if(X.Done!=Y.Done)return X.Done;
        if(X.Done)return X.Time<Y.Time;
        return X.Distance>Y.Distance;
    });
    constexpr uint8 Reward[16]={25,20,16,13,11,10,9,8,7,6,5,4,3,2,1,0};
    for(int I=0;I<Order.Num();++I) {
        const int K=Order[I];
        const bool Ranked=G.Arena||!G.Racers[K].Out;
        Table.Place[K]=I+1;
        Table.Gain[K]=Ranked?Reward[I]:0;
        Table.Points[K]+=Table.Gain[K];
        if(Ranked&&I==0)++Table.Wins[K];
    }
    Table.Awarded=1;Table.Seconds=0;ShowTable=true;
    Log(G);G.LeagueChanged();
    if(G.Screen==EScreen::Results)G.Refresh();
}
void FClubLeague::Log(FSession& G)const {
    if(!G.Bench||!Table.Awarded)return;
    FString Score;
    for(int K:Standing())Score+=FString::Printf(TEXT("%d=%d+%d "),K,Table.Points[K],Table.Gain[K]);
    UE_LOG(LogTemp,Display,TEXT("OD_CUP_STANDINGS round=%d event=%d field=%d final=%d scores=%s"),Table.Round,G.Event,Table.Field,Final(G),*Score);
}
void FClubLeague::Receive(FSession& G,const FLeagueTable& Incoming) {
    if(!Incoming.Valid(G))return;
    const bool Change=Table.Series!=Incoming.Series||Table.Round!=Incoming.Round||Table.Awarded!=Incoming.Awarded;
    Table=Incoming;
    if(Change) {
        ShowTable=true;Log(G);
        if(G.Screen==EScreen::Results||G.Screen==EScreen::Staging)G.Refresh();
    }
}
void FClubLeague::Next(FSession& G) {
    if(!G.Hosting||!Active()||!Table.Awarded)return;
    if(Final(G)){G.FreeDrive();G.Menu(EScreen::Network);return;}
    auto Carry=Table;
    ++Carry.Round;Carry.Awarded=0;
    const int CombatMode=G.CombatRule;
    G.FreeDrive();
    Table=Carry;
    G.StartEventSetup(G.Career.Cups[Table.Series-1].Races[Table.Round-1]);
    G.CombatRule=CombatMode;
    G.StageRace();
}
void FClubLeague::Rows(FSession& G)const {
    auto Add=[&](FString K,FString V=FString()){G.Rows.Add(K);G.Values.Add(V);};
    if(G.Hosting)Add(!Table.Awarded?TEXT("Waiting for finish"):Final(G)?TEXT("Finish championship"):TEXT("Stage next round"),
        FString::Printf(TEXT("%d / %d"),Table.Round,G.Career.Cups[Table.Series-1].Races.Num()));
    Add(ShowTable&&Table.Awarded?TEXT("Round results"):TEXT("Series standings"));
    Add(TEXT("Spectate"));
    Add(G.Hosting?TEXT("End series"):TEXT("Disconnect"));
}
void FClubLeague::Action(FSession& G,int Index) {
    if(G.Hosting&&Index==0) {
        if(!Table.Awarded)G.Notify(TEXT("The field is still racing"));
        else Next(G);
        return;
    }
    switch(Index-int(G.Hosting)) {
    case 0:
        if(!Table.Awarded){G.Notify(TEXT("Standings update at the end of the round"));return;}
        ShowTable=!ShowTable;G.Refresh();break;
    case 1:G.Watch=1;G.Cut=true;G.Menu(EScreen::Spectate);break;
    case 2:if(!G.Hosting)G.NetStop();G.FreeDrive();G.Menu(EScreen::Network);break;
    }
}
}
