#include "DashShared.h"
#include "LapBook.h"

namespace OD {
bool FSession::GridOptions(const FCourse& C) const {
    return !Online&&!Career.Active()&&!League.Active()&&C.Mode==EMode::Race&&Opt.Bots>0&&
        !C.Rival&&!C.Opposite&&!C.SoloJob()&&C.Tag!=TEXT("haul")&&C.Tag!=TEXT("practice")&&
        C.Tag!=TEXT("pads")&&!C.Cycling()&&!(StartChoice==2&&StartOptions(C));
}
bool FSession::CanQualify(const FCourse& C) const {
    // Shared dynamic props could affect a driver's independent flying lap.
    return GridOptions(C)&&StartOptions(C)&&C.Tiles.IsEmpty()&&C.External.IsEmpty();
}
int FSession::GridSlot(int I) const {
    if(Career.Active())return (I+Career.Cups[Career.Running].Round*3)%8;
    if(Qualifying)return 0;
    if(!Online&&RaceSlots.IsValidIndex(I))return RaceSlots[I];
    return League.Grid(I,Racers.Num());
}
void FSession::PrepareGrid(int CountCars) {
    Qualifying=false;
    if(CountCars<2||Custom||!GridOptions(Route)) {
        RaceSlots.Reset();GridCars.Reset();return;
    }
    if(RaceSlots.Num()==CountCars&&GridCars.Num()==CountCars)return;
    GridCars.Reset();RaceSlots.Reset();
    if(GridChoice==3&&CanQualify(Route)) {
        Qualifying=true;StartMode=1;TotalLaps=1;return;
    }
    const int Player=GridChoice==1?CountCars/2:GridChoice==2?CountCars-1:0;
    for(int I=0;I<CountCars;++I)RaceSlots.Add(I==0?Player:I<=Player?I-1:I);
}
namespace {
bool Invalid(const FSession& G,int I) {
    const auto& R=G.Racers[I];
    return R.Out||R.Penalty>0||R.Stint.InLane()||(I==0&&R.Done&&R.BestLap<=0);
}
}
void FSession::SetRaceOrder() {
    TArray<int32> List;
    GridCars.Reset();
    for(int I=0;I<Racers.Num();++I){
        List.Add(I);GridCars.Add(Id(Racers[I].V.Id));
    }
    // The order locks at the player's flag. Cars still on track keep their
    // running order. No invented finish times and no wait for a late driver.
    List.StableSort([&](int A,int B){
        const bool FoulA=Invalid(*this,A),FoulB=Invalid(*this,B);
        if(FoulA!=FoulB)return !FoulA;
        const auto& X=Racers[A];const auto& Y=Racers[B];
        if(X.Done!=Y.Done)return X.Done;
        return X.Done?X.Time<Y.Time:X.Distance>Y.Distance;
    });
    RaceSlots.SetNum(Racers.Num());
    for(int I=0;I<List.Num();++I) {
        RaceSlots[List[I]]=I;
        Racers[List[I]].Place=I+1;
    }
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_QUALIFY event=%d start=%d field=%d time=%.3f valid=%d"),Event,Me().Place,Racers.Num(),Me().Time,!Invalid(*this,0));
}
void FSession::JoinGrid() {
    if(!Qualifying||!Finished||RaceSlots.Num()!=Racers.Num()||GridCars.Num()!=Racers.Num())return;
    Selected=GridCars[0];
    LoadRoute(Route);
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_LINEUP event=%d start=%d field=%d laps=%d mode=%d pos=%s"),Event,GridSlot(0)+1,Racers.Num(),TotalLaps,StartMode,*Me().S.Pos.ToCompactString());
}
void FSession::OrderHUD(AODHUD& H,UCanvas* Canvas,float X,float Y) {
    if(RaceSlots.Num()!=Racers.Num())return;
    using namespace Dash;
    FPage D(H,Canvas);
    const int N=RaceSlots.Num();
    const float W=590;
    D.Box(X,Y,W,158+N*34,Panel);D.Box(X,Y,W,4,Mint);
    D.Text(TEXT("STARTING GRID"),X+18,Y+17,26,White);
    D.Text(StartChoice==1?TEXT("ROLLING"):TEXT("STANDING"),X+W-18,Y+22,18,Mint,1);
    D.Text(TEXT("POS"),X+18,Y+63,15,Ash);D.Text(TEXT("DRIVER"),X+87,Y+63,15,Ash);
    D.Text(TEXT("CAR"),X+226,Y+63,15,Ash);D.Text(TEXT("AT YOUR FLAG"),X+W-18,Y+63,15,Ash,1);
    for(int RankIndex=0;RankIndex<N;++RankIndex){
        const int I=RaceSlots.IndexOfByKey(RankIndex);
        if(!Racers.IsValidIndex(I))continue;
        const auto& R=Racers[I];
        const float At=Y+94+RankIndex*34;
        const bool Foul=Invalid(*this,I);
        if(!I)D.Box(X+8,At-5,W-16,32,Dim(Mint,.16f));
        D.Text(Num(RankIndex+1),X+18,At,20,I?Ash:Mint);
        D.Text(R.Name,X+87,At,19,I?White:Mint,0,125);
        D.Text(R.V.Name,X+226,At,18,Ash,0,193);
        const auto Label=Foul?FString(TEXT("NO TIME")):R.Done?Time(R.Time):
            FString::Printf(TEXT("%.0f m to go"),FMath::Max(0.f,Route.Length-R.Distance));
        D.Text(Label,X+W-18,At,18,Foul?Hot:I?White:Mint,1,143);
    }
    D.Text(TEXT("Unfinished laps keep their running order. Invalid laps start last."),X+18,Y+100+N*34,16,Ash,0,W-36);
    D.Text(OnPad?TEXT("X    Lap times"):TEXT("Tab    Lap times"),X+18,Y+126+N*34,16,Mint);
}
}
