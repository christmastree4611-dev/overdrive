#include "IslandSFArt.h"
#include "IslandSanFrancisco.h"
#include "IslandCanopy.h"

namespace OD::Aurora::SF
{
namespace
{
const FVector East=FVector::ForwardVector,South=FVector::RightVector;
const FColor White=RGB(0xF3EDE0),Ivory=RGB(0xE4D6BC),Iron=RGB(0x354450),Glass=RGB(0x5D889B);
const FColor Teal=RGB(0x246859),Sage=RGB(0x6B893B),Blue=RGB(0x3A6E8B),Night=RGB(0x222B34);
const FColor Brass=RGB(0xD8A34D),Vermilion=RGB(0xCC3825),Rust=RGB(0xAC5534),Wood=RGB(0x926945);
const FColor Sun=RGB(0xFDD495),Stone=RGB(0x858783),Salt=RGB(0xBBC4C4),Mint=RGB(0x62D4C0);

FVector Lot(double X,double Y){return FVector(X,Y,Level(X,Y)+.12);}
void RoundWall(FCity& City,FVector Base,double Radius,double H)
{
    for(int32 I=0;I<3;++I)
        City.D.Wall(Base+Up(H*.5),{1.87*Radius,.94*Radius,H},Az(I*PI/3.),false);
}
void Facade(FCity& City,FVector P,FVector Face,double W,double H,FColor Hue,EMat Skin=EMat::Matte)
{
    const FVector A=Right(Face)*(.5*W),B=Up(.5*H);
    City.Quad(P-A-B,P+A-B,P+A+B,P-A+B,Hue,Skin);
}
void Gable(FCity& City,FVector Foot,FVector Axis,double L,double W,double H,FColor Roof,FColor Wall)
{
    const FVector A=Axis*(L*.5),B=Right(Axis)*(W*.5);
    City.Quad(Foot-A-B,Foot+A-B,Foot+A+Up(H),Foot-A+Up(H),Roof,EMat::Slate);
    City.Quad(Foot-A+Up(H),Foot+A+Up(H),Foot+A+B,Foot-A+B,Roof,EMat::Slate);
    City.Tri(Foot+A-B,Foot+A+B,Foot+A+Up(H),Wall);
    City.Tri(Foot-A+B,Foot-A-B,Foot-A+Up(H),Wall);
}
void Plaza(FCity& City,FVector Base,double R)
{
    City.Solid(Base-Up(8.),{R,R,16.},Salt,EMat::Masonry);
    for(int32 I=0;I<4;++I)
    {
        const FVector F=Az(I*.5*PI),Rim=Base+F*(R*.5);
        for(int32 J=-3;J<=3;++J)
        {
            if(J==0)continue;
            const FVector P=Rim-F*3.1+Right(F)*(J*R/7.5);
            City.Box(P+Up(.41),{5.12,4.9,.85},Stone,EMat::Masonry);
            Canopy::Oak(City,P+Up(.82),J%2?8.1:10.5,Sage,I+J*2.1,false);
        }
    }
}
void Pyramid(FCity& City)
{
    const FVector Base=Lot(12100.,-100.)+Up(6.);
    Plaza(City,Base,103.);
    const auto Half=[](double H){return 32.-H*.127;};
    // A stack of shrinking collision sections leaves air under the spire
    // and avoids a tall invisible block interfering with planes.
    for(int32 K=0;K<24;++K)
    {
        const double H=K*10.;
        const double W=K==0?32.:Half(H+5.)*2.;
        City.D.Wall(Base+Up(H+5.),{W,W,10.},East,false);
    }
    City.Solid(Base+Up(6.),{33.,33.,12.},Iron,EMat::Glass);
    for(int32 I=0;I<4;++I)
    {
        const FVector F=Az(I*.5*PI),R=Right(F);
        const auto Vertex=[&](double H,double U){return Base+Up(H)+(F+R*U)*Half(H);};
        City.Quad(Vertex(12.,-1.),Vertex(12.,1.),Vertex(241.,1.),Vertex(241.,-1.),White,EMat::Masonry);
        City.Quad(Vertex(192.,-1.),Vertex(192.,1.),Vertex(192.,1.)-F*1.3,Vertex(192.,-1.)-F*1.3,White);
        City.Pole(Vertex(12.,-1.),Vertex(241.,-1.),.86,.08,White,5);
        for(int32 K=-2;K<=2;++K)
        {
            const FVector Foot=Base+F*28.+R*(K*12.);
            City.Pole(Foot-Up(.22),Foot+Up(12.)+F*2.+R*5.94,1.28,.6,Ivory,5);
            City.Pole(Foot-Up(.22),Foot+Up(12.)+F*2.-R*5.94,1.28,.6,Ivory,5);
        }
        for(int32 Floor=0;Floor<45;++Floor)
        {
            const double H=14.01+Floor*3.85;
            const int32 Count=FMath::Max(3,FMath::RoundToInt(Half(H)*.71));
            for(int32 J=0;J<Count;++J)
            {
                const double A=-1.+(J+.21)*2./Count,B=-1.+(J+.79)*2./Count;
                const FVector N=F*.086;
                City.Quad(Vertex(H,A)+N,Vertex(H,B)+N,Vertex(H+2.,B)+N,Vertex(H+2.,A)+N,Iron,EMat::Glass);
            }
        }
        if(I%2)
        {
            const FVector A=Base+F*14.;
            City.Box(A+Up(134.),{9.,7.,104.},White,EMat::Masonry);
            City.Box(A+F*3.56+Up(147.),{1.82,.25,68.},Iron,EMat::Glass);
        }
    }
    City.Pole(Base+Up(239.),Base+Up(252.),1.83,.12,White,8);
    City.Box(Base+Up(252.),{.8,.8,.9},Vermilion,EMat::Lamp);
}

void Crown(FCity& City)
{
    const FVector Base=Lot(12300.,500.)+Up(4.1);
    Plaza(City,Base,122.);
    const auto Radius=[](double H){return 37.-15.*FMath::Square(H/312.);};
    for(int32 K=0;K<13;++K)
    {
        const double R=Radius(K*24.+12.);
        RoundWall(City,Base+Up(K*24.),R,24.);
    }
    // Repeating floor spandrels shrink with the curved glass shell.
    for(int32 I=0;I<36;++I)
    {
        const FVector A=Az(I*PI/18.),B=Az((I+1)*PI/18.);
        const auto At=[&](FVector V,double Z,double Offset=0.){return Base+V*(Radius(Z)+Offset)+Up(Z);};
        for(int32 K=0;K<75;++K)
        {
            const double Z=4.16*K;
            City.Quad(At(A,Z),At(B,Z),At(B,Z+4.16),At(A,Z+4.16),K<62?Glass:RGB(0xAACAD6),EMat::Glass);
            City.Quad(At(A,Z,.19),At(B,Z,.19),At(B,Z+.51,.19),At(A,Z+.51,.19),K<62?Salt:White);
            if(K>=62&&K%3==0)
                City.Quad(At(A,Z+1.,.08),At(B,Z+1.,.08),At(B,Z+1.42,.08),At(A,Z+1.42,.08),Mint,EMat::Lamp);
            if(K%3==0) City.Pole(At(A,Z,.04),At(A,Z+12.48,.04),.143,.143,Salt,4);
        }
        City.Tri(At(A,312.),At(B,312.),Base+Up(312.),White);
    }
    City.Pole(Base+Up(23.),Base+Up(23.62),42.,42.,White,36);
    City.Ring(Base+Up(23.62),35.,7.,Salt,36);
    for(int32 I=0;I<36;++I)
    {
        const FVector A=Base+Az(I*PI/18.)*40.;
        City.Pole(A,A+Up(23.),.61,.47,White,6);
    }
}
void Coit(FCity& City)
{
    const FVector P=Lot(11900.,-500.)+Up(6.1);
    City.Solid(P-Up(6.),{53.,46.,12.},Stone,EMat::Masonry);
    RoundWall(City,P,12.7,6.5);
    RoundWall(City,P+Up(6.5),7.3,29.);
    RoundWall(City,P+Up(35.5),6.1,27.5);
    City.Pole(P,P+Up(6.5),13.,12.,Ivory,24,EMat::Masonry);
    City.Ring(P+Up(6.5),6.,6.,White,24);
    City.Pole(P+Up(6.5),P+Up(53.),8.1,5.89,Ivory,24,EMat::Masonry);
    City.Pole(P+Up(53.),P+Up(60.),5.72,5.72,Iron,24);
    for(int32 I=0;I<16;++I)
    {
        const FVector D=Az(I*PI/8.);
        City.Pole(P+D*7.96+Up(6.5),P+D*5.81+Up(52.4),.48,.38,White);
        City.Pole(P+D*6.14+Up(52.),P+D*6.14+Up(60.),.49,.49,White);
    }
    for(double H:{52.,59.22,60.81,62.13})
        City.Pole(P+Up(H),P+Up(H+.92),6.96,6.96,White,24);
    City.Pole(P+Up(60.),P+Up(63.),6.,6.,Ivory,24);
    City.Ring(P+Up(63.05),0.,6.96,Salt,24);
    for(int32 J=0;J<41;++J)
    {
        const auto Root=P+Az(J*2.397)*(39.+J%5*7.);
        Canopy::Oak(City,Lot(Root.X,Root.Y)-Up(.28),9.+J%8,Teal,J*.62,true);
    }
}
void Portal(FCity& City)
{
    const FVector P=Lot(11623.,34.)+Up(1.4);
    City.Solid(P-Up(4.),{14.,29.,8.},Stone,EMat::Masonry);
    for(int I:{-2,-1,1,2})
    {
        const FVector A=P+South*(I*6.);
        City.Solid(A+Up(4.4),{1.,1.,8.8},Vermilion);
        City.Box(A+Up(.78),{1.74,1.74,1.56},White,EMat::Masonry);
        City.Pole(A+Up(7.8),A+Up(8.43),1.1,1.4,Brass);
    }
    for(int32 J=-1;J<=1;++J)
    {
        const double R=J==0?7.4:4.61;
        const FVector Base=P+South*(J*10.)+Up(J==0?10.:7.1);
        for(double Side:{-1.,1.})for(int32 K=-7;K<7;++K)
        {
            const auto At=[&](int32 T,double Y)
            {
                const double U=T/7.;
                return Base+South*(U*R)+East*(Y*3.2*Side)+Up(FMath::Pow(U,4.)*Y*1.71+2.6*(1.-Y));
            };
            for(int32 Strip=0;Strip<4;++Strip)
            {
                const double A=Strip*.25,B=A+.25;
                City.Quad(At(K,A),At(K,B),At(K+1,B),At(K+1,A),Teal,EMat::Slate);
                City.Quad(At(K,A)-Up(.12),At(K+1,A)-Up(.12),At(K+1,B)-Up(.12),At(K,B)-Up(.12),Teal,EMat::Timber);
                City.Pole(At(K,A),At(K,B),.077,.077,Brass,5);
            }
            City.Pole(At(K,1.),At(K+1,1.),.19,.19,Vermilion,6);
        }
        City.Box(Base-Up(.4),{4.45,2.*R,.72},Vermilion);
        if(J==0)City.Board(Base-East*2.82-Up(1.38),-East,10.2,2.1,TEXT("CHINATOWN"),Teal,Brass);
    }
    for(int32 J=-4;J<=4;++J)
    {
        const FVector A=P+South*(J*2.76)-East*2.76;
        City.Pole(A+Up(5.5),A+Up(6.82),.52,.52,RGB(0xF3451C),9,EMat::Paper);
        City.Box(A+Up(5.42),{.58,.57,.24},Brass);
    }
    // Rows of lanterns spill across the arcade, leaving a pedestrian alley.
    for(double Side:{-1.,1.})
    {
        for(int32 J=0;J<6;++J)
        {
            const FVector A=Lot(11653.+J*21.,84.+Side*26.);
            const double H=12.+(J%3)*2.;
            City.Solid(A+Up((H-9.)*.5),{20.,21.,H+9.},J%2?Rust:Ivory,EMat::Masonry);
            Gable(City,A+Up(H),South,22.,21.,4.1,Teal,Vermilion);
            for(int32 K=0;K<3;++K)
            {
                const FVector N=South*(-Side);
                City.Box(A+N*10.52+Up(K*3.8+2.56),{18.,.22,2.61},Glass,EMat::Glass);
                City.Box(A+N*11.3+Up(K*3.8+4.1),{20.36,1.86,.29},Vermilion);
            }
            if(J%2==1)City.Board(A+South*(Side*11.)+Up(5.2),South*Side,12.1,1.44,TEXT("MARKET"),Vermilion,Sun);
        }
    }
}
void Pier(FCity& City,FVector Foot,FVector Out,double Length,double Width)
{
    const FVector R=Right(Out);
    const FVector Deck=Foot+Out*(Length*.5);
    City.Solid(Deck-Up(.67),{Length,Width,1.34},Wood,EMat::Timber,Out);
    for(double Side:{-1.,1.})
    {
        const FVector Start=Foot+R*(Side*(Width*.5-.76));
        const FVector End=Start+Out*Length;
        City.Box((Start+End)*.5+Up(1.04),FVector(Length,.19,.24),White,EMat::Matte,Out);
        City.D.Wall((Start+End)*.5+Up(.51),FVector(Length,.24,1.29),Out,false);
        for(double X=3.;X<Length;X+=7.)
        {
            const FVector P=Start+Out*X;
            City.Pole(P-Up(11.),P+Up(1.31),.44,.33,Iron,6);
            City.Pole(P+Up(1.31),P+Up(1.49),.34,.34,White,6);
        }
    }
}
void Station(FCity& City)
{
    Pier(City,{12628.,200.,6.08},East,82.,199.);
    const FVector P(12675.,200.,6.08);
    City.Solid(P+Up(7.12),{26.,167.,14.24},Ivory,EMat::Masonry);
    Gable(City,P+Up(14.24),South,169.,26.,4.9,Blue,White);
    const FVector Clock=P-East*4.;
    City.Solid(Clock+Up(24.),{15.,15.,48.},White,EMat::Masonry);
    City.Solid(Clock+Up(52.45),{11.,11.,8.9},Glass,EMat::Glass);
    for(double H:{31.,46.86,48.,57.})
        City.Box(Clock+Up(H),{16.13,16.13,.84},H>50.?Teal:Salt);
    City.Pole(Clock+Up(57.),Clock+Up(70.),9.3,.22,Teal,4,EMat::Slate);
    City.Pole(Clock+Up(69.),Clock+Up(75.),.16,.11,Brass,6);
    for(int32 I=0;I<4;++I)
    {
        const FVector F=Az(I*.5*PI),R=Right(F);
        const FVector Dial=Clock+F*7.64+Up(39.);
        const auto Mark=[&](double A,double T){return Dial+R*(T*FMath::Sin(A))+Up(T*FMath::Cos(A));};
        for(int32 K=0;K<48;++K)
        {
            const double A=K*PI/24.,B=(K+1)*PI/24.;
            City.Tri(Dial,Mark(B,5.62),Mark(A,5.62),Sun,EMat::Lamp);
            City.Pole(Mark(A,5.62),Mark(B,5.62),.28,.28,Iron);
            if(K%4==0)City.Pole(Mark(A,4.4)+F*.08,Mark(A,5.21)+F*.08,.17,.17,Iron);
        }
        City.Pole(Dial+F*.12,Mark(.88,4.63)+F*.12,.17,.13,Night);
        City.Pole(Dial+F*.12,Mark(-1.19,3.65)+F*.12,.24,.15,Night);
        for(int J=-1;J<=1;++J)
        {
            Facade(City,Clock+F*7.63+R*(3.85*J)+Up(24.88),F,1.21,8.44,Iron);
            City.Pole(Clock+F*5.76+R*(J*5.56)+Up(48.),Clock+F*5.76+R*(J*5.56)+Up(57.),.62,.62,White,8);
        }
    }
    for(double S:{-1.,1.})
    {
        const FVector F=East*S;
        for(int32 J=-10;J<=10;++J)
        {
            const FVector A=P+F*13.14+South*(J*7.86);
            Facade(City,A,F,5.94,7.52,Glass,EMat::Glass);
            Facade(City,A+Up(10.51),F,5.92,3.13,Blue,EMat::Glass);
            City.Pole(A+South*3.84,A+South*3.84+Up(13.5),.65,.41,White,8);
            for(int32 K=0;K<8;++K)
            {
                const auto Arc=[&](int32 N)
                {return A+South*(2.97*FMath::Cos(N*PI/8.))+Up(3.7+2.97*FMath::Sin(N*PI/8.));};
                City.Tri(A+Up(3.7),Arc(K),Arc(K+1),Glass,EMat::Glass);
                City.Tri(A+Up(3.7),Arc(K+1),Arc(K),Glass,EMat::Glass);
                City.Pole(Arc(K),Arc(K+1),.37,.37,White,5);
            }
        }
        City.Board(P+F*14.+Up(8.39),F,63.,2.76,TEXT("SAN FRANCISCO  FERRY BUILDING"),Teal,Sun);
    }
}
void Wharf(FCity& City)
{
    for(int32 I=0;I<9;++I)
    {
        const double Length=I%3==0?164.:129.;
        const bool Main=I==4;
        const FVector A(10600.+I*200.,-1029.,6.08);
        Pier(City,A,-South,Length,Main?90.:58.);
        for(double S:{-1.,1.})
        {
            for(int32 J=0;J<4;++J)
            {
                const FVector P=A+East*(S*(Main?29.:17.))-South*(Length*(J+.91)*.205);
                const FColor Hue=J%2==0?Rust:Blue;
                const double H=J%2==0?9.6:8.1;
                City.Solid(P+Up(H*.5),{16.,Length*.201,H},J%2==0?Wood:Ivory,EMat::Timber);
                Gable(City,P+Up(H),-South,Length*.211,16.53,3.1,Hue,White);
                for(int32 K=-2;K<=2;++K)
                {
                    Facade(City,P-East*S*8.058+South*(K*4.5)+Up(4.),-East*S,3.71,4.74,Glass,EMat::Glass);
                    City.Pole(P-East*S*8.53+South*(K*4.5)+Up(6.95),
                              P-East*S*8.53+South*(K*4.5)+Up(7.25),.42,.48,Sun,6,EMat::Lamp);
                }
                City.Box(P-East*(S*9.1)+Up(6.5),{2.43,Length*.194,.27},Hue);
            }
            City.Box(A+East*(S*14.)+Up(5.),{.72,.72,10.},Iron);
            if(I<8) City.Floating(A+East*(S*56.)-South*84.-Up(A.Z),South,Main?Vermilion:Blue,I%2==0);
        }
        City.Board(A+Up(10.),South,29.1,3.16,Main?TEXT("FISHERMANS WHARF"):I==5?TEXT("PIER 39"):TEXT("PIER"),I%2?Blue:Rust,Sun);
    }
}
void Rock(FCity& City)
{
    const FVector O(11500.,-2150.,0.);
    const FVector F=Az(-.31),R=Right(F);
    const auto Edge=[&](int32 K,double T)
    {
        const double A=K*PI/22.;
        const double D=1.+.03*FMath::Sin(A*9.)+.05*FMath::Sin(A*4.);
        return O+(F*(FMath::Cos(A)*157.)+R*(FMath::Sin(A)*89.))*D*T;
    };
    const FVector Base=O+Up(25.);
    for(int32 K=0;K<44;++K)
    {
        const FVector A=Edge(K,1.)-Up(6.),B=Edge(K+1,1.)-Up(6.);
        const FVector C=Edge(K,.75)+Up(25.),D=Edge(K+1,.75)+Up(25.);
        City.Quad(A,B,D,C,Shade(Stone,.77+.07*(K%5)),EMat::Masonry);
        City.D.Floor(A,B,D,C,ESurface::Dirt);
        City.Tri(Base,C,D,Sage);
        City.D.Face(Base,C,D,ESurface::Dirt);
        const FVector L=(B-A).GetSafeNormal2D();
        City.D.Wall((A+B)*.5+Up(6.),FVector(FVector::Dist2D(A,B)+.24,1.2,14.),L,false);
        if(K%4==1)City.Pole(A,Edge(K,.78)+Up(21.),11.,4.,Stone,6,EMat::Masonry);
    }
    City.Solid(Base+Up(9.),{124.,34.,18.},Ivory,EMat::Masonry,F);
    City.Box(Base+Up(18.21),{125.,35.,.51},Iron,EMat::Matte,F);
    for(double S:{-1.,1.})
    {
        for(int32 J=-16;J<=16;++J)for(int32 K=0;K<3;++K)
            Facade(City,Base+R*S*17.09+F*(J*3.64)+Up(4.08+K*5.58),R*S,1.71,3.63,Iron);
        const FVector A=Base-F*47.+R*S*30.;
        City.Solid(A+Up(5.),{48.,19.,10.},Stone,EMat::Masonry,F);
        Gable(City,A+Up(10.),F,49.,20.,3.,Rust,Salt);
    }
    const FVector Light=Base+F*39.+R*39.;
    RoundWall(City,Light,4.2,14.);
    RoundWall(City,Light+Up(14.),3.1,16.);
    City.Pole(Light,Light+Up(25.),4.71,2.76,White,12,EMat::Masonry);
    City.Pole(Light+Up(25.),Light+Up(27.),3.93,3.93,Iron,16);
    City.Pole(Light+Up(27.),Light+Up(30.),2.8,2.8,Sun,12,EMat::Lamp);
    City.Pole(Light+Up(30.),Light+Up(33.),3.91,.21,Iron,12);
    const FVector Tank=Base-F*85.;
    for(int32 J=0;J<6;++J)
    {
        const FVector D=Az(J*PI/3.);
        City.Pole(Tank+D*9.,Tank+D*7.+Up(26.),.46,.39,Rust,6);
        City.D.Wall(Tank+D*8.75+Up(12.),{.95,.95,24.},East,false);
    }
    RoundWall(City,Tank+Up(24.),9.5,11.);
    City.Pole(Tank+Up(24.),Tank+Up(35.),9.5,9.5,Salt,24,EMat::Masonry);
    City.Pole(Tank+Up(35.),Tank+Up(39.),10.,.1,Stone,24);
}
void Park(FCity& City)
{
    const FVector Dome=Lot(9890.,310.)+Up(3.);
    City.Solid(Dome-Up(6.),{89.,43.,12.},Ivory,EMat::Masonry);
    City.Solid(Dome+Up(4.),{81.,22.,8.},Glass,EMat::Glass);
    Gable(City,Dome+Up(8.),East,83.,23.,7.,White,Ivory);
    for(int32 J=-12;J<=12;++J)for(int S:{-1,1})
    {
        const FVector Foot=Dome+East*(J*3.24)+South*(S*11.3);
        City.Pole(Foot,Foot+Up(8.),.23,.23,White);
        City.Pole(Foot+Up(8.),Foot-South*(S*11.3)+Up(15.),.21,.21,Ivory);
    }
    City.Pole(Dome,Dome+Up(17.),16.,16.,White,16);
    RoundWall(City,Dome,16.,17.);
    RoundWall(City,Dome+Up(17.),13.,6.);
    City.Pole(Dome+Up(17.),Dome+Up(23.),17.,9.,Glass,16,EMat::Glass);
    City.Pole(Dome+Up(23.),Dome+Up(30.),10.,1.,White,16);
    const FVector Mill=Lot(8690.,318.);
    RoundWall(City,Mill-Up(3.),8.,13.);
    RoundWall(City,Mill+Up(10.),6.,11.);
    City.Pole(Mill-Up(3.),Mill+Up(20.),9.,5.,Rust,12,EMat::Masonry);
    City.Pole(Mill+Up(20.),Mill+Up(29.),6.55,.24,Iron,12,EMat::Slate);
    const FVector Hub=Mill-South*6.21+Up(19.);
    for(int32 J=0;J<4;++J)
    {
        const FVector D=East*FMath::Cos(.44+J*.5*PI)+Up(FMath::Sin(.44+J*.5*PI));
        const FVector Y=South^D;
        City.Pole(Hub,Hub+D*17.,.41,.24,Wood,5);
        City.Quad(Hub+D*3.,Hub+D*17.,Hub+D*17.+Y*3.,Hub+D*3.+Y*3.,White);
        City.Quad(Hub+D*3.,Hub+D*3.+Y*3.,Hub+D*17.+Y*3.,Hub+D*17.,White);
    }
}
}

void Landmarks(FCity& City)
{
    const int32 Prior=City.Detail;
    City.Detail=0;
    Pyramid(City);
    Crown(City);
    Coit(City);
    Portal(City);
    Station(City);
    Wharf(City);
    Rock(City);
    Park(City);
    City.Detail=Prior;
}
}
