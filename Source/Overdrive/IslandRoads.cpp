#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
void RouteShield(FCity& City,FVector C,FVector F,FColor Enamel,const TCHAR* Number)
{
    const FVector Across=Right(F);
    // Longitudinal distortion keeps the short route numbers legible from
    // the driver's seat. A desaturated border catches the headlights.
    const auto Layer=[&](double Scale,double Offset,FColor Hue)
    {
        const auto P=[&](double U,double V) {return C+(F*U+Across*V)*Scale+Up(Offset);};
        City.Quad(P(-2.43,-1.82),P(2.76,-1.82),P(2.76,1.82),P(-2.43,1.82),Hue,EMat::Road);
        City.RoadMask(P(-2.43,-1.82),1.,-2.,-2.);
        City.Tri(P(-2.43,-1.82),P(-2.43,1.82),P(-3.74,0.),Hue,EMat::Road);
    };
    const FColor Pale=RGB(0xD0D5CC);
    Layer(1.,0.,Pale);
    Layer(.88,.007,Enamel);
    City.Letters(C+Up(.019),Across,F*2.07,FVector::UpVector,Number,1.46,Pale,EMat::Matte);
}

void Junction(FCity& City,FVector Center,bool Box)
{
    const FColor Ivory=RGB(0xC6CFC8),Ochre=RGB(0xEBAD3F);
    if(Box)
    {
        // Sparse yellow cross hatching on the main freight approaches.
        const double Reach=10.87;
        const FVector C=Center+Up(.026);
        for(double S:{-1.,1.})
        {
            City.RoadLine(C+FVector(-Reach,Reach*S,0.),C+FVector(Reach,Reach*S,0.),.22,Ochre);
            City.RoadLine(C+FVector(Reach*S,-Reach,0.),C+FVector(Reach*S,Reach,0.),.22,Ochre);
            for(int32 I=-4;I<=4;++I)
            {
                const double Shift=I*Reach/5.,L=Reach-FMath::Abs(Shift);
                const FVector W(L,L*S,0.);
                const FVector O=C+FVector(Shift,-S*Shift,S*.003);
                City.RoadLine(O-W,O+W,.164,Ochre);
            }
        }
        return;
    }
    for(int32 I=0;I<4;++I)
    {
        const FVector F=Az(I*PI*.5),R=Right(F);
        const FVector Corner=Center+(R-F)*11.87+Up(.023);
        const auto P=[&](double J)
        {
            const double A=J*PI/12.;
            return Corner+(F*FMath::Sin(A)-R*FMath::Cos(A))*6.37;
        };
        for(int32 J=0;J<6;++J)
            City.RoadLine(P(J+.07),P(J+.62),.17,Ivory);
    }
}
}

// Tag the most recent road quad. UV1 selects the surface treatment while
// UV0 remains world-aligned across adjoining road sections.
void FCity::RoadMask(FVector Start,double Edge,double From,double To)
{
    if(!Owner) return;
    auto& V=Section(Start,EMat::Road).ProcVertexBuffer;
    V.Last(3).UV1=FVector2D(-Edge,From);
    V.Last(2).UV1=FVector2D(-Edge,To);
    V.Last(1).UV1=FVector2D(Edge,To);
    V.Last(0).UV1=FVector2D(Edge,From);
}

void FCity::RoadLine(FVector A,FVector B,double Width,FColor Hue)
{
    if(!Owner) return;
    const FVector R=Right(B-A).GetSafeNormal()*(Width*.5);
    Quad(A-R,B-R,B+R,A+R,Hue,EMat::Road);
    RoadMask(A-R,1.,-2.,-2.);
}

void FCity::Lane(const TArray<FVector>& Polyline,double Width,int32 Style)
{
    if(Polyline.Num()<2) return;
    Map.Roads.Add(Polyline);
    Map.RoadWidths.Add(float(Width));
    const bool Loop=Polyline[0].Equals(Polyline.Last());
    const bool bTrail=Style==4 || Style==7;
    const auto Side=[&](int32 I)
    {
        const int32 Last=Polyline.Num()-1;
        const FVector P=Polyline[I];
        const FVector A=(I>0 ? Polyline[I-1] : (Loop ? Polyline[Last-1] : P*2.-Polyline[1]));
        const FVector B=(I<Last ? Polyline[I+1] : (Loop ? Polyline[1] : P*2.-Polyline[Last-1]));
        const FVector V=Right(P-A).GetSafeNormal(),W=Right(B-P).GetSafeNormal();
        return (V+W)/FMath::Max(.1,1.+(V|W));
    };
    const FColor Asphalt=RGB(0x434952), White=RGB(0xDBE2E0), Amber=RGB(0xF8B636);
    FVector U=Side(0);
    const double Half=Width*.5;
    for(int32 I=1;I<Polyline.Num();++I)
    {
        const FVector A=Polyline[I-1],B=Polyline[I],V=Side(I);
        const FVector Left=A-U*Half,End=B-V*Half,Other=B+V*Half,Start=A+U*Half;
        D.Floor(Left,End,Other,Start,Style==7?ESurface::Gravel:bTrail?ESurface::Dirt:ESurface::Asphalt);
        Quad(Left,End,Other,Start,Style==7?RGB(0x9D978E):bTrail?RGB(0xBD8957):Asphalt,EMat::Road);
        if(bTrail) RoadMask(Left,Half,-1.,-1.);
        if(Owner&&!bTrail&&Style!=1)
        {
            // UV1.x counts lanes from the centre, UV1.y masks tyre marks through intersections.
            const double Count=Style==3 ? 3. : ((Style==5||Width<20.) ? 1.:2.);
            const double Edge=Half*Count/(Half-(Style==3 ? 1.5:1.));
            const double A0=Style==0 ? 2.:1.,B0=Style==0 ? 202.:1.;
            RoadMask(Left,Edge,A0,B0);
        }
        if(!Owner||Style==1||bTrail)
        {
            U=V;
            continue;
        }
        const double L=(B-A).Size();
        const double Clip=Style==0 ? 16.:0.;
        const auto Mark=[&](double From,double To,double Offset,double W,FColor Tint)
        {
            const FVector P=FMath::Lerp(A+U*Offset,B+V*Offset,From/L)+Up(.018);
            const FVector Q=FMath::Lerp(A+U*Offset,B+V*Offset,To/L)+Up(.018);
            RoadLine(P,Q,W,Tint);
        };
        for(double Sign:{-1.,1.})
        {
            if(Style!=5) Mark(Clip,L-Clip,Sign*.19,.16,Amber);
            Mark(Clip,L-Clip,Sign*(Half-.65),.22,White);
            if(Style==3)
            {
                Mark(Clip,L-Clip,Sign*(Half-.23),.38,RGB(0x2E343D));
                Mark(Clip,L-Clip,Sign*(Half-1.2),.18,RGB(0x9BA7AD));
            }
        }
        Detail=1;
        const int32 Lanes=Style==3 ? 3 : ((Style==5||Width<20.) ? 1:2);
        const double Sep=(Half-(Style==3 ? 1.5:1.))/Lanes;
        for(double T=Clip+1.8;T<L-Clip-2.;T+=10.)
            for(int32 K=1;K<Lanes;++K)
                for(double Sign:{-1.,1.})
                    Mark(T,FMath::Min(T+3.7,L-Clip),K*Sep*Sign,.19,White);
        const bool City=Style==0 && FMath::Abs((A.X+B.X)*.5)<810. && FMath::Abs((A.Y+B.Y)*.5)<611.;
        if(City)
            for(int32 K=0;K<2;++K)
            {
                const double M=K==0 ? 14.:L-14.;
                for(double O=-10.;O<10.5;O+=1.32)
                    Mark(M-1.45,M+1.45,O,.70,White);
                const double EndLine=K==0 ? M+2.35 : M-2.35;
                Mark(EndLine-.20,EndLine+.20,(K==0?-1.:1.)*Half*.5,Half-1.,White);
                // Indicate the through and turn lanes before the zebra crossing.
                const FVector F=(K?B-A:A-B).GetSafeNormal2D(),W=Right(F);
                const FVector Center=(K?B:A)-F*32.+Up(.022);
                const FVector Straight=Center+W*(Sep*.50),Outer=Center+W*(Sep*1.50);
                RoadLine(Straight-F*2.29,Straight+F*.82,.42,White);
                Tri(Straight+F*.79-W*.90,Straight+F*2.96,Straight+F*.79+W*.90,White);
                RoadLine(Outer-F*2.29,Outer+F*.5,.42,White);
                RoadLine(Outer+F*.31,Outer+F*.31+W*.93,.38,White);
                const FVector Turn=Outer+W*.81+F*.31;
                Tri(Turn+F*.77,Turn+W*1.39,Turn-F*.77,White);
                const FVector Block=(A+B)*.5;
                if(FMath::Abs(F.X)>.5)
                {
                    const FVector Sign=Block+F*17.3+W*(Sep*.5)+Up(.027);
                    const int32 Y=FMath::RoundToInt(Block.Y);
                    const int32 X=FMath::RoundToInt(Block.X);
                    if(Y==0) RouteShield(*this,Sign,F,RGB(0x246383),TEXT("A1"));
                    if(Y==-400&&(FMath::Abs(X)==100||FMath::Abs(X)==500))
                        RouteShield(*this,Sign,F,RGB(0x964937),TEXT("S2"));
                    if(Y==200&&FMath::Abs(X)==300)
                        RouteShield(*this,Sign,F,RGB(0x236E61),TEXT("M7"));
                    if(K&&FMath::Abs(Y)<500&&FMath::Abs(X)<791)
                    {
                        const bool Freight=Y==0&&FMath::Abs(X+100)==600;
                        if(Freight||(Y%400==0&&X<700)) Junction(*this,B,Freight);
                    }
                }
                if((FMath::Abs(Block.Y)<1.||FMath::Abs(Block.X)<1.)&&FMath::Abs(Center.X)<650.)
                {
                    const FVector Pivot=Straight-F*.52+Up(.005);
                    RoadLine(Pivot,Pivot-W*.75,.35,White);
                    const FVector Top=Pivot-W*.59;
                    Tri(Top-F*.78,Top-W*1.38,Top+F*.78,White);
                }
            }
        if(City||Style==3)
        {
            Detail=2;
            const FVector F=(B-A).GetSafeNormal2D();
            for(double T=Clip+7.;T<L-Clip-3.;T+=13.)
            {
                const FVector Stud=FMath::Lerp(A,B,T/L)+Up(.026);
                Box(Stud,FVector(.17,.16,.055),RGB(0xF2B336),EMat::Lamp,F);
            }
        }
        Detail=0;
        U=V;
    }
}

void FCity::Roads()
{
    for(int32 Y=-600;Y<=600;Y+=200)
    {
        TArray<FVector> P;
        const int32 Span=Y==0 ? 2600 : 800;
        for(int32 X=-Span;X<=Span;X+=200) P.Add(Flat(X,Y));
        Lane(P,24.,0);
    }
    for(int32 X=-800;X<=800;X+=200)
    {
        TArray<FVector> P;
        for(int32 Y=-800;Y<=600;Y+=200) P.Add(Flat(X,Y));
        Lane(P,24.,0);
    }

    TArray<FVector> Belt;
    const FVector Corners[4]={Flat(2320.,-520.),Flat(2320.,1520.),Flat(-2320.,1520.),Flat(-2320.,-520.)};
    for(int32 K=0;K<4;++K)
    {
        const FVector Dir=Az((K-1)*.5*PI);
        const FVector A=Corners[(K+3)%4]+Dir*280.,B=Corners[K]+Dir*280.;
        const int32 Pieces=K%2 ? 12 : 24;
        for(int32 J=0;J<Pieces;++J) Belt.Add(FMath::Lerp(A,B,double(J)/Pieces));
        for(int32 J=0;J<24;++J) Belt.Add(Corners[K]+Az((K-1+double(J)/24.)*.5*PI)*280.);
    }
    const FVector BeltStart=Belt[0];
    Belt.Add(BeltStart);
    Lane(Belt,32.,3);

    const auto Line=[&](FVector A,FVector B,double W=24.)
    {
        TArray<FVector> P;
        const int32 N=FMath::CeilToInt((B-A).Size()/200.);
        for(int32 J=0;J<=N;++J) P.Add(FMath::Lerp(A,B,double(J)/N));
        Lane(P,W,2);
    };
    Line(Flat(-2320,-600),Flat(-800,-600));
    Line(Flat(800,-600),Flat(2320,-600));
    Line(Flat(-2600,600),Flat(-800,600));
    Line(Flat(800,600),Flat(2600,600));
    Line(Flat(-800,600),Flat(-800,1800));
    Line(Flat(800,600),Flat(800,1800));
    Line(Flat(-2320,-800),Flat(-2320,-600));
    Line(Flat(2320,-800),Flat(2320,-600));
    for(double X:{-900.,900.}) Line(Flat(X,-600),Flat(X,600));
    for(double X:{-2500.,2500.}) Line(Flat(X,-740),Flat(X,600));

    // A cable-stayed span carries the uninterrupted southern straight across the inlet.
    Box(FVector(-1620,1800,3.4),FVector(440.,32.,1.1),RGB(0x999A92));
    for(double Y:{1782.,1818.})
    {
        for(double X:{-1790.,-1450.})
        {
            Solid(FVector(X,Y,25.),FVector(4.,3.,78.),RGB(0xD4D0BA));
            for(int32 J=-4;J<=4;++J)
            {
                if(J==0) continue;
                Pole(FVector(X,Y,61.-FMath::Abs(J)*4.),FVector(X+J*32.,Y,4.),.19,.19,RGB(0xD66B45),4);
            }
        }
    }
}
}
