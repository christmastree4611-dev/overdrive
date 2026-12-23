#include "RaceRadar.h"
#include "DashShared.h"
#include "Navigation.h"

namespace OD::Dash {
void RaceRadar(FPage& D,FSession& Game,FRacer& R) {
    constexpr double L=24.,W=232.,H=164.,Right=L+W;
    const double Top=D.Ht-191.,Bottom=Top+H;
    const FVector2D Center(L+W*.5,Top+H*.79);
    const auto& S=R.S;
    const auto& Route=Game.Route;
    const FVector Origin=R.Foot.Active?R.Foot.Pos:S.Pos;
    const double Scale=R.Foot.Active?1.12:FMath::Clamp(.405-S.Speed*.002,.14,.35);
    const double Angle=FMath::DegreesToRadians(R.Foot.Active?double(R.Foot.Heading):S.Rot.Rotator().Yaw);
    const double C=FMath::Cos(Angle),Sn=FMath::Sin(Angle);
    auto Project=[&](const FVector& P){
        const double X=P.X-Origin.X,Y=P.Y-Origin.Y;
        return Center+FVector2D((Y*C-X*Sn)*Scale,-(X*C+Y*Sn)*Scale*.78);
    };
    auto Inside=[&](FVector2D P,double Margin){
        return P.X>L+Margin&&P.X<Right-Margin&&P.Y>Top+Margin&&P.Y<Bottom-Margin;
    };
    // Clamp by bearing to the edge, rather than clamping each coordinate separately.
    auto Pin=[&](FVector2D P,double Margin){
        const auto V=P-Center;
        const double Ratio=FMath::Max3(1.,FMath::Abs(V.X)/(W*.5-Margin),
            FMath::Abs(V.Y)/((V.Y<0.?Center.Y-Top:Bottom-Center.Y)-Margin));
        return Center+V/Ratio;
    };
    const FLinearColor Black(.003,.004,.005,.98),Blue(.05,.57,1.),Red(.96,.018,.027);
    D.Box(L,Top,W,H,FLinearColor(.032,.037,.039,.51));
    struct FStroke{FVector2D A,B;float Width;FLinearColor Tint;};
    TArray<FStroke,TInlineAllocator<256>> Lines;
    auto Segment=[&](FVector2D A,FVector2D B,float Width,FLinearColor Color) {
        const double Margin=Width*.5+1.;
        const auto Delta=B-A;
        double Lo=0.,Hi=1.;
        for(int Axis=0;Axis<2;++Axis){
            const double Min=(Axis?Top:L)+Margin,Max=(Axis?Bottom:Right)-Margin;
            if(FMath::Abs(Delta[Axis])<.0001){if(A[Axis]<Min||A[Axis]>Max)return;continue;}
            double NearT=(Min-A[Axis])/Delta[Axis],FarT=(Max-A[Axis])/Delta[Axis];
            if(NearT>FarT)Swap(NearT,FarT);
            Lo=FMath::Max(Lo,NearT);Hi=FMath::Min(Hi,FarT);
            if(Hi<=Lo)return;
        }
        Lines.Add({A+Delta*Lo,A+Delta*Hi,Width,Color});
    };
    auto Flush=[&](){
        // Two passes keep the casing outside the junctions.
        for(int Pass=0;Pass<2;++Pass)for(const auto& Line:Lines)
            D.Line(Line.A.X,Line.A.Y,Line.B.X,Line.B.Y,Pass?Line.Tint:Dim(Black,.58f),Line.Width+(Pass?0.f:1.8f));
        Lines.Reset();
    };
    const bool Sky=Game.Race&&Route.Returns&&Route.Returns->Sky;
    const double Radius=208./Scale;
    for(int Index=0;Index<Game.Island.Roads.Num();++Index) {
        // The Bay circuits retrace the street grid and should not be inked twice.
        if(Index==131||Index==132||Index==133||Index==137||Index==138)continue;
        const auto& Road=Game.Island.Roads[Index];
        if(Road.Num()<2)continue;
        const float Width=FMath::Clamp(float(Game.Island.RoadWidths[Index]*Scale),3.1f,9.f);
        FVector A=Road[0];
        for(int I=1;I<Road.Num();++I) {
            const auto& B=Road[I];
            // Reject remote road samples before rotation or clipping. Preserve long crossing segments.
            if(!((A.X<Origin.X-Radius&&B.X<Origin.X-Radius)||(A.X>Origin.X+Radius&&B.X>Origin.X+Radius)||
                 (A.Y<Origin.Y-Radius&&B.Y<Origin.Y-Radius)||(A.Y>Origin.Y+Radius&&B.Y>Origin.Y+Radius))) {
                if(I+1<Road.Num()&&FVector::DistSquared2D(A,B)*Scale*Scale<30.)continue;
                Segment(Project(A),Project(B),Width,FLinearColor(.59,.585,.55,Sky?.48:.73));
            }
            A=B;
        }
    }
    Flush();
    auto Dot=[&](FVector2D P,double Size,FLinearColor Color) {
        D.Box(P.X-Size,P.Y-Size*.51,Size*2,Size*1.02,Color);
        D.Box(P.X-Size*.81,P.Y-Size*.81,Size*1.62,Size*1.62,Color);
        D.Box(P.X-Size*.51,P.Y-Size,Size*1.02,Size*2,Color);
    };
    if(!Game.Race&&Game.Nav) {
        for(const auto& Event:Game.Library.Events) {
            if(Event.Gates.IsEmpty()||FMath::Abs(Event.Gates[0].P.Z-Origin.Z)>50.)continue;
            auto P=Project(Event.Gates[0].P);
            if(Inside(P,5.)){Dot(P,4.,Black);Dot(P,2.65,Event.Group==EEvent::Rally?Hot:Blue);}
        }
        if(Game.Nav->Active) {
            const auto& Path=Game.Nav->Line;
            for(int I=1;I<Path.Num();++I)Segment(Project(Path[I-1]),Project(Path[I]),3.f,Mint);
            Flush();
            auto P=Pin(Project(Game.Nav->Target),8.);
            Dot(P,7.,Black);Dot(P,5.,Mint);Dot(P,2.3,Black);
        }
    }
    FVector2D GatePin(-1000.,-1000.);
    if(Game.Race) {
        const auto& View=Game.CourseFor(R);
        if(Route.Rival) {
            const auto& Other=(&View==&Route)?Route.Rival->Gates:Route.Gates;
            for(int K=1;K<Other.Num();++K)Segment(Project(Other[K-1].P),Project(Other[K].P),2.f,Hot);
        }
        const auto& Gates=View.Gates;
        const int Part=View.Stage(R.Next),Stride=View.LegSize(),Leg=View.Leg(R.Next);
        const int Begin=View.StageStarts.IsEmpty()?(Leg-1)*Stride:View.StageStarts[Part];
        const int End=Stride?Leg*Stride:View.StageEnd(Part);
        for(int K=Begin+1;K<=End&&K<Gates.Num();++K)
            Segment(Project(Gates[K-1].P),Project(Gates[K].P),Sky?6.f:3.f,
                K>=R.Next?FLinearColor(.55,.88,1.):FLinearColor(.42,.43,.42));
        Flush();
        if(!R.Done&&Gates.IsValidIndex(R.Next)) {
            GatePin=Pin(Project(Gates[R.Next].P),10.);
            const auto V=GatePin-Center;
            if(V.SizeSquared()<18.*18.)GatePin=Center+(V.IsNearlyZero()?FVector2D(0,-18):V.GetSafeNormal()*18.);
        }
        if(Route.Mode==EMode::Metro) {
            const auto P=Project(Game.TransitPosition(FMath::Min(Game.ArrivalTime(),Game.Elapsed)));
            if(Inside(P,8.)) {
                D.Box(P.X-7,P.Y-7,14,14,Black);
                D.Box(P.X-5,P.Y-5,10,10,Game.ExpressLine()?Hot:Mint);
            }
        }
    }
    for(const auto& Rival:Game.Racers)if(&Rival!=&R&&!Rival.Out){
        auto P=Project(Rival.Foot.Active?Rival.Foot.Pos:Rival.S.Pos);
        if(Inside(P,5.)){
            const auto Offset=P-Center;
            if(Offset.SizeSquared()<12.*12.)P=Center+Offset.GetSafeNormal()*12.;
            Dot(P,4.6,Black);Dot(P,3.2,Blue);
        }
    }
    if(R.Foot.Active) {
        const auto P=Project(S.Pos);
        if(Inside(P,6.)){D.Box(P.X-5,P.Y-4,10,8,Black);D.Box(P.X-4,P.Y-3,8,6,White);}
    }
    if(Inside(GatePin,8.)){Dot(GatePin,8.,Black);Dot(GatePin,6.5,Red);}
    auto N=Pin(Center+FVector2D(-C,Sn*.78)*500.,10.);
    if((GatePin-N).SizeSquared()<18.*18.) {
        if(N.Y<Top+12.||N.Y>Bottom-12.)N.X+=N.X<Center.X?20.:-20.;
        else N.Y+=N.Y<Top+H*.5?20.:-20.;
    }
    Dot(N,8.5,Black);D.Text(TEXT("N"),N.X,N.Y-7.5,15,White,.5);
    // Nose and recessed tail distinguish the controlled vehicle even in a packed grid.
    for(int Pass=0;Pass<2;++Pass) {
        const double Size=Pass?6.:8.;
        for(int I=0;I<=8;++I) {
            const float Offset=Size*I/8.;
            for(int Sign:{-1,1})D.Line(Center.X+Offset*Sign,Center.Y-Size+2.*Offset,
                Center.X+Offset*Sign,Center.Y+Size*.42+.58*Offset,Pass?White:Black,1.65);
        }
    }
}
}
