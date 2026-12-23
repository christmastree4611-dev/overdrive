#include "IslandWhitepine.h"

namespace OD::Aurora::Whitepine
{
namespace
{
struct FBuilder
{
    FCity& City;
    FIslandData& World;
    const FNetwork& Network;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Ink=RGB(0x1D3044),Blue=RGB(0x21619B),Slate=RGB(0x506278),Snow=RGB(0xD8E9F4);
    const FColor Red=RGB(0xEC4135),Mint=RGB(0x37FBC1),Amber=RGB(0xFFB331),White=RGB(0xFAF3DA);
    const FColor Timber=RGB(0xAB774F),Bark=RGB(0x754331),Ice=RGB(0x71BBDB),Steel=RGB(0x8B9DAA);
    explicit FBuilder(FCity& In,const FNetwork& Plan):City(In),World(In.D),Network(Plan){}

    void Powder(FVector A,FVector B,FVector C,FVector D,FColor Color,bool Frozen=false,bool Trail=false)
    {
        if(!City.Owner) return;
        City.bFrost=true;
        City.Quad(A,B,C,D,Color);
        auto& Buffer=City.Section(A,EMat::Matte).ProcVertexBuffer;
        const double Frost=Frozen?-1.:Trail?1.:0.;
        Buffer.Last(3).UV1=Buffer.Last(2).UV1=FVector2D(Trail?-10.:0.,Frost);
        Buffer.Last(1).UV1=Buffer.Last(0).UV1=FVector2D(Trail?10.:0.,Frost);
        City.bFrost=false;
    }

    void Basin()
    {
        // Intersect two lake ellipses using vertical strips. The shared
        // channel has one ice sheet, no seam or change in contact height.
        const auto Shoreline=[&](double X,double S)
        {
            const double A=1.-FMath::Square((X+3966.)/210.);
            const double B=1.-FMath::Square((X+3640.)/176.);
            const double P=A>=0.?-3686.+166.*S*FMath::Sqrt(A):-1.e6*S;
            const double Q=B>=0.?-3671.+134.*S*FMath::Sqrt(B):-1.e6*S;
            return FVector(X,S*FMath::Max(P*S,Q*S),IceZ+.033);
        };
        for(int32 I=1;I<=178;++I)
        {
            const double X=-4176.+4.*I;
            const FVector L=Shoreline(X-4.,-1.),M=Shoreline(X,-1.);
            const FVector N=Shoreline(X,1.),R=Shoreline(X-4.,1.);
            Powder(L,M,N,R,Ice,true);
            World.Floor(L,M,N,R,ESurface::Ice);
        }
        const FPass& Lap=Network.Roads[3];
        for(int32 J=1;J<Lap.Path.Num();++J)
        {
            const FVector A=Lap.Path[J-1]+Up(.061),B=Lap.Path[J]+Up(.061);
            for(double S:{-1.,1.})
            {
                const FVector L=A+Lap.RightEdge[J-1]*(S*12.53);
                const FVector R=B+Lap.RightEdge[J]*(S*12.53);
                if(A.Y> -3600.&&FMath::Abs(A.X+3970.)<29.) continue;
                const FColor Team=S<0.?Blue:Red;
                City.Stripe(L,R,.29,J%3?Team:White);
                if(J%8==0)
                {
                    const FVector P=R+Lap.RightEdge[J]*S*3.;
                    City.Loose(P,EProp::Guide,(B-A).GetSafeNormal(),TEXT(""),Team);
                }
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector P(-4005.+S*62.,-3678.,IceZ+.08);
            City.Ring(P,18.,.51,Blue,40);
            City.Ring(P,7.,.67,White,32);
            City.Ring(P,.10,2.58,Red,24);
        }
        City.Paint(FVector(-4005.,-3678.,IceZ+.08),-East,TEXT("WHITEPINE"),5.72,White);
    }

    void Abutment(FVector P,FVector Forward,bool Wood)
    {
        const double Low=World.Bed(P.X,P.Y),Height=P.Z-Low;
        if(Height<4.) return;
        const FVector R=Right(Forward);
        const FVector Base(P.X,P.Y,Low-.8);
        const double Tiers=FMath::CeilToInt(Height/15.);
        City.Solid(Base+Up(1.06),FVector(9.7,21.4,2.29),Slate,EMat::Matte,Forward);
        City.Box(P-Up(1.82),FVector(6.4,23.81,1.06),Wood?Bark:Steel,EMat::Matte,Forward,true);
        for(double S:{-1.,1.})
        {
            const FVector Top=P+R*(S*7.73)-Up(1.53),Bottom=Base+R*(S*8.66);
            City.Pole(Bottom,Top,Wood?1.26:2.64,Wood?.87:1.72,Wood?Bark:Steel,8);
            World.Wall((Bottom+Top)*.5,FVector(2.47,2.87,Height-1.44),Forward,false);
            if(!Wood) continue;
            for(int32 I=0;I<Tiers;++I)
            {
                const FVector A=FMath::Lerp(Bottom,Top,I/Tiers);
                const FVector B=FMath::Lerp(Base-R*(S*8.66),P-R*(S*7.73)-Up(1.53),(I+1.)/Tiers);
                City.Pole(A,B,.42,.41,Timber,5);
                City.Pole(A,A-R*S*17.38,.31,.31,Bark,5);
            }
        }
    }

    void Verge(FVector A,FVector B,FVector SideA,FVector SideB,int32 ID,int32 I,bool Span)
    {
        const FVector F=(B-A).GetSafeNormal2D();
        const FVector Mid=(A+B)*.5;
        const double L=FVector::Dist2D(A,B);
        const bool Wood=ID==2&&Span;
        const FColor Stain=Wood?Timber:Steel;
        if(!Span)
        {
            const double Margin=ID==0||ID==1?6.82:10.7;
            FVector U=A+SideA.GetSafeNormal2D()*Margin,V=B+SideB.GetSafeNormal2D()*Margin;
            U.Z=World.Bed(U.X,U.Y)-.025;
            V.Z=World.Bed(V.X,V.Y)-.025;
            Powder(A,B,V,U,Snow);
            World.Floor(A,B,V,U,ESurface::Snow);
        }
        else
        {
            City.Quad(A,B,B-Up(1.16),A-Up(1.16),Stain);
            City.Pole(A-Up(1.07),B-Up(1.07),.29,.29,Wood?Bark:Ink,5);
        }
        if(ID==4) return;
        if(ID==0&&Mid.Y> -2460.) return;
        if(ID==1&&I>Network.Roads[ID].Path.Num()-22) return;
        if(Network.Near(Mid,6.,ID)) return;
        if(!Span&&ID==2)
        {
            if(I%8==0) City.Loose(Mid+SideA*1.25,EProp::Guide,F,TEXT(""),Blue);
            return;
        }
        // Lower posts follow the exact banking of the steel edge. The wide
        // catch profile prevents a small hop from becoming a cliff departure.
        const FVector C=A+SideA*.23,D=B+SideB*.23;
        const double Rail=Span?1.28:.93;
        City.Quad(C+Up(.44),D+Up(.44),D+Up(Rail),C+Up(Rail),Wood?Timber:Slate);
        City.Pole(C+Up(Rail),D+Up(Rail),.114,.114,Wood?Bark:Steel,4,EMat::Metal);
        City.Pole(C-Up(.21),C+Up(Rail+.09),.136,.128,Stain,5);
        World.Wall((C+D)*.5+Up(.65),FVector(L+.25,.42,1.81+FMath::Abs(C.Z-D.Z)),F,false);
        if(I%3==0)
        {
            City.Box(C+Up(Rail+.128),FVector(.33,.32,.19),I%2?Amber:White,EMat::Lamp,F);
            if(I%12==0)
            {
                City.Pole(C+Up(Rail),C+Up(3.26),.087,.071,Red,5);
                City.Pole(C+Up(2.14),C+Up(2.69),.095,.094,White,5);
            }
        }
        if(SideA.Z>.108&&I%7==0)
        {
            City.Pole(Mid,Mid+Up(3.33),.095,.091,Steel,4);
            City.Board(Mid+Up(2.81),-F,2.48,1.67,
                       (SideA|Right(F))>0.?TEXT("<<"):TEXT(">>"),Ink,Amber);
        }
    }

    void RibbonRoad(int32 ID)
    {
        const FPass& R=Network.Roads[ID];
        const bool Trail=ID==2||ID==4;
        double SincePier=0.;
        for(int32 I=1;I<R.Path.Num();++I)
        {
            const FVector A=R.Path[I-1],B=R.Path[I],Mid=(A+B)*.5;
            const FVector F=(B-A).GetSafeNormal2D();
            const double S=Network.Length[ID][I];
            const bool Wood=ID==2&&S>397.&&S<711.;
            const bool Span=Wood||(ID==0&&S>33.&&S<634.);
            // Share the village carriageway instead of rendering coincident
            // surfaces for the approach, the pass and the rally route.
            if(((ID==0&&S>1100.)||(ID==1&&S<304.))&&Network.Nearest(Mid,2)<4.) continue;
            if(ID==4&&(Mid.Y> -3375.||Mid.Y< -3521.)) continue;
            const FVector U=R.RightEdge[I-1],V=R.RightEdge[I];
            const FVector L=A-U*R.Half,M=B-V*R.Half,N=B+V*R.Half,T=A+U*R.Half;
            const FVector Lift=Up(ID==1?.021:ID==0?.013:.003);
            if(Wood)
            {
                City.Quad(L,M,N,T,I%2?Timber:Shade(Timber,.91),EMat::Matte);
                for(int32 J=0;J<5;++J)
                {
                    const FVector X=FMath::Lerp(L,M,J*.2),Y=FMath::Lerp(T,N,J*.2);
                    City.Stripe(X+Up(.022),Y+Up(.022),.053,Bark);
                }
            }
            else if(Trail) Powder(L+Lift,M+Lift,N+Lift,T+Lift,Snow,false,true);
            else
            {
                City.Quad(L+Lift,M+Lift,N+Lift,T+Lift,ID==0?RGB(0x52616C):RGB(0x3A4853),EMat::Road);
                if(City.Owner) City.RoadMask(L+Lift,R.Half,-1.,-1.);
                if(ID!=0||I>5)
                {
                    for(double D:{-1.,1.})
                    {
                        if(I%3) City.Stripe(A+U*(D*.21)+Up(.049),B+V*(D*.21)+Up(.049),.14,Amber);
                        const FVector P=A+U*(D*(R.Half-.56)),Q=B+V*(D*(R.Half-.56));
                        City.Stripe(P+Up(.041),Q+Up(.041),.205,White);
                        if(FMath::Abs(U.Z)>.103)
                            City.Stripe(P+Up(.062),Q+Up(.062),.82,I%2?White:Red);
                    }
                }
            }
            World.BankedFloor(L,M,N,T,Wood?ESurface::Gravel:R.Material);
            if(Span)
            {
                City.Quad(L-Up(1.16),T-Up(1.16),N-Up(1.16),M-Up(1.16),Wood?Bark:Slate);
                SincePier+=FVector::Dist2D(A,B);
                if(SincePier>(Wood?57.:79.))
                {
                    Abutment(A,F,Wood);
                    SincePier=0.;
                }
                if(Wood&&I%6==0)
                {
                    const FVector Height=Up(8.91);
                    for(double K:{-1.,1.})
                    {
                        const FVector Toe=A+U*(K*11.83);
                        City.Pole(Toe,Toe+Height,.37,.32,Bark,6);
                        City.Pole(Toe+Up(5.12),Toe+Height-U*K*3.82,.18,.19,Timber,5);
                    }
                    City.Pole(L+Height,T+Height,.39,.39,Timber,6);
                    City.Box(A+Height-Up(.43),FVector(5.65,.28,.19),Amber,EMat::Lamp,Right(F));
                    World.Wall(A+Height,FVector(.62,24.,.89),F,false);
                }
            }
            Verge(L,M,-U,-V,ID,I,Span);
            Verge(T,N,U,V,ID,I,Span);
        }
    }
};
}

void Roads(FCity& City,const FNetwork& Network)
{
    FBuilder Set(City,Network);
    Set.Basin();
    for(int32 ID:{0,1,2,4}) Set.RibbonRoad(ID);
}
}
