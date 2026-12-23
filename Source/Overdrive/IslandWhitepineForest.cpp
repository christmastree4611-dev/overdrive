#include "IslandWhitepine.h"

namespace OD::Aurora::Whitepine
{
namespace
{
struct FTimberline
{
    FCity& City;
    FIslandData& World;
    const FNetwork& Network;
    FRandomStream Seed{498033};
    const FColor Spruce=RGB(0x24504C),ShadeSnow=RGB(0xB5D1EA),Snow=RGB(0xE3EEF7);
    const FColor Stone=RGB(0x425469),Coal=RGB(0x1D3247),Pine=RGB(0x754938),Red=RGB(0xC3362E);
    const FColor Blue=RGB(0x205A8A),Ice=RGB(0x7BC0D5),Gold=RGB(0xFFBA41),White=RGB(0xFAF3D8);
    explicit FTimberline(FCity& In,const FNetwork& Map):City(In),World(In.D),Network(Map){}

    void Fir(FVector P,double H,FColor Color,bool Solid)
    {
        const double Angle=Seed.FRandRange(0.f,6.28f);
        const FVector Lean=Az(Angle)*(.034*H);
        City.Pole(P-Up(.98),P+Up(.68*H)+Lean,H*.031,H*.016,Pine,5);
        if(Solid) World.Wall(P+Up(H*.27),FVector(H*.041,H*.041,H*.61),FVector::ForwardVector,false);
        const FColor Frost=Mix(ShadeSnow,Snow,Seed.FRandRange(.03f,1.f));
        if(!City.Owner) return;
        // Share the windward lean across the crown. Each whorl has fewer
        // boughs than the last, with exposed tips below the snow pillows.
        const double Spread=.99+.133*FMath::Sin(Angle*8.);
        const double Lift=.037*FMath::Cos(Angle*3.);
        for(int32 J=0;J<4;++J)
        {
            const int32 Count=8-J;
            const double Y=.151+J*.179+Lift*(1.-J*.24);
            const double Radius=Spread*H*(.231-.041*J);
            const FVector Hub=P+Up(H*Y)+Lean*Y;
            const double TopY=J==3?1.:Y+.334;
            const FVector Top=P+Up(H*TopY)+Lean*TopY;
            const double Cut=2.*PI/Count;
            const double Turn=Angle+J*2.419;
            const auto Fork=[&](int32 I)
            {
                const double A=Turn+Cut*I;
                const double Depth=Radius*(.72+.092*FMath::Sin(A*3.));
                return Hub+Az(A)*Depth+Up(Radius*(.29+.119*FMath::Cos(A*4.)));
            };
            FVector Last=Fork(0);
            for(int32 I=0;I<Count;++I)
            {
                const double A=Turn+Cut*(I+.5);
                const FVector B=Fork(I+1);
                const double R=Radius*(1.+.155*FMath::Cos(A*3.+Angle));
                const FVector Tip=Hub+Az(A)*R-Up(Radius*(.026+.077*FMath::Sin(A*7.)));
                const FVector Edge=Tip+Up(R*.229)-Az(A)*(.029*R);
                const double ShadeK=.89+.09*FMath::Sin(Angle+I*3.1)+J*.026;
                const FColor Bough=Shade(Color,ShadeK);
                const FColor Pack=Shade(Frost,ShadeK);
                City.Tri(Last,Edge,Top,Pack);
                City.Tri(Edge,B,Top,Mix(Pack,Snow,.32));
                City.Tri(Last,Tip,Edge,Bough);
                City.Tri(Edge,Tip,B,Shade(Bough,.81));
                if(J==0) City.Tri(Last,B,Tip,Shade(Bough,.61));
                Last=B;
            }
        }
        if(H<10.9) return;
        const int32 Save=City.Detail;
        City.Detail=2;
        const FVector Drift=P+Up(.36);
        for(int32 I=0;I<6;++I)
        {
            const auto Foot=[&](int32 K)
            {
                const FVector V=P+Az(Angle+K*PI/3.)*(H*.093);
                return FVector(V.X,V.Y,World.Bed(V.X,V.Y)-.031);
            };
            City.Tri(Drift,Foot(I),Foot(I+1),I%2?Frost:Snow);
        }
        City.Detail=Save;
    }

    bool Vacant(FVector P) const
    {
        if(P.Z<48.||P.Z>508.||Shore(P.X,P.Y)<1.08) return false;
        if(P.X> -4160.&&P.X< -3610.&&P.Y> -3472.&&P.Y< -3236.) return false;
        if(P.X> -4560.&&P.Y< -3870.&&P.X< -4295.) return false;
        const FVector Along=FChairlift::Stop(1)-FChairlift::Stop(0);
        const double T=FMath::Clamp(((P-FChairlift::Stop(0))|Along.GetSafeNormal2D())/Along.Size2D(),0.,1.);
        if(FVector::DistSquared2D(P,FChairlift::Stop(0)+Along*T)<23.*23.) return false;
        return !Network.Near(P,12.);
    }

    void Forest()
    {
        // Stand density falls off toward exposed rock. Keep a clean snow
        // verge, a clear sightline along the lift and an open rim on the ice.
        const FColor Greens[]={Spruce,RGB(0x204747),RGB(0x3B6455),RGB(0x30505A)};
        TSet<FIntPoint> Occupied;
        for(int32 Group=0;Group<196;++Group)
        {
            const FVector Origin(Seed.FRandRange(-5240.f,-3400.f),Seed.FRandRange(-4050.f,-2800.f),0.);
            const FColor Leaves=Greens[Group%4];
            for(int32 J=0;J<15;++J)
            {
                const double Angle=Seed.FRandRange(0.f,6.29f),R=Seed.FRandRange(3.f,105.f);
                FVector P=Origin+Az(Angle)*R,N;
                P.Z=World.Bed(P.X,P.Y,&N);
                if(P.Y> -2770.||P.X> -3370.||N.Z<.51||!Vacant(P)) continue;
                const FIntPoint Cell(FMath::FloorToInt(P.X/10.),FMath::FloorToInt(P.Y/10.));
                if(Occupied.Contains(Cell)) continue;
                Occupied.Add(Cell);
                const double Exposure=Ramp(358.,490.,P.Z);
                if(N.Z<.69||Exposure>Seed.FRand())
                {
                    if(Group%3||N.Z<.56) continue;
                    const double Size=Seed.FRandRange(3.4f,7.7f);
                    City.Boulder(P,Size,false);
                }
                else
                {
                    const double H=Seed.FRandRange(6.3f,18.8f)*(1.-.31*Exposure);
                    Fir(P,H,Leaves,H>9.);
                }
            }
        }
        for(double X:{-4114.,-4003.,-3941.,-3865.,-3804.,-3721.})
        {
            const FVector A(X,-3446.,World.Bed(X,-3446.));
            Fir(A,10.84,Spruce,true);
        }
    }

    void Fjord()
    {
        // The stream is a second frozen surface beneath the timber trestle.
        // It follows the ravine and naturally disappears under its rocky rim.
        const auto Edge=[&](int32 I,double Side)
        {
            const double V=I*.1;
            return FVector(-4233.+Side*(52.+12.*FMath::Cos(V))+.071*I,
                           -3497.-I*6.,88.57);
        };
        for(int32 I=0;I<61;++I)
        {
            const FVector A=Edge(I,-1.),B=Edge(I+1,-1.),C=Edge(I+1,1.),D=Edge(I,1.);
            if(City.Owner)
            {
                City.bFrost=true;
                City.Quad(A,B,C,D,Ice);
                auto& V=City.Section(A,EMat::Matte).ProcVertexBuffer;
                for(int32 K=0;K<4;++K) V.Last(K).UV1=FVector2D(0.,-1.);
                City.bFrost=false;
            }
            World.Floor(A,B,C,D,ESurface::Ice);
        }
    }

    void Markers()
    {
        const auto Gantry=[&](int32 ID,int32 Step,const TCHAR* Heading,const TCHAR* Reverse,FColor Team)
        {
            const FPass& Route=Network.Roads[ID];
            const FVector P=Route.Path[Step],F=(Route.Path[Step+1]-Route.Path[Step-1]).GetSafeNormal2D();
            const FVector R=Right(F);
            const double W=Route.Half+1.12;
            const FVector Top=P+Up(10.67);
            for(double Sign:{-1.,1.})
            {
                const FVector A=P+R*(W*Sign);
                City.Solid(A+Up(4.5),FVector(.78,.89,12.),Pine,EMat::Matte,F,false);
                City.Box(A+Up(3.73),FVector(.96,1.13,1.31),Team,EMat::Matte,F);
                City.Box(A+Up(5.38),FVector(.89,1.06,.47),Gold,EMat::Lamp,F);
                City.Pole(A+Up(6.2),A-R*(Sign*4.17)+Up(9.61),.21,.21,Pine,6);
            }
            City.Solid(Top,FVector(2.*W+2.,1.18,2.92),Pine,EMat::Matte,R,false);
            City.Box(Top+Up(1.53),FVector(2.*W+2.46,1.73,.37),Snow,EMat::Matte,R);
            City.Board(Top-F*.67,-F,2.*W+.54,2.68,Heading,Team,White);
            City.Board(Top+F*.67,F,2.*W+.54,2.68,Reverse,Team,White);
            if(City.Owner) World.StreetLight(Top-Up(1.73),White,470.f,24.f);
        };
        Gantry(0,45,TEXT("WHITEPINE"),TEXT("NORTH SOUND"),Blue);
        Gantry(1,76,TEXT("SUMMIT   6 KM"),TEXT("WHITEPINE"),Red);
        Gantry(1,778,TEXT("SNOWLINE"),TEXT("VALLEY   4 KM"),Blue);
        Gantry(1,1071,TEXT("555 M"),TEXT("SLOW   /   8%"),Red);
        Gantry(2,166,TEXT("GLACIER GP"),TEXT("TRESTLE"),Blue);
        const FPass& Pass=Network.Roads[1];
        for(int32 I=100;I<1050;I+=43)
        {
            const FVector P=Pass.Path[I],F=(Pass.Path[I+1]-Pass.Path[I-1]).GetSafeNormal2D();
            const FVector C=P+Pass.RightEdge[I]*(Pass.Half+2.62);
            City.Pole(C-Up(1.91),C+Up(4.26),.089,.083,Coal,5);
            const FString Alt=FString::Printf(TEXT("%d M"),FMath::RoundToInt(P.Z));
            City.Board(C+Up(3.66),-F,5.19,1.81,*Alt,Blue,White);
            City.Board(C+Up(3.66)+F*.29,F,5.19,1.81,*Alt,Red,White);
        }
        for(int32 I=0;I<=2;++I)
        {
            const FPass& Route=Network.Roads[I];
            for(int32 J=17;J<Route.Path.Num()-33;J+=33)
            {
                if(I==0&&J<66) continue;
                const FVector P=Route.Path[J];
                if(Network.Near(P,9.,I)) continue;
                const double Sign=J%2?1.:-1.;
                const FVector Side=Route.RightEdge[J]*Sign;
                const FVector Pole=P+Side*(Route.Half+1.47);
                City.Pole(Pole-Up(2.46),Pole+Up(7.23),.16,.091,Coal,6);
                City.Pole(Pole+Up(7.09),Pole+Up(7.91)-Side*2.08,.106,.091,Coal,5);
                const FVector Point=Pole+Up(7.87)-Side*2.11;
                City.Box(Point,FVector(.84,.66,.31),White,EMat::Lamp);
                if(City.Owner) World.StreetLight(Point-Up(.26),White,291.f,16.f);
            }
        }
    }
};
}

void Timberline(FCity& City,const FNetwork& Network)
{
    FTimberline Valley(City,Network);
    Valley.Fjord();
    Valley.Forest();
    Valley.Markers();
}
}
