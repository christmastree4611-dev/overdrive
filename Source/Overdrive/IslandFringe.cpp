#include "IslandPrivate.h"

namespace OD::Aurora
{
void BuildBoardwalk(FCity& City);

void FCity::Course()
{
    const FColor White=RGB(0xEFEBDC), Asphalt=RGB(0x4B4F56);
    const FColor Hot=RGB(0xF14A29);
    Slab(FVector(1700.,0.,3.96),FVector(1400.,44.,.14),Asphalt,EMat::Road);
    for(double Y:{-20.,-10.,0.,10.,20.})
        Stripe(FVector(1000.,Y,4.04),FVector(2400.,Y,4.04),.25,White);
    for(int32 I=0;I<=12;++I)
    {
        const double X=1060.+I*100.;
        Stripe(FVector(X,-20.,4.045),FVector(X,20.,4.045),I==0||I==12 ? 1.5:.20,White);
        for(double Sign:{-1.,1.})
        {
            const FVector P(X,Sign*23.,4.);
            Box(P+Up(1.35),FVector(.75,.75,2.7),I%2 ? White:Hot);
            Box(P+Up(2.72),FVector(.75,.75,.26),RGB(0x34DBEF),EMat::Lamp);
        }
    }
    Slab(FVector(1700.,320.,3.96),FVector(1340.,446.,.14),Asphalt,EMat::Road);
    for(double R:{26.,45.,63.,84.,105.,130.})
        Ring(FVector(1290.,340.,4.052),R,.36,White,96);
    for(int32 I=0;I<17;++I)
    {
        const FVector Base(1100.+I*43.,140.,4.04);
        const FVector P=Base+FVector(0.,I%2?5.:-5.,0.);
        Loose(P,EProp::Cone);
    }
    for(double Sign:{-1.,1.})
    {
        for(int32 I=0;I<4;++I)
            Loose(FVector(1060.+400.*I,Sign*27.,4.),EProp::Sign,FVector::RightVector,
                  I==0?TEXT("START"):I==1?TEXT("400"):I==2?TEXT("800"):TEXT("END"));
        for(int32 I=0;I<6;++I)
            Loose(FVector(2410.,Sign*(6.1+I*3.95),4.),EProp::Fence,FVector::RightVector);
    }
    JumpPark();
    for(int32 I=0;I<20;++I)
    {
        const double H=.03+.009*I;
        const FVector A(2020.+I*7.,136.,4.035),B=A+FVector(.84,0.,H),C=A+FVector(1.68,0.,0.);
        const FVector R(0.,14.,0.);
        for(int32 J=0;J<2;++J)
        {
            const FVector P=J==0 ? A : B,Q=J==0 ? B : C;
            Quad(P-R,Q-R,Q+R,P+R,I%2 ? White:Hot);
            D.Floor(P-R,Q-R,Q+R,P+R);
        }
    }
}

void FCity::Airport()
{
    const FColor Concrete=RGB(0x878B90), White=RGB(0xE7E8DF);
    Slab(FVector(-1700.,0.,3.96),FVector(1400.,74.,.15),RGB(0x51555D),EMat::Road);
    Slab(FVector(-1700.,-265.,3.95),FVector(1200.,425.,.13),Concrete);
    for(double Y:{-35.,35.})
    {
        Stripe(FVector(-2400.,Y,4.055),FVector(-1000.,Y,4.055),.36,White);
        for(int32 I=0;I<=70;++I)
            Box(FVector(-2400.+20.*I,Y,4.18),FVector(.45,.45,.28),RGB(0xB8EFFF),EMat::Lamp);
    }
    for(int32 I=0;I<28;++I)
        Stripe(FVector(-2380.+I*50.,0.,4.06),FVector(-2355.+I*50.,0.,4.06),.85,White);
    for(double X:{-2370.,-1050.})
        for(int32 I=-6;I<=6;++I)
            if(I!=0) Stripe(FVector(X,I*5.,4.055),FVector(X+26.,I*5.,4.055),2.65,White);
    Solid(FVector(-1150.,-320.,37.),FVector(21.,21.,66.),RGB(0xD8D7D3));
    Solid(FVector(-1150.,-320.,71.),FVector(43.,43.,11.),RGB(0x264256),EMat::Glass);
    Box(FVector(-1150.,-320.,77.),FVector(48.,48.,2.),RGB(0xDDDAD4));
    Pole(FVector(-1150.,-320.,77.),FVector(-1150.,-320.,98.),.72,.2,White);
}

void FCity::Outskirts()
{
    Course();
    Airport();
    Apron();
    GrandPrix();
    Terminal();
    Beach();
    Marina();
    ShoreTrails();
    RallyScenery();
    AirStation();
    Farm();
    Lake();
    Speedway();
    AirTrial();
    StackRush();
    Causeways();
    CedarLift();
    Wilderness();
    IslandForests();
    Beltway();
    Concourse();
    for(int32 I=-28;I<=28;++I)
    {
        if(I==2 || I==10) continue;
        const FVector P(80.*I,I==-27?-890.:-841.,3.9);
        Palms(P,Gen.FRandRange(10.f,16.f));
        Palms(P+FVector(17.,-7.,0.),Gen.FRandRange(7.f,11.f));
    }
    Reef();
    Crawl();
    Inspection();
    Paddock();
    LightRail();
    BuildBoardwalk(*this);
}
}
