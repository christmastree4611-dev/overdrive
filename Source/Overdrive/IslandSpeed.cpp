#include "IslandSpeed.h"
#include "IslandPrivate.h"

namespace OD
{
double FSpeedSector::Deck(double X)
{
    return 28.+34.*Aurora::Ramp(-2860.,-1190.,X)+6.*Aurora::Ramp(460.,1300.,X)
        -48.*Aurora::Ramp(1580.,2440.,X);
}

FVector FSpeedSector::Gate(bool EastEnd)
{
    const double X=EastEnd?East:West;
    return FVector(X,CenterY,Deck(X));
}

void FSpeedSector::Cancel()
{
    Primed=Supported=false;
    if(!Active) return;
    Active=false;
    Direction=0;
    Progress=Seconds=Average=ExitSpeed=0.f;
    Clock=Air=0.;
}

void FSpeedSector::Measure(const FVector& Pos,bool Grounded,float Dt)
{
    const bool OnLine=Dt>0.f&&Dt<=.25f&&Pos.X>West-80.&&Pos.X<East+80.&&
        FMath::Abs(Pos.Y-CenterY)<15.1&&FMath::Abs(Pos.Z-Deck(Pos.X))<2.05;
    if(!OnLine) { Cancel(); return; }
    const FVector Before=Previous;
    const bool HadGround=Supported;
    if(Primed&&FVector::DistSquared(Pos,Before)>FMath::Square(.9+450.*Dt)) Cancel();
    Previous=Pos;
    Supported=Grounded;
    if(!Primed) { Primed=true; return; }
    const double DX=Pos.X-Before.X;
    if(!Active)
    {
        if(!Grounded||!HadGround) return;
        const bool FromWest=Before.X<=West&&Pos.X>West;
        const bool FromEast=Before.X>=East&&Pos.X<East;
        if(!FromWest&&!FromEast) return;
        Direction=FromWest?1:-1;
        Active=true;
        // Count only the part of this step after the gate crossing.
        Clock=Dt*((Pos.X-(FromWest?West:East))/DX);
        Air=0.;
        ExitSpeed=0.f;
    }
    else
    {
        Clock+=Dt;
        Air=Grounded?0.:Air+Dt;
    }
    const double Along=Direction>0?Pos.X-West:East-Pos.X;
    if(Along<-.001||Air>.35) { Cancel(); return; }
    if(Along>=Length)
    {
        if(!Grounded || DX*Direction<=0.) { Cancel(); return; }
        Clock-=Dt*((Along-Length)/(DX*Direction));
        Active=false;
        ++Serial;
        ExitSpeed=float(3.6*FVector::Dist(Pos,Before)/Dt);
    }
    Progress=float(FMath::Clamp(Along,0.,Length));
    Seconds=float(Clock);
    Average=float(3.6*Progress/FMath::Max(Clock,.000001));
    if(!Active)
    {
        float& Record=Direction>0?BestEast:BestWest;
        Record=FMath::Max(Record,Average);
    }
}

void FIsland::ShowSector(const FSpeedSector& Result)
{
    if(!Data||Result.Active) return;
    Aurora::FBalance& Exhibit=Data->SpeedDisplays[2];
    const int32 East=FMath::Clamp(FMath::RoundToInt(Result.BestEast),0,9999);
    const int32 West=FMath::Clamp(FMath::RoundToInt(Result.BestWest),0,9999);
    if(Exhibit.Screen.IsValid()&&(Exhibit.Shown!=East||Exhibit.Record!=West))
    {
        Exhibit.Shown=East;
        Exhibit.Record=West;
        Exhibit.PaintDigits(East,West,1000);
    }
    for(int32 End=0;End<2;++End)
    {
        Aurora::FBalance& Screen=Data->SpeedDisplays[End];
        if(!Screen.Screen.IsValid()) continue;
        const int32 Record=FMath::Clamp(FMath::RoundToInt(End?Result.BestEast:Result.BestWest),0,9999);
        const bool Finished=Result.Serial>0 && Result.Direction==(End?1:-1);
        if(!Finished&&Screen.Shown>=0&&Screen.Record==Record) continue;
        const int32 Avg=Finished?FMath::Clamp(FMath::RoundToInt(Result.Average),0,9999):0;
        const int32 Exit=Finished?FMath::Clamp(FMath::RoundToInt(Result.ExitSpeed),0,9999):0;
        const int32 Both=Avg*10000+Exit;
        if(Both==Screen.Shown&&Screen.Record==Record) continue;
        Screen.Shown=Both;
        Screen.Record=Record;
        Screen.PaintDigits(Avg,Exit,1000,Record);
    }
}
}
