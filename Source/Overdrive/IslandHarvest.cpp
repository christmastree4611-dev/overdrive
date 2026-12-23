#include "IslandVale.h"

namespace OD::Aurora::Vale
{
namespace
{
struct FHarvest
{
    FCity& City;
    FIslandData& Land;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Red=RGB(0xAE3C2B),Orange=RGB(0xD46335),Cream=RGB(0xFFF1D7),Ink=RGB(0x334350);
    const FColor Jade=RGB(0x267567),Pale=RGB(0xBCBDB5),Brass=RGB(0xC79953),Roof=RGB(0x415362);
    const FColor Yellow=RGB(0xFFD244),Timber=RGB(0x724D33),Mint=RGB(0x94E396);

    explicit FHarvest(FCity& In):City(In),Land(In.D) {}

    void Barn(FVector O,FVector F,double Half,double Width,FColor Hue,const TCHAR* Name)
    {
        // Drive through the open gables. The bottom chord spans the entire
        // roof, keeping even the widest headers clear of the uprights.
        const FVector X=F.GetSafeNormal2D(),Y=Right(X);
        const auto P=[&](double A,double B,double C) {return O+X*A+Y*B+Up(C);};
        const auto Box=[&](double A,double B,double C,double DX,double DY,double H,FColor Shade0)
        {
            City.Box(P(A,B,C),FVector(DX,DY,H),Shade0,EMat::Matte,X,true);
        };
        for(double S:{-1.,1.})
        {
            City.Solid(P(0.,S*Width,4.15),FVector(Half*2.,.65,11.86),Hue,EMat::Matte,X,false);
            Box(0.,S*Width,.65,2.*Half,.88,1.81,Ink);
            Box(0.,S*Width,9.85,2.*Half+1.94,1.21,.48,Cream);
            const double E=Half+1.15;
            const auto Top=[&](double Across,double Z)
            {
                return P(0.,S*Across,Z);
            };
            const FVector A=Top(Width+.62,9.84),B=Top(Width*.74,14.),C=Top(0.,17.38);
            const auto Sheet=[&](FVector L,FVector R)
            {
                const FVector DX=X*(S*E);
                City.Quad(L-DX,L+DX,R+DX,R-DX,Roof,EMat::Metal);
                for(int32 J=-6;J<=6;++J)
                    City.Pole(L+X*(E*J/6.),R+X*(E*J/6.),.105,.105,J%6?Pale:Cream,4);
            };
            Sheet(A,B);
            Sheet(B,C);
            const FVector Face=X*(S*Half);
            City.Solid(O+Face+Up(10.18),FVector(.72,Width*2.,1.68),Hue,EMat::Matte,X,false);
            for(double Side:{-1.,1.})
            {
                const FVector A0=P(S*Half,Side*Width,10.82);
                const FVector A1=P(S*Half,Side*Width*.74,14.);
                const FVector A2=P(S*Half,0.,17.38);
                City.Quad(A0,A1,A2,O+Face+Up(10.82),Hue);
                City.Pole(A0,A1,.19,.19,Cream,4);
                City.Pole(A1,A2,.19,.19,Cream,4);
                Box(S*(Half+.33),Side*(Width-.48),4.61,1.1,.78,10.8,Cream);
                City.Box(P(S*(Half+.38),Side*(Width-.48),7.9),FVector(1.21,.94,1.62),Mint,EMat::Lamp,X);
            }
            City.Board(O+Face+X*(S*.49)+Up(12.43),X*S,Width*1.42,2.62,Name,Ink,Cream);
            for(int32 I=-4;I<=4;++I)
            {
                const double A3=I*Half*.25;
                Box(A3,S*Width,4.82,.42,1.,10.1,Cream);
                if(I==4) continue;
                const double B3=A3+.125*Half;
                Box(B3,S*Width,7.46,Half*.18,.86,1.66,Ink);
                Box(B3,S*Width,7.46,.15,.92,1.77,Cream);
                if(I%2==0)
                {
                    const FVector Brace=P(A3,S*(Width-.46),7.6);
                    City.Pole(Brace,Brace-Y*(S*2.63)+Up(2.82),.21,.21,Cream,4);
                }
            }
        }
        for(int32 I=-2;I<=2;++I)
        {
            const double Along=I*Half*.5;
            Box(Along,0.,10.61,.55,Width*2.,.58,Cream);
            City.Box(P(Along,0.,10.18),FVector(.65,4.9,.22),Cream,EMat::Lamp,X);
        }
        Box(0.,0.,17.4,2.*Half+2.54,.58,.61,Red);
        Box(0.,0.,18.57,Half*.62,2.65,2.87,Hue);
        Box(0.,0.,20.07,Half*.65,3.1,.41,Roof);
        if(City.Owner) Land.StreetLight(O+Up(9.93),Cream,304.f,18.f);
    }

    void Elevator()
    {
        const FVector P=At(636.,675.,11.96);
        City.Slab(P-Up(.68),FVector(122.,107.,1.32),Pale,EMat::Matte,ESurface::Gravel);
        for(int32 I=0;I<5;++I)
        {
            const FVector Q=P+East*(16.6*I-35.);
            const double H=I==0||I==4?31.:39.;
            City.Pole(Q-Up(.6),Q+Up(H),7.75,7.75,Pale,14,EMat::Metal);
            City.Pole(Q+Up(H),Q+Up(H+4.76),8.12,.76,Jade,14);
            City.Pole(Q+Up(H+4.76),Q+Up(H+6.42),1.34,1.34,Pale,8);
            Land.Wall(Q+Up(H*.5),FVector(13.75,13.75,H));
            for(double Z:{1.1,6.24,11.39,17.31,23.65,H-2.31})
                City.Pole(Q+Up(Z),Q+Up(Z+.22),7.9,7.9,Ink,14);
            City.Pole(Q+Up(23.69),Q+Up(27.2),7.89,7.89,Orange,14);
            City.Pole(Q+Up(H+4.76),Q+Up(49.),.94,.94,Ink,7);
            City.Text(Q-South*7.98+Up(15.1),-South,I==0?TEXT("V"):I==1?TEXT("A"):I==2?TEXT("L"):I==3?TEXT("E"):TEXT("5"),4.39,Cream);
        }
        const FVector Top=P+Up(49.);
        City.Solid(Top,FVector(92.,4.66,4.37),Ink,EMat::Metal,East,false);
        City.Box(Top+Up(2.41),FVector(94.,6.1,.43),Jade);
        City.Box(Top-Up(1.02),FVector(91.,4.96,.38),Yellow,EMat::Lamp);
        const FVector Tower=P+East*42.;
        City.Solid(Tower+Up(29.),FVector(10.27,13.15,58.),Jade,EMat::Matte,East);
        City.Box(Tower+Up(52.1),FVector(13.97,16.04,6.05),Cream);
        City.Box(Tower+Up(52.1),FVector(14.43,16.48,3.34),Ink,EMat::Glass);
        City.Box(Tower+Up(58.91),FVector(3.,3.,1.87),Orange,EMat::Lamp);
        for(double S:{-1.,1.})
        {
            const FVector Loading=P+South*(25.*S);
            City.Solid(Loading+Up(11.1),FVector(85.,23.,1.62),Jade,EMat::Metal,East,false);
            for(double X:{-39.,-14.,14.,39.})
            {
                const FVector Post=Loading+East*X+South*(10.5*S);
                City.Solid(Post+Up(5.57),FVector(1.13,1.15,11.3),Ink,EMat::Metal,East,false);
                City.Box(Post+Up(1.94),FVector(1.27,1.28,2.85),Yellow);
                City.Stripe(Loading+East*X-South*8.,Loading+East*X+South*8.,.3,Cream);
            }
        }
    }

    void Airstrip()
    {
        const FColor Grass=RGB(0x6E923D),Wheat=RGB(0xB3B255);
        const FVector Center=At(505.,786.,12.);
        City.Slab(Center-Up(.74),FVector(450.,36.,1.48),Grass,EMat::Matte,ESurface::Grass);
        for(int32 I=-15;I<15;++I)
        {
            const FVector A=Center+East*(I*15.)+Up(.028);
            if(I%2==0) City.Stripe(A,A+East*15.,35.9,Shade(Grass,1.12));
            if(I>-13&&I<12) City.Stripe(A+Up(.026),A+East*7.+Up(.026),.46,Cream);
            for(double S:{-1.,1.})
            {
                const FVector P=A+South*(S*17.42)+Up(.031);
                City.Stripe(P,P+East*15.,.43,Wheat);
                City.Box(P+Up(.08),FVector(.47,.44,.17),I%3?Cream:Mint,EMat::Lamp);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector End=Center+East*(S*221.)+Up(.073);
            for(int32 I=-5;I<=5;++I)
                if(I) City.Stripe(End+South*(I*2.21),End+South*(I*2.21)-East*(13.*S),1.58,Cream);
            City.Paint(End-East*(34.*S),-East*S,S>0.?TEXT("27"):TEXT("09"),6.28,Cream);
            for(double Edge:{-1.,1.})
            {
                const FVector P=End+South*(Edge*20.);
                City.Box(P+Up(.36),FVector(.92,.85,.65),Orange,EMat::Lamp);
            }
        }
        City.Slab(At(501.,687.,11.31),FVector(34.,164.,1.34),RGB(0xB39E7A),EMat::Matte,ESurface::Gravel);
        City.Slab(At(463.,724.,11.26),FVector(159.,86.,1.42),Grass,EMat::Matte,ESurface::Grass);
        Barn(At(425.,710.,11.97),South,18.,15.4,Jade,TEXT("SKY SEED"));
        City.Paint(At(501.,651.,12.027),South,TEXT("FIELD  09"),2.47,Cream);
        const FVector Pole=At(319.,749.,11.55);
        City.Solid(Pole+Up(6.11),FVector(.41,.41,13.1),Cream,EMat::Metal,East,false);
        for(int32 I=0;I<7;++I)
        {
            const FVector A=Pole+East*(I*.84)+Up(12.4-.02*I*I);
            const FVector B=Pole+East*((I+1)*.84)+Up(12.4-.02*(I+1)*(I+1));
            City.Pole(A,B,.89-.08*I,.81-.08*I,I%2?Cream:Orange,8);
        }
        City.Box(Pole+Up(13.),FVector(.43,.42,.48),Red,EMat::Lamp);
    }

    void Transfer()
    {
        const FColor Green=RGB(0x51DABC),Dust=RGB(0xA99566),White=RGB(0xF9F4DA);
        // A shallow lip at each side of the grass runway carries the
        // orchard buggy to the loading apron without a kerb impact.
        const auto Road=[&](FVector A,FVector B,FVector C,FVector D)
        {
            City.Quad(A,B,C,D,Dust,EMat::Road);
            City.RoadMask(A,8.,-1.,-1.);
            Land.Floor(A,B,C,D,ESurface::Gravel);
        };
        Road(At(367.,804.,12.),At(460.,804.,12.),At(410.,842.,11.46),At(323.,842.,11.46));
        Road(At(383.5,767.,11.97),At(542.5,767.,11.97),At(542.5,768.,12.),At(383.5,768.,12.));
        Road(At(542.5,678.,11.97),At(575.,678.,11.94),At(575.,728.5,11.94),At(542.5,751.,11.97));
        Road(At(542.5,751.,11.97),At(575.,728.5,11.94),At(587.,745.,11.46),At(542.5,765.,11.46));

        const FVector Start=At(340.,876.,11.502),Tip=At(587.,700.,12.013);
        City.Ring(Start,7.61,.39,Green,52,EMat::Lamp);
        City.Ring(Start,7.23,.14,White,52);
        City.Paint(Start,East,TEXT("LOAD"),2.84,Green);
        City.Paint(Start-East*11.,East,TEXT("GRAIN"),2.27,White);
        City.Ring(Tip,7.07,.43,Yellow,52,EMat::Lamp);
        City.Ring(Tip,6.79,.11,White,52);
        City.Stripe(Tip-South*4.,Tip+South*4.,8.97,Ink);
        for(int32 I=-8;I<=8;++I)
        {
            const FVector A=Tip+East*(I*.51)+Up(.017);
            City.Stripe(A-South*3.89,A+South*3.89,.23,Brass,EMat::Metal);
        }
        for(double S:{-1.,1.})
        {
            City.Stripe(Tip+FVector(-4.6,4.1*S,.029),Tip+FVector(4.6,4.1*S,.029),.32,Yellow);
            City.Stripe(Tip+FVector(4.6*S,-4.1,.029),Tip+FVector(4.6*S,4.1,.029),.32,Yellow);
        }
        City.Paint(Tip-East*12.,East,TEXT("TIP"),2.75,Yellow);
        City.Board(At(596.4,700.,23.1),-East,14.7,1.97,TEXT("GRAIN  IN"),Ink,Yellow);
        const auto Guide=[&](FVector Q,FVector Aim)
        {
            const FVector F=Aim.GetSafeNormal2D();
            for(double S:{-1.,1.})
                City.Stripe(Q+Right(F)*(2.14*S)+Up(.16),Q+F*2.28+Up(.17),.41,White);
        };
        for(int32 I=0;I<4;++I)
            Guide(At(351.+I*13.,864.-I*12.,11.46+.54*Ramp(842.,804.,864.-I*12.)),East-South);
        for(int32 I=0;I<6;++I)
            Guide(At(475.+I*15.,761.-I*8.41,11.97),East-South*.56);
    }

    void Yard(const FPass& Lane,int32 Index,double Half,FColor Hue,const TCHAR* Name)
    {
        if(!Lane.Path.IsValidIndex(Index+2)) return;
        const FVector F=Lane.Path[Index+2]-Lane.Path[Index-2];
        Barn(Lane.Path[Index],F,Half,Lane.Half+3.9,Hue,Name);
    }
};
}

void FValley::Harvest()
{
    FHarvest Farm(City);
    Farm.Yard(Route[3],70,23.3,Farm.Red,TEXT("HARVEST"));
    Farm.Yard(Route[3],201,14.5,Farm.Jade,TEXT("MILL  2"));
    Farm.Yard(Route[2],77,23.1,Farm.Orange,TEXT("CITRUS"));
    Farm.Yard(Route[2],635,18.9,Farm.Red,TEXT("ORCHARD"));
    Farm.Elevator();
    Farm.Airstrip();
    Farm.Transfer();
}
}
