#include "IslandBelvederePrivate.h"
#include "IslandCanopy.h"

namespace OD::Aurora::Belvedere
{
namespace
{
struct FGuide
{
    FDowns& V;
    FCity& City;
    FIslandData& Land;
    const FColor Parchment=RGB(0xFFEEBF),Ochre=RGB(0xF5B341),Enamel=RGB(0x124C3D);
    const FColor Metal=RGB(0x5A635D),Graphite=RGB(0x303D43),Coral=RGB(0xCD472C),Ivory=RGB(0xFFF2D8);

    void Lamp(FVector Foot,FVector In,double Height,FColor Tint)
    {
        if(!City.Owner) return;
        const FVector Tip=Foot+Up(Height),Arm=Tip+In*3.71+Up(.88);
        City.Pole(Foot-Up(3.17),Tip,.142,.108,Graphite,6);
        City.Pole(Foot+Up(1.72),Foot+Up(2.07),.246,.244,V.Gold,6,EMat::Metal);
        City.Pole(Tip,Arm,.116,.078,Graphite,5);
        City.Pole(Tip-Up(1.15),Arm-In*.721,.066,.061,Metal,4);
        City.Box(Arm,FVector(1.84,.92,.319),Metal,EMat::Metal,In,true);
        City.Box(Arm-Up(.25),FVector(1.57,.81,.238),Tint,EMat::Lamp,In,true);
        Land.StreetLight(Arm-Up(.61),Tint,1650.f,31.f);
    }

    void Directions(FVector Base,FVector Out,const TCHAR* Top,const TCHAR* Bottom)
    {
        const FVector L=Right(Out);
        for(double D:{-1.,1.})
        {
            const FVector P=Base+L*(D*5.31);
            City.Pole(P-Up(3.81),P+Up(5.67),.141,.136,V.Iron,6);
            City.Box(P+Up(5.74),FVector(.397,.396,.48),Ivory,EMat::Lamp,L);
            City.Pole(P+Up(2.84),P+Up(3.87),.173,.171,V.Gold,6,EMat::Metal);
        }
        City.Board(Base+Up(4.47),Out,10.51,1.94,Top,Enamel,Parchment);
        City.Board(Base+Up(2.67),Out,10.51,1.55,Bottom,Graphite,Ochre);
    }

    void Crossing()
    {
        const auto& Road=City.Map.Roads[FBelvedere::Access];
        const auto Front=[&](int32 I)
        {
            return (Road[FMath::Min(I+1,Road.Num()-1)]-Road[FMath::Max(I-1,0)]).GetSafeNormal2D();
        };
        // Paired spandrel arches step down with the deck. Each crown
        // connects two consecutive piers on the descending viaduct.
        for(int32 K=16;K+16<Road.Num()&&Road[K+16].Y>1410.;K+=16)
        {
            for(double D:{-1.,1.})
            {
                FVector Prev=FVector::ZeroVector;
                for(int32 I=0;I<=16;++I)
                {
                    const FVector P=Road[K+I],F=Front(K+I),R=Right(F)*D;
                    const double S=I/8.-1.;
                    const FVector Crown=P+R*8.32-Up(3.47+33.84*S*S);
                    if(I)
                    {
                        City.Quad(Prev,Crown,Crown+Up(3.87),Prev+Up(3.87),V.Stone);
                        City.Pole(Prev,Crown,.87,.87,Enamel,5);
                        City.Pole(Prev+Up(3.37),Crown+Up(3.37),.65,.65,Parchment,5);
                        if(I%2==1&&FMath::Abs(S)>.2)
                        {
                            City.Pole(Crown+Up(3.42),P+R*8.32-Up(2.01),.71,.69,V.Stone,5);
                            City.Pole(Crown+Up(3.41),Crown+Up(4.37),.936,.935,Enamel,5);
                        }
                    }
                    if(I==0)
                    {
                        const FVector Side=P+R*3.58;
                        City.Box(Side-Up(21.51),FVector(4.45,3.14,37.),V.Oak,EMat::Matte,F,true);
                        City.Pole(Side-Up(44.3),Crown,.94,1.16,V.Stone,5);
                    }
                    Prev=Crown;
                }
            }
        }
        for(int32 I=3;I<Road.Num()-5;++I)
        {
            const FVector P=Road[I],F=Front(I),R=Right(F);
            const bool Junction=FMath::Abs(P.Y-1880.)<19.;
            if(I%9==0&&P.Y>1450.&&(!Junction||I%2==0))
            {
                const double S=I%2?1.:-1.;
                Lamp(P+R*(S*11.83),-R*S,8.59,Parchment);
            }
            if(I%23==0&&P.Y>1410.)
            {
                for(double S:{-1.,1.})
                {
                    if(Junction&&S>0.) continue;
                    const FVector Post=P+R*(S*12.19);
                    City.Box(Post+Up(.97),FVector(1.06,1.01,2.7),V.Emerald,EMat::Matte,F);
                    City.Box(Post+Up(2.36),FVector(1.18,1.19,.27),V.Gold,EMat::Metal,F);
                    City.Box(Post+Up(2.91),FVector(.61,.61,.82),Ivory,EMat::Lamp,F);
                }
            }
            if(P.Y<=1940.&&Road[I-1].Y>1940.)
                Directions(P+R*17.4,-F,TEXT("SAKURA  ISLE"),TEXT("TURN  RIGHT"));
            if(P.Y<=1820.&&Road[I-1].Y>1820.)
                Directions(P+R*17.4,F,TEXT("SAKURA  ISLE"),TEXT("TURN  LEFT"));
        }
        Directions(FVector(5204.,3371.,157.7),-V.East,TEXT("BELVEDERE"),TEXT("GRAND  CIRCUIT"));
        Directions(FVector(6073.,1258.,32.),V.South,TEXT("TRACK  AHEAD"),TEXT("MEET  RIGHT"));
        Directions(FVector(6112.,1121.,32.),-V.East,TEXT("PADDOCK"),TEXT("ESTATE  ROAD"));
        Directions(FVector(6071.,1021.,32.),V.South,TEXT("MAIN  STRAIGHT"),TEXT("PITS  RIGHT"));
        Directions(FVector(6824.,1126.,31.),-V.East,TEXT("ESTATE  ROAD"),TEXT("MOTOR  MUSEUM"));
        Directions(FVector(7006.,608.,26.),V.East,TEXT("MUSEUM  RIGHT"),TEXT("GROVE  LEFT"));
    }

    void AngledBoard(FVector O,FVector F,double Direction,const TCHAR* Text,FColor Hue)
    {
        const FVector Out=(-F-Right(F)*(Direction*.48)).GetSafeNormal2D();
        const FVector Side=Right(Out);
        City.Board(O+Up(3.68),Out,5.64,2.64,Text,V.Navy,Hue);
        for(double D:{-1.,1.})
        {
            City.Pole(O+Side*(D*2.19)-Up(3.),O+Side*(D*2.19)+Up(2.58),.116,.104,Metal,5);
            City.Pole(O+Side*(D*2.19)+Up(1.59),O+Side*(D*2.19)+Up(1.93),.131,.133,V.Gold,5);
        }
    }

    void Arrow(FVector P,FVector F,double Direction)
    {
        const FVector R=Right(F);
        const FVector Out=(-F-R*(.31*Direction)).GetSafeNormal2D();
        const FVector Axis=Right(Out);
        City.Box(P,FVector(3.41,.236,2.11),Graphite,EMat::Matte,Axis,true);
        City.Pole(P-Up(2.64),P-Up(.849),.114,.123,Metal,4);
        for(double Step:{-.55,.61})
        {
            const FVector Tip=P+Out*.178+Axis*(Direction*(Step+.331));
            for(double D:{-1.,1.})
                City.Pole(Tip,Tip+Up(D*.764)-Axis*(Direction*.751),.159,.158,Ochre,5,EMat::Lamp);
        }
    }

    void Race()
    {
        const auto& Route=Lap();
        const auto& Line=Route.P;
        const auto At=[&](double S)
        {
            int32 I=1;
            while(I<Line.Num()-2&&Route.S[I]<S) ++I;
            return I;
        };
        struct FTurn {double Apex,Side;const TCHAR* Name;};
        constexpr FTurn Turns[]={
            {604.,1.,TEXT("BOWL")},{1570.,-1.,TEXT("ORCHARD")},{2292.,1.,TEXT("NORTH  CAPE")},
            {3474.,1.,TEXT("THE  DELL")},{3830.,-1.,TEXT("OAK  RISE")},{4350.,1.,TEXT("HAWTHORN")},
            {4694.,1.,TEXT("HIGHLANDS")},{5130.,-1.,TEXT("REED")},{5784.,1.,TEXT("ROSE")}
        };
        for(const auto& Turn:Turns)
        {
            const double S=Turn.Apex,D=Turn.Side;
            const int32 I=At(S-268.);
            const FVector F=(Line[I+1]-Line[I-1]).GetSafeNormal2D();
            const FVector R=Route.Across[I];
            const FVector Corner=Line[I]+R*(D*(S<900.?27.:24.));
            City.Board(Corner+Up(4.81),(-F-Right(F)*(D*.46)).GetSafeNormal2D(),9.74,2.18,Turn.Name,Enamel,Parchment);
            City.Pole(Corner-Up(1.77),Corner+Up(4.04),.176,.17,Graphite,6);
            for(int32 Marker:{200,100,50})
            {
                const int32 K=At(S-Marker);
                const FVector Front=(Line[K+1]-Line[K-1]).GetSafeNormal2D();
                const FVector O=Line[K]+Route.Across[K]*(D*(S<900.?26.:23.3));
                AngledBoard(O,Front,D,*FString::FromInt(Marker),Marker==50?Ochre:Ivory);
            }
            for(int32 J=0;J<4;++J)
            {
                const int32 K=At(S+12.+36.*J);
                const FVector Out=(Line[K+1]-Line[K-1]).GetSafeNormal2D();
                Arrow(Line[K]+Route.Across[K]*(D*(S<900.?26.2:23.51))+Up(3.01),Out,D);
            }
        }
        for(int32 I=2;I<Line.Num()-2;++I)
        {
            const double S=Route.S[I];
            const FVector F=(Line[I+1]-Line[I-1]).GetSafeNormal2D();
            for(double D:{-1.,1.})
            {
                const bool Pits=S>5986.&&S<6770.&&D>0.;
                if(Pits) continue;
                const double Width=S>291.&&S<1165.&&D>0.?25.06:22.38;
                const FVector Q=Line[I]+Route.Across[I]*(D*Width);
                if(I%4==0)
                    City.Box(Q+Up(.823),FVector(.97,.253,.168),D<0.?Ivory:Ochre,EMat::Lamp,F);
                if(I%14==(D<0.?0:7))
                    Lamp(Q+Right(F)*(.57*D),-Right(F)*D,10.83,Parchment);
            }
        }
    }

    void Infield()
    {
        const auto& Route=City.Map.Roads[127];
        double M=0.,Next=258.;
        int32 Sector=0;
        for(int32 I=1;I<Route.Num()-1;++I)
        {
            const FVector P=Route[I],F=(Route[I+1]-Route[I-1]).GetSafeNormal2D();
            const FVector R=Right(F)+Up(EstateTilt(I));
            M+=FVector::Dist(P,Route[I-1]);
            if(FMath::Abs(M-5525.)<31.||FMath::Abs(M-2320.)<104.) continue;
            if(M>Next)
            {
                const FColor Tint=Sector%3?Parchment:Ochre;
                const FVector Q=P+R*10.33+Up(2.19);
                City.Pole(Q-Up(4.61),Q+Up(1.1),.122,.111,Graphite,5);
                City.Board(Q,(-F-Right(F)*.39).GetSafeNormal2D(),3.32,1.71,
                           *FString::Printf(TEXT("%d M"),FMath::RoundToInt(Next-8.)),Graphite,Tint);
                Next+=250.;
                ++Sector;
            }
            if(I%3==0)
            {
                const double D=I%2?-1.:1.;
                const FVector Q=P+R*(D*9.73);
                City.Pole(Q-Up(.87),Q+Up(.81),.083,.081,V.Fir,4);
                City.Box(Q+Up(.76),FVector(.223,.199,.214),D<0.?Ivory:Ochre,EMat::Lamp,F);
            }
            if(I%24==0)
                Lamp(P+R*10.36,-Right(F),6.42,Parchment);
        }
        const FVector O(6970.,140.,36.);
        for(double S:{-1.,1.})
        {
            const FVector Foot=O+V.East*(S*10.98);
            City.Box(Foot+Up(3.11),FVector(1.21,1.09,8.24),V.Stone);
            City.Box(Foot+Up(7.62),FVector(1.63,1.38,.87),V.Iron);
            City.Box(Foot+Up(8.14),FVector(1.41,1.29,.27),Ochre,EMat::Lamp);
        }
        City.Box(O+Up(7.01),FVector(24.72,1.24,1.82),Enamel,EMat::Matte,V.East,true);
        City.Text(O+V.South*.656+Up(7.07),V.South,TEXT("BELVEDERE  ESTATE"),1.16,Ivory);
        City.Text(O-V.South*.656+Up(7.07),-V.South,TEXT("MOTOR  CLUB"),1.21,Ivory);
        City.Box(O+Up(6.02),FVector(24.77,1.29,.164),Parchment,EMat::Lamp,V.East,true);
        for(int32 I=-10;I<10;++I)
            for(int32 J=0;J<2;++J)
            {
                const FVector A=O+V.East*(.79*I)+V.South*(.79*J-.395)+Up(.094);
                City.Stripe(A,A+V.East*.795,.794,(I+J)&1?V.Cream:Graphite);
            }
        if(City.Owner) Land.StreetLight(O+Up(5.68),Parchment,970.f,22.f);
    }

    void StartLine()
    {
        // A low enclosure faces the first turn. The pole line and
        // starter's box sit clear of the public crossing beneath it.
        for(int32 J=0;J<7;++J)
        {
            const FVector Root(6974.+J*20.7,1008.,32.);
            City.Box(Root+Up(.21),FVector(20.91,3.1,7.39),V.Stone);
            const FColor Hue=J%3==0?Enamel:J%3==1?V.Scarlet:V.Navy;
            const TCHAR* Title=J%3==0?TEXT("BELVEDERE"):J%3==1?TEXT("CORSA"):TEXT("PORT AURORA");
            City.Board(Root+Up(2.16)-V.South*1.69,-V.South,20.68,3.73,Title,Hue,Parchment);
            City.Box(Root+Up(4.11),FVector(21.02,3.79,.49),Ivory);
            const FVector Foot=Root+V.East*9.7+Up(4.27);
            City.Pole(Foot,Foot+Up(10.87),.163,.091,Metal,7);
            City.Pole(Foot+Up(10.87),Foot+Up(11.35),.203,.183,V.Gold,7,EMat::Metal);
            City.Quad(Foot+Up(10.69),Foot+V.East*5.64+Up(9.91),
                      Foot+V.East*5.64+Up(6.49),Foot+Up(7.24),Hue);
            City.Quad(Foot+Up(7.36),Foot+V.East*5.64+Up(6.58),
                      Foot+V.East*5.64+Up(6.14),Foot+Up(6.91),Parchment);
        }
        for(int32 I=0;I<9;++I)
        {
            const FVector P(6971.+I*17.,1036.,32.);
            const double H=Land.Bed(P.X,P.Y);
            Canopy::Oak(City,FVector(P.X,P.Y,H),13.39+3.16*FMath::Cos(I*2.66),
                        I%3==1?RGB(0xB47E2E):RGB(0x496E3A),I*.711,false);
        }
        const FVector Base(6928.,1016.,32.);
        City.Box(Base+Up(2.14),FVector(5.12,5.76,8.27),Enamel);
        City.Box(Base+Up(5.41),FVector(5.67,6.28,1.1),Ivory);
        City.Box(Base+Up(6.94),FVector(4.73,5.51,2.41),V.Glass,EMat::Glass);
        City.Box(Base+Up(8.23),FVector(6.02,6.64,.48),V.Scarlet,EMat::Matte,V.East,true);
        City.Box(Base+Up(8.55),FVector(5.92,6.6,.19),Parchment,EMat::Lamp);
        for(double S:{-1.,1.})
        {
            const FVector P=Base+V.East*(S*2.42);
            City.Box(P+Up(6.91),FVector(.14,5.91,2.67),Metal);
            City.Text(P+V.East*(S*.16)+Up(4.28),V.East*S,TEXT("B A C"),.847,Parchment);
        }
    }
};
}

void Wayfinding(FDowns& Venue)
{
    if(!Venue.City.Owner) return;
    FGuide Signs{Venue,Venue.City,Venue.Land};
    Signs.Crossing();
    Signs.Race();
    Signs.Infield();
    Signs.StartLine();
}
}
