#include "IslandQuarry.h"

namespace OD::Aurora::Basalt
{
namespace
{
struct FMineArt
{
    FWorks& Site;
    FCity& City;
    FIslandData& Data;
    explicit FMineArt(FWorks& In):Site(In),City(In.City),Data(City.D){}
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Gold=RGB(0xFFBF3B),Ink=RGB(0x25303D),Silver=RGB(0xBDB8AC),Steel=RGB(0x53616E);
    const FColor Tar=RGB(0x555458),Blue=RGB(0x1A6378),Sea=RGB(0x32D7C8),Orange=RGB(0xEE6436);
    const FColor White=RGB(0xEDE4CF),Oxide=RGB(0xAD6241),Soot=RGB(0x413B44);
    static FVector At(double X,double Y,double Z)
    {
        return FQuarry::Center()+FVector(X,Y,Z-FQuarry::Level);
    }

    void Depot()
    {
        // Two full trailer lengths clear on either side of the painted hitch
        // line, with a wide exit shared by the descent and rim road.
        const FVector P=At(-60.,-460.,178.05);
        const FVector Spur=At(-62.,-419.,178.034);
        City.Slab(P-Up(.65),FVector(154.,60.,1.30),Tar,EMat::Road);
        City.Slab(Spur-Up(.52),FVector(93.,24.,1.04),Tar,EMat::Road);
        City.Box(P-Up(1.52),FVector(154.,60.,.64),Steel,EMat::Metal,East,true);
        for(double S:{-1.,1.})
        {
            const FVector Rail=P+East*(S*76.77);
            City.Solid(Rail+Up(.48),FVector(.65,60.,1.21),Ink,EMat::Matte,East,false);
            const FVector Edge=P+East*(S*63.)+South*29.74;
            City.Solid(Edge+Up(.58),FVector(25.,.55,1.28),Steel,EMat::Metal,East,false);
            for(double X:{-66.,-33.,0.,33.,66.})
            {
                const FVector Head=P+East*X+South*(S*23.);
                const double H=Head.Z-Data.Bed(Head.X,Head.Y);
                City.Solid(Head-Up(.5*H+1.44),FVector(5.6,4.07,H),Steel,EMat::Metal,East,false);
                if(S<0.)
                {
                    const FVector Lantern=Head-South*5.;
                    City.Pole(Lantern,Lantern+Up(10.21),.26,.21,Gold,5);
                    City.Box(Lantern+Up(10.15),FVector(4.6,.81,.47),White,EMat::Lamp,East,true);
                    if(City.Owner) Data.StreetLight(Lantern+Up(9.92),White,528.f,22.f);
                }
            }
        }
        const FVector Wall=P-South*29.61;
        City.Solid(Wall+Up(1.),FVector(154.,.56,2.21),Ink,EMat::Metal,East,false);
        City.Box(Wall+Up(1.62),FVector(154.,.64,.34),Gold,EMat::Lamp);
        const FVector Stand=At(-98.,-460.,178.09);
        for(double U:{-6.,6.})
        {
            const FVector Line=Stand+South*U;
            City.Stripe(Line-East*31.,Line+East*47.,.28,Gold);
            for(int32 I=-3;I<=4;++I)
            {
                const FVector Wheel=Line+East*(9.4*I);
                City.Stripe(Wheel,Wheel+South*(U*.49),.23,White);
            }
        }
        City.Paint(P+FVector(32.,0.,.046),East,TEXT("BASALT"),6.1,White);
        for(int32 I=-2;I<=2;++I)
        {
            const FVector Line=Spur+East*(I*18.)-South*6.+Up(.069);
            for(double S:{-1.,1.}) City.Stripe(Line+East*(S*2.52),Line+South*3.5,.52,Gold);
        }
        for(double X:{-127.,7.})
        {
            for(double Y:{-487.,-432.})
            {
                const FVector Q=At(X,Y,178.);
                City.Solid(Q+Up(8.3),FVector(2.21,2.18,16.6),Orange,EMat::Metal,East,false);
                City.Box(Q+Up(3.7),FVector(2.43,2.38,2.4),White);
            }
            City.Box(At(X,-459.5,195.5),FVector(3.1,61.,1.82),Gold,EMat::Metal,East,true);
        }
        City.Solid(At(-60.,-432.,196.11),FVector(138.,2.04,3.32),Ink,EMat::Metal,East,false);
        City.Board(At(-60.,-430.82,196.3),South,49.,4.33,TEXT("FREIGHT   3"),Ink,Gold);
        City.Box(At(-60.,-487.,195.31),FVector(138.,2.06,2.61),Orange,EMat::Metal,East,true);
        for(int32 I=0;I<16;++I)
        {
            const FVector Root=At(-127.+8.375*I,-432.,197.36);
            City.Pole(Root,Root+East*4.1875+Up(4.4),.17,.17,Gold,5);
            City.Pole(Root+East*4.1875+Up(4.4),Root+East*8.375,.17,.17,Gold,5);
        }
        City.Box(At(-60.,-432.,201.74),FVector(134.,.63,.36),Gold,EMat::Metal,East,true);
    }

    void Conveyor(FVector A,FVector B,int32 CountBays)
    {
        const FVector F=(B-A).GetSafeNormal2D(),W=Right(F)*2.17;
        City.Quad(A-W,B-W,B+W,A+W,Ink,EMat::Metal);
        City.Quad(A+W-Up(.9),B+W-Up(.9),B-W-Up(.9),A-W-Up(.9),Soot);
        for(int32 I=0;I<CountBays;++I)
        {
            const FVector P=FMath::Lerp(A,B,double(I)/CountBays);
            const FVector Q=FMath::Lerp(A,B,double(I+1)/CountBays);
            const double Span=FVector::Dist2D(P,Q);
            Data.Wall((P+Q)*.5-Up(.53),FVector(Span+.11,4.44,1.49),F,false);
            City.Box(P-Up(.91),FVector(.21,4.58,.45),Silver,EMat::Metal,F,true);
            for(double S:{-1.,1.})
            {
                const FVector Post=P+W*S,End=Q+W*S;
                City.Quad(Post-Up(.86),End-Up(.86),End+Up(.45),Post+Up(.45),Steel,EMat::Metal);
                City.Pole(Post+Up(.54),End+Up(.54),.137,.137,Gold,5);
                City.Pole(Post-Up(2.16),End-Up(2.16),.22,.22,Orange,5);
                City.Pole(Post-Up(2.16),End+Up(.21),.104,.104,Orange,5);
                if(I%4==0)
                    City.Box(Post+Up(.69),FVector(.33,.31,.34),Gold,EMat::Lamp,F);
            }
            City.Pole(P,P+Up(1.36),1.41,.01,I%3?Oxide:Soot,5);
        }
    }

    void Crusher()
    {
        const FVector Pad=At(95.,-12.,8.99);
        City.Slab(Pad-Up(.41),FVector(36.,58.,.82),Steel);
        const FVector Center=At(113.,-12.,37.);
        for(double Y:{-24.,0.})
        {
            const FVector Base=At(107.,Y,9.);
            City.Solid(Base+Up(12.49),FVector(6.,4.,26.),Steel,EMat::Metal,East,false);
            City.Pole(Base+Up(25.),At(113.,Y,37.),2.26,1.87,Orange,7);
            City.Pole(Base-East*20.,Base+Up(18.),.84,.84,Gold,6);
            City.Box(Base+Up(8.),FVector(6.2,4.21,1.19),White);
        }
        City.Pole(Center-South*14.,Center+South*14.,1.49,1.49,Ink,12,EMat::Metal);
        Conveyor(At(76.,-12.,11.2),At(109.,-12.,25.6),9);
        Conveyor(At(116.,-12.,39.),At(231.,-12.,83.),27);
        const FVector Receiver=At(231.,-12.,83.);
        const double H=Receiver.Z-Data.Bed(Receiver.X,Receiver.Y);
        City.Solid(Receiver-Up(H*.5+.34),FVector(15.,15.,H),Soot,EMat::Metal);
        City.Box(Receiver-Up(2.81),FVector(17.,17.,4.31),Gold);
        City.Board(Receiver-East*8.65-Up(3.),-East,14.,3.19,TEXT("B 7"),Ink,White);
        for(double S:{-1.,1.})
        {
            City.Pole(Receiver+East*6.+South*(6.7*S),
                      Receiver+East*6.+South*(6.7*S)+Up(21.),.71,.71,Orange,7);
            City.Pole(Receiver+East*6.+South*(6.7*S)+Up(21.),
                      At(167.,-12.+2.25*S,58.35),.146,.146,Steel,5);
        }
        if(!City.Owner) return;
        const int32 Save=City.Detail,Key=City.PropKey;
        City.Detail=5;
        City.PropKey=Data.Attractions.Add({nullptr,Center,0.,0.,.38});
        const auto Radial=[](double A) { return FVector(FMath::Cos(A),0.,FMath::Sin(A)); };
        for(int32 I=0;I<32;++I)
        {
            const FVector U=Radial(PI*I/16.),V=Radial(PI*(I+1)/16.);
            for(double S:{-1.,1.})
            {
                const FVector Hub=South*(S*5.13);
                City.Pole(Hub+U*13.,Hub+V*13.,.68,.68,Orange,7);
                City.Pole(Hub+U*10.9,Hub+V*10.9,.31,.31,Gold,6);
                if(I%4==0) City.Pole(Hub,Hub+U*13.,.83,.38,Steel,7);
            }
            if(I%2==1) continue;
            City.Pole(U*13.-South*5.5,U*13.+South*5.5,.41,.41,Ink,7);
            const FVector Jaw=(U+V)*7.22;
            City.Quad(U*13.-South*4.3,U*13.+South*4.3,Jaw+South*4.3,Jaw-South*4.3,Steel);
            City.Quad(Jaw-South*4.3,Jaw+South*4.3,V*15.18+South*4.3,V*15.18-South*4.3,Gold);
            City.Pole(V*15.18-South*4.27,V*15.18+South*4.27,.31,.31,Silver,6);
        }
        City.Detail=Save;
        City.PropKey=Key;
    }

    void Columns()
    {
        // Hexagonal columns follow the natural scarp behind the cut. Their
        // silhouettes stay out of both the haul road and the bench below.
        FRandomStream Geology(15538);
        const FVector C=FQuarry::Center();
        for(int32 K=1;K<Count;++K)
        {
            const FPass& Path=Site.Road[K];
            for(int32 I=2;I<Path.Path.Num()-2;I+=2)
            {
                const FVector B=Path.Path[I];
                if(FVector::DistSquared2D(B,C)<136.*136.) continue;
                const FVector R=Path.RightEdge[I].GetSafeNormal2D();
                const double S=K==1?1.:-1.;
                const FVector P=B+R*(S*Geology.FRandRange(31.f,43.f));
                if(P.Y<C.Y-380.&&P.X>C.X-185.&&P.X<C.X+80.) continue;
                if(Site.Near(P,13.5)) continue;
                const double Z=Data.Bed(P.X,P.Y);
                const FVector Q=P+R*(S*17.);
                const double High=Data.Bed(Q.X,Q.Y);
                if(High-B.Z<9.||Z<B.Z-7.) continue;
                const double Height=FMath::Clamp(.54*(High-Z)+Geology.FRandRange(5.f,18.f),5.,37.);
                const double Size=Geology.FRandRange(4.68f,9.36f);
                const FColor Color=Mix(Soot,Oxide,Geology.FRandRange(0.f,.68f));
                const FVector Toe(P.X,P.Y,FMath::Min(Z,B.Z)-4.5);
                const FVector Top(P.X,P.Y,Z+Height);
                const double Twist=Geology.FRandRange(0.f,6.28f);
                const auto Edge=[&](int32 J)
                {
                    const double A=Twist+J*PI/3.;
                    return Az(A)*(Size*(1.+.113*FMath::Sin(A*3.)));
                };
                for(int32 J=0;J<6;++J)
                {
                    const FVector A=Edge(J),V=Edge(J+1);
                    const FVector H=Top+A*.81+Up(A.X*.23),M=Top+V*.81+Up(V.X*.23);
                    const FVector U=FMath::Lerp(Toe+A,H,.72),T=FMath::Lerp(Toe+V,M,.72);
                    City.Quad(Toe+A,Toe+V,T,U,Shade(Color,.83));
                    City.Quad(U,T,M,H,Color);
                    City.Tri(H,M,Top,Shade(Color,1.37));
                    if(I%8==0)
                    {
                        const FVector Off=(A+V)*.006;
                        City.Quad(U+Off,T+Off,T+Off+Up(.66),U+Off+Up(.66),Oxide);
                    }
                }
                Data.Wall((Toe+Top)*.5,FVector(1.36*Size,1.36*Size,Top.Z-Toe.Z),East,true);
            }
        }
        // The loading company name faces the strait, visible on the
        // expressway approach without blocking a sightline around the rim.
        const FVector Sign=At(-276.,417.,114.);
        City.Box(Sign,FVector(111.,2.75,22.),Ink,EMat::Metal,East,true);
        City.Text(Sign+South*1.61,South,TEXT("BASALT"),15.3,White);
        City.Box(Sign+Up(11.22),FVector(112.,3.11,.86),Orange,EMat::Lamp);
        Data.Wall(Sign,FVector(111.,2.75,22.));
        for(int32 J=-3;J<=3;++J)
        {
            const FVector Head=Sign+East*(17.35*J);
            const double H=Head.Z-Data.Bed(Head.X,Head.Y);
            City.Solid(Head-Up(H*.5+1.1),FVector(2.1,3.16,H+1.),Steel,EMat::Metal,East,false);
            City.Pole(Head-Up(H),Head-South*12.-Up(12.),.49,.49,Steel,5);
        }
    }
};
}

void FWorks::Plant()
{
    FMineArt Yard(*this);
    Yard.Depot();
    Yard.Crusher();
    Yard.Columns();
    const FColor Gold=RGB(0xFEBF41),Steel=RGB(0x526579),Ink=RGB(0x273441);
    for(int32 K=0;K<Count;++K)
    {
        const int32 I=K==0?71:K==1?26:39;
        const FVector P=Road[K].Path[I],U=Road[K].RightEdge[I].GetSafeNormal2D(),F=-Right(U);
        const double W=Road[K].Half+2.;
        for(double S:{-1.,1.})
        {
            const FVector Pole=P+U*(S*W);
            City.Solid(Pole+Up(3.17),FVector(1.32,1.21,16.31),Steel,EMat::Matte,F,false);
            City.Box(Pole+Up(6.24),FVector(1.38,1.28,1.01),Gold,EMat::Matte,F);
        }
        const FVector Top=P+Up(10.87);
        City.Solid(Top,FVector(2.*W+1.63,2.,3.44),Ink,EMat::Metal,U,false);
        City.Board(Top-F*1.13,-F,2.*W,2.72,K==0?TEXT("BASALT QUARRY"):K==1?TEXT("RIM ROAD"):TEXT("ORE INTAKE"),Ink,Gold);
        City.Board(Top+F*1.13,F,2.*W,2.72,K==0?TEXT("NORTH SOUND"):K==1?TEXT("SOUND LINK"):TEXT("RIM ROAD"),Ink,Gold);
    }
}
}
