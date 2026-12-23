#include "DashShared.h"
namespace OD::Dash {
static void Standings(FPage& D,const FChampionship& Cup,float X,float Y,float Width) {
    static const TCHAR* Names[]={TEXT("YOU"),TEXT("Juno"),TEXT("Cruz"),TEXT("Hana"),TEXT("Oz"),TEXT("Max"),TEXT("Liv"),TEXT("Ty")};
    TArray<int> Order;
    for(int I=0;I<8;++I)Order.Add(I);
    Order.StableSort([&](int A,int B){return Cup.Rank(A)<Cup.Rank(B);});
    D.Text(TEXT("OVERALL"),X+9,Y,16,Mint);
    D.Text(TEXT("WINS"),X+Width-111,Y,16,Mint,1);
    D.Text(TEXT("POINTS"),X+Width-11,Y,16,Mint,1);
    for(int I=0;I<8;++I) {
        int K=Order[I];float V=Y+26+29*I;
        D.Box(X,V,Width,27,K?Dim(White,.034f):Dim(Mint,.16f));
        auto Color=K?White:Lemon;
        D.Text(Num(Cup.Rank(K)),X+10,V+4,18,Color);
        D.Text(Names[K],X+58,V+4,18,Color);
        D.Text(Num(Cup.Wins[K]),X+Width-111,V+4,18,Color,1);
        D.Text(Num(Cup.Points[K]),X+Width-11,V+3,20,Color,1);
    }
}
void TourPage(FPage& D,FSession& G,float X,float Y) {
    auto& B=G.Career;
    if(!B.Cups.IsValidIndex(G.Cursor))return;
    auto Cup=B.Cups[G.Cursor];
    if(G.Online){Cup.Round=0;Cup.Best=0;}
    D.Box(X,Y,637,699,Panel);
    D.Box(X,Y,637,5,Mint);
    D.Text(B.RecordsPage?TEXT("Driver record"):Cup.Title,X+25,Y+21,43,White,0,454);
    FString Best=G.Online?FString(TEXT("PRIVATE")):Cup.Best?FString::Printf(TEXT("BEST   P%d"),Cup.Best):TEXT("8 DRIVERS");
    D.Text(B.RecordsPage?TEXT("LOCAL"):Best,X+610,Y+37,19,Lemon,1);
    if(B.RecordsPage) {
        D.Text(FString::Printf(TEXT("LEVEL %d    /    %s"),B.Level(),*B.Title()),X+25,Y+95,27,Mint);
        D.Text(Num(B.XP)+TEXT(" XP"),X+610,Y+97,24,White,1);
        D.Bar(X+25,Y+140,585,8,B.Progress(),Lemon);
        auto Row=[&](int I,FString Name,FString Value) {
            float At=Y+181+I*55;
            D.Box(X+25,At,585,51,Dim(White,.04));
            D.Text(Name,X+39,At+13,23,Ash);D.Text(Value,X+593,At+11,26,White,1);
        };
        Row(0,TEXT("Races finished"),Num(B.Finishes));
        Row(1,TEXT("Race victories"),Num(B.Wins));
        Row(2,TEXT("Championships won"),Num(B.Crowns())+TEXT(" / ")+Num(B.Cups.Num()));
        Row(3,TEXT("Gold events"),Num(B.Awards())+TEXT(" / ")+Num(G.BuiltInEvents));
        Row(4,TEXT("Best stunt"),Num(B.AirRecord)+TEXT(" points"));
        Row(5,TEXT("Events completed"),Num(B.History.Num())+TEXT(" / ")+Num(G.BuiltInEvents));
        D.Text(TEXT("All vehicles and upgrades are available from the start."),X+25,Y+566,19,Ash);
        D.Text(TEXT("A / D    Back to championship standings"),X+25,Y+644,20,Mint);
        return;
    }
    D.Text(Cup.Description,X+25,Y+80,20,Ash,0,580);
    for(int I=0;I<Cup.Races.Num();++I) {
        const auto& C=G.Library.Events[Cup.Races[I]];
        float At=Y+130+I*42;
        auto Color=I==Cup.Round?Lemon:I<Cup.Round?Mint:Ash;
        D.Box(X+25,At,586,39,Dim(I==Cup.Round?Lemon:White,I==Cup.Round?.094f:.045f));
        D.Text(Num(I+1),X+38,At+10,18,Color);
        D.Text(C.Title,X+76,At+7,23,Color,0,297);
        D.Text(G.Fleet[G.Id(C.Vehicle)].Name,X+596,At+9,18,Color,1,200);
    }
    if(G.Online) {
        D.Text(TEXT("Private championship"),X+25,Y+384,28,Mint);
        D.Text(TEXT("Choose the field and rules in race setup. Each driver"),X+25,Y+435,20,White);
        D.Text(TEXT("can pick a new vehicle between rounds."),X+25,Y+465,20,White);
        D.Text(TEXT("First place earns 25 points, then 20, 16, 13, 11 and down."),X+25,Y+514,20,White,0,582);
        D.Text(TEXT("Grid positions rotate. The field locks when racing starts."),X+25,Y+553,20,Ash,0,582);
        D.Text(TEXT("This series lasts for the session."),X+25,Y+610,18,Ash);
        D.Text(TEXT("ENTER    Set up series"),X+611,Y+644,22,Lemon,1);
        return;
    }
    if(Cup.Round)Standings(D,Cup,X+25,Y+356,586);
    else {
        D.Text(TEXT("Series rules"),X+25,Y+384,28,Mint);
        D.Text(TEXT("Everyone drives the listed vehicle in factory trim."),X+25,Y+433,21,White);
        D.Text(TEXT("Grid positions rotate. Each round awards 15 / 12 / 10 / 8 / 6 / 4 / 2 / 1."),X+25,Y+472,20,White,0,585);
        D.Text(TEXT("Standings save at the flag. Trailing drivers rank by progress."),X+25,Y+511,20,White,0,585);
        D.Text(TEXT("You can leave between rounds and resume from this page."),X+25,Y+550,20,Ash,0,585);
    }
    D.Text(TEXT("A / D   Driver record"),X+25,Y+647,19,Mint);
    D.Text(Cup.Complete()?TEXT("ENTER   Race again"):Cup.Round?TEXT("ENTER   Resume"):TEXT("ENTER   Start series"),X+611,Y+644,22,Lemon,1);
}
void TourResults(FPage& D,FSession& G,float L,float Top,float Right) {
    auto& B=G.Career;
    if(B.Delta>0) {
        float At=Top+559;
        D.Box(L,At,401,104,Panel);
        D.Text(FString::Printf(TEXT("LEVEL %d     /     %s"),B.Level(),*B.Title()),L+17,At+10,19,Mint);
        D.Text(FString::Printf(TEXT("+%d XP"),B.Delta),L+382,At+9,22,Lemon,1);
        D.Bar(L+17,At+47,365,5,B.Progress(),Mint);
        D.Text(B.MedalLabel(B.LastMedal),L+17,At+67,21,White);
        if(B.Active())D.Text(Num(B.RoundReward)+TEXT(" SERIES PTS"),L+383,At+69,18,Lemon,1);
    }
    if(!B.Active())return;
    const auto& Cup=B.Cups[B.Running];
    float Y=Top+363;
    D.Box(Right,Y,478,351,Panel);
    D.Text(Cup.Title,Right+17,Y+12,26,White,0,301);
    D.Text(Cup.Complete()?TEXT("FINAL"):FString::Printf(TEXT("ROUND  %d / %d"),Cup.Round,Cup.Races.Num()),Right+456,Y+16,18,Lemon,1);
    Standings(D,Cup,Right+15,Y+63,448);
}
void EventBoard(FPage& D,FSession& G,const FCourse& C,float X,float Y) {
    if(!C.External.IsEmpty()||IsArena(C.Mode))return;
    auto& Book=G.Career;
    int Laps=C.Closed?(G.Opt.Laps?G.Opt.Laps:C.Laps):1;
    auto* Cards=Book.Tables.Find(Book.CardKey(C,Laps,G.GateRule,G.RecoveryRule));
    if(!Cards||Cards->IsEmpty())return;
    const int Count=FMath::Min(3,Cards->Num());
    D.Box(X,Y,631,37+Count*29,Panel);
    D.Text(FString::Printf(TEXT("YOUR BEST VEHICLES      /      %d LAP%s"),Laps,Laps==1?TEXT(""):TEXT("S")),X+24,Y+8,16,Mint);
    for(int I=0;I<Count;++I) {
        const auto& Entry=(*Cards)[I];
        const auto& Car=G.Fleet[G.Id(Entry.Vehicle)];
        FString Record=PointsMode(C.Mode)?Num(int(Entry.Value))+TEXT(" PTS"):C.Mode==EMode::Speed?Num(int(Entry.Value))+TEXT(" KM/H"):Time(Entry.Value);
        float Row=Y+32+I*29;
        D.Text(Num(I+1)+TEXT("    ")+Car.Name,X+24,Row,19,I?Ash:Lemon);
        D.Text(C.Mode==EMode::Intercept?(Entry.Flags&16?TEXT("RUNNER"):TEXT("PATROL")):Entry.Flags&1?TEXT("MANUAL"):TEXT("AUTO"),X+404,Row,16,Ash,1);
        D.Text(Record,X+607,Row,18,White,1);
    }
}
}
