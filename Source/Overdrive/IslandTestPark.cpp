#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::BankTest()
{
    const FColor Coral=RGB(0xF35935),White=RGB(0xF1E9D8),Charcoal=RGB(0x27364B);
    const FColor Mint=RGB(0x44E6D0),Blue=RGB(0x25618D);
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    constexpr double Center=-491.,Base=4.077,Radius=23.;
    constexpr int32 Steps=18;
    TArray<FVector> Spine;
    for(double X=1040.;X<=1920.;X+=10.) Spine.Add(FVector(X,Center,Base));
    Map.Roads.Add(Spine);
    Map.RoadWidths.Add(20.f);

    const auto Arc=[&](double X,double I,double Sign)
    {
        const double Angle=I/Steps*1.458;
        const double Weight=Ramp(1100.,1280.,X)*Ramp(1880.,1700.,X);
        return FVector(X,Center+Sign*(10.+Radius*FMath::Sin(Angle)),Base+Weight*Radius*(1.-FMath::Cos(Angle)));
    };
    for(int32 J=1;J<Spine.Num();++J)
    {
        const double X=Spine[J-1].X,Y=Spine[J].X;
        const FVector A=Spine[J-1],B=Spine[J],W=South*10.;
        const bool Boost=X>=1110.&&X<1160.;
        D.Floor(A-W,B-W,B+W,A+W,ESurface::Stunt,.94f,Boost?.67f:0.f);
        Quad(A-W,B-W,B+W,A+W,Boost?Blue:Charcoal,EMat::Road);
        if(Boost)
        {
            for(double S:{-1.,1.})
                Quad(A+W*(S*.89)+Up(.04),A+East*2.+W*(S*.89)+Up(.04),
                     A+East*8.+Up(.04),A+East*6.+Up(.04),Mint,EMat::Lamp);
        }
        else if(J%2==0) Stripe(A+Up(.025),B+Up(.025),.18,White);
        for(double S:{-1.,1.})
        {
            for(int32 I=0;I<Steps;++I)
            {
                const FVector Start=Arc(X,I,S),End=Arc(Y,I,S),Left=Arc(X,I+1,S),RightEdge=Arc(Y,I+1,S);
                const FColor Tint=I==Steps-1 ? (J%2?Coral:White) : I%6==0?Blue:Charcoal;
                Quad(Start,End,RightEdge,Left,Tint,I==Steps-1?EMat::Matte:EMat::Road);
                D.Floor(Start,End,RightEdge,Left,ESurface::Stunt,.97f);
            }
            const FVector P=Arc(X,Steps,S),Q=Arc(Y,Steps,S);
            Pole(P,Q,.17,.17,Mint,4,EMat::Lamp);
            if(J%4==0&&P.Z>5.)
                Pole(FVector(P.X,P.Y+S,3.79),P,.47,.38,Blue,5);
        }
    }
    for(double S:{-1.,1.})
    {
        Loose(FVector(1060.,Center+S*13.,Base),EProp::Sign,South,TEXT("BANK"));
        Paint(FVector(1084.,Center+S*4.,Base+.035),East,TEXT("83"),4.6,White);
    }

    // Surface comparison lanes use identical distances and markings. Start from
    // either end, brake at a stripe and compare telemetry under the same weather.
    constexpr ESurface Types[]={ESurface::Ice,ESurface::Gravel,ESurface::Sand,ESurface::Dirt};
    const FColor MaterialTint[]={RGB(0xA0DAED),RGB(0x88898A),RGB(0xE9CD94),RGB(0xA9734F)};
    static const TCHAR* Names[]={TEXT("ICE"),TEXT("GRIT"),TEXT("SAND"),TEXT("DIRT")};
    Slab(FVector(2150.,Center,3.96),FVector(460.,134.,.19),Charcoal,EMat::Road);
    for(int32 J=0;J<4;++J)
    {
        const double Y=Center+(J-1.5)*30.;
        Slab(FVector(2150.,Y,4.026),FVector(342.,26.,.12),MaterialTint[J],
             J==0 ? EMat::Gloss:EMat::Matte,Types[J]);
        Paint(FVector(1956.,Y,4.086),East,Names[J],4.6,White);
        Paint(FVector(2344.,Y,4.086),-East,Names[J],4.6,White);
        for(int32 I=0;I<=6;++I)
        {
            const double X=2000.+I*50.;
            for(double S:{-1.,1.})
            {
                const FVector Marker(X,Y+S*11.5,4.111);
                Stripe(Marker-South*1.35,Marker+South*1.35,.48,White);
            }
        }
    }
    for(double Y:{Center-60.,Center-30.,Center,Center+30.,Center+60.})
    {
        for(double X:{1972.,2328.}) Loose(FVector(X,Y,4.056),EProp::Post);
        Stripe(FVector(1930.,Y,4.075),FVector(2370.,Y,4.075),.19,White);
    }
}

void FCity::TestSigns()
{
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Dark=RGB(0x213349),White=RGB(0xE4ECEC),Hot=RGB(0xF8593B),Lime=RGB(0xD8F25D);
    const auto Beam=[&](double X,double Y,double W,const TCHAR* Title)
    {
        for(double S:{-1.,1.})
        {
            const FVector P(X,Y+W*S,4.);
            Solid(P+Up(5.5),FVector(.71,.71,11.),Dark);
            Box(P+Up(2.),FVector(.75,.75,1.7),Hot);
        }
        Box(FVector(X,Y,14.84),FVector(1.,W*2.+1.,1.16),Dark,EMat::Matte,East,true);
        Board(FVector(X-.74,Y,14.85),-East,W*2.,3.16,Title,Dark,Lime);
        Board(FVector(X+.74,Y,14.85),East,W*2.,3.16,Title,Dark,White);
    };
    Beam(1012.,0.,24.,TEXT("VECTOR / PROVING GROUNDS"));
    Beam(2260.,0.,25.,TEXT("1200 M"));
    Beam(1062.,-320.,16.,TEXT("LOOP  /  BOOST"));
    for(int32 J=0;J<4;++J)
    {
        const FString Label=FString::Printf(TEXT("0%d"),J+1);
        Paint(FVector(1046.,(J-1.5)*10.,4.062),East,*Label,3.6,White);
    }
    for(int32 I=0;I<=12;++I)
    {
        const double X=1060.+100.*I;
        if(I%2==0) continue;
        const FString Distance=FString::Printf(TEXT("%04d"),100*I);
        for(double S:{-1.,1.})
            Board(FVector(X,S*23.,8.),-East,5.7,2.4,*Distance,Dark,Lime);
    }
    Paint(FVector(1058.,140.,4.081),East,TEXT("SLALOM"),3.72,White);
    Paint(FVector(1290.,340.,4.074),East,TEXT("VECTOR"),6.2,White);
    for(int32 I=0;I<3;++I)
    {
        const FString Title=FString::Printf(TEXT("RAMP %d"),I+1);
        Paint(FVector(1610.,240.+96.*I,4.091),East,*Title,3.29,White);
    }
    Paint(FVector(1980.,136.,4.061),East,TEXT("TRAVEL"),3.46,White);
    for(double X:{1120.,1340.,1560.,1780.,2000.,2220.})
        for(double S:{-1.,1.})
            Light(FVector(X,S*32.,4.),-South*S,11.);
}
}
