#include "DashShared.h"
#include "LapBook.h"
namespace OD {
namespace {
FString SectionTime(float Seconds) {
    return Seconds>0?FString::Printf(TEXT("%.3f"),Seconds):FString(TEXT("--.---"));
}
}
void FSession::LapHUD(AODHUD& H,UCanvas* Canvas) {
    if(!Splits||Me().Done||Count>0||Me().Stint.InLane()||FinalTiming())return;
    using namespace Dash;
    FPage D(H,Canvas);
    const auto& B=*Splits;
    const auto& R=Me();
    const float Clock=Elapsed-R.LapStart;
    const float M=D.W*.5f,X=M-306,Y=39;
    const float Right=M+95,W=211;
    const bool Closing=Clock<3.6f&&B.History.Num()>0;
    const auto& Lap=Closing?B.History.Last():B.Current;
    D.Box(X,Y,W,74,Panel);D.Box(Right,Y,W,74,Panel);
    D.Text(Closing?TEXT("LAST LAP"):HotLap()?TEXT("FLYING LAP"):TEXT("LAP TIME"),X+15,Y+9,16,Ash);
    D.Text(Time(Closing?Lap.Time:Clock),X+14,Y+29,33,Lap.Clean?White:Hot,0,183);
    for(int I=0;I<3;++I) {
        const bool Set=Lap.Section[I]>0;
        const auto Tint=!Lap.Clean?Hot:!Set?Dim(Ash,.24f):(Lap.Improved&(1<<I))?Mint:Lemon;
        D.Box(X+I*71,Y+70,69,4,Tint);
    }
    const bool JustSplit=B.Sector>0&&Clock-B.At<2.6f;
    const float Gap=JustSplit?B.Change:B.Delta;
    const auto Color=Gap<=0?Mint:Hot;
    if(!B.Current.Clean) {
        D.Text(TEXT("LAP INVALID"),Right+16,Y+10,19,Hot);
        D.Text(TEXT("Next lap counts"),Right+16,Y+37,19,White);
    } else if(B.Ready&&(!Closing||!B.History.Last().Clean)) {
        D.Text(JustSplit?FString::Printf(TEXT("SECTOR %d"),B.Sector):TEXT("DELTA"),Right+15,Y+9,16,Ash);
        D.Text(FString::Printf(TEXT("%+.3f"),Gap),Right+14,Y+29,32,Color,0,183);
        D.Box(Right+5,Y+69,201,3,Dim(White,.14));
        const float Span=FMath::Clamp(Gap*48,-100.f,100.f);
        D.Box(Right+105+FMath::Min(Span,0.f),Y+69,FMath::Max(1.f,FMath::Abs(Span)),3,Color);
    } else {
        D.Text(B.Best.Time>0?TEXT("BEST LAP"):JustSplit?FString::Printf(TEXT("SECTOR %d"),B.Sector):TEXT("REFERENCE"),Right+15,Y+9,16,Ash);
        if(B.Best.Time>0)D.Text(Time(B.Best.Time),Right+14,Y+29,31,Mint,0,183);
        else if(JustSplit)D.Text(SectionTime(B.Recent),Right+14,Y+29,31,Mint);
        else D.Text(TEXT("Set a clean lap"),Right+15,Y+35,22,White,0,181);
    }
}
void FSession::LapResults(AODHUD& H,UCanvas* Canvas,float X,float Y) {
    using namespace Dash;
    FPage D(H,Canvas);
    const auto& B=*Splits;
    const int CountRows=B.History.Num();
    const int First=FMath::Clamp(CountRows-12-B.Scroll,0,FMath::Max(0,CountRows-12));
    const int Visible=FMath::Min(12,CountRows-First);
    const float W=625,Ht=229+Visible*34;
    D.Box(X,Y,W,Ht,Panel);D.Box(X,Y,W,4,Mint);
    D.Text(HotLap()?TEXT("HOT LAPS"):TEXT("LAP TIMES"),X+20,Y+18,26,White);
    D.Text(Me().V.Name.ToUpper(),X+W-20,Y+23,18,Ash,1,291);
    D.Text(TEXT("BEST"),X+20,Y+68,17,Ash);
    D.Text(B.Best.Time?Time(B.Best.Time):FString(TEXT("--:--.---")),X+84,Y+60,28,Mint);
    const float Ideal=B.Purple[0]+B.Purple[1]+B.Purple[2];
    D.Text(TEXT("IDEAL"),X+337,Y+68,17,Ash);
    D.Text(Ideal>0?Time(Ideal):FString(TEXT("--:--.---")),X+W-20,Y+60,28,Lemon,1);
    const float Header=Y+114;
    D.Box(X+12,Header-6,W-24,30,Dim(White,.08));
    D.Text(TEXT("LAP"),X+21,Header,16,Ash);
    for(int K=0;K<3;++K)D.Text(TEXT("S")+Num(K+1),X+198+K*97,Header,16,Ash,1);
    D.Text(TEXT("TIME"),X+W-20,Header,16,Ash,1);
    for(int J=0;J<Visible;++J) {
        int I=J+First;
        auto& Row=B.History[I];
        const float Top=Header+37+J*34;
        const bool Fast=Row.Clean&&Row.Time==Me().BestLap;
        if(Fast){D.Box(X+13,Top-5,W-26,32,Dim(Mint,.095f));D.Box(X+13,Top-5,4,32,Mint);}
        D.Text(Num(I+1),X+24,Top,19,Row.Clean?White:Hot);
        if(Row.Tyre>=0)D.Text(FString(FStint::Name(Row.Tyre)).Left(1),X+71,Top,18,Ash);
        for(int K=0;K<3;++K) {
            const auto Tint=Row.Clean?(Row.Section[K]==B.Purple[K]?Mint:Row.Improved&(1<<K)?Lemon:White):Ash;
            D.Text(SectionTime(Row.Section[K]),X+198+K*97,Top,18,Tint,1,89);
        }
        D.Text(Row.Clean?Time(Row.Time):FString(TEXT("INVALID")),X+W-20,Top,20,!Row.Clean?Hot:Fast?Mint:White,1,151);
    }
    D.Text(TEXT("Ideal combines your fastest clean sectors."),X+20,Y+Ht-64,17,Ash);
    FString Help=Qualifying?(OnPad?TEXT("X    Starting grid"):TEXT("Tab    Starting grid")):(OnPad?TEXT("X    Standings"):TEXT("Tab    Standings"));
    if(CountRows>12)Help+=OnPad?TEXT("        LB / RB    Scroll"):TEXT("        PgUp / PgDn    Scroll");
    D.Text(Help,X+20,Y+Ht-34,17,Mint,0,W-40);
}
}
