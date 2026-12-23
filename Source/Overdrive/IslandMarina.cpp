#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::Floating(FVector P,FVector Axis,FColor Accent,bool Yacht)
{
    if(Yacht) D.Wall(P+Up(.27),FVector(11.6,3.48,2.06),Axis);
    if(!Owner) return;
    const int32 Last=Detail;
    Detail=6;
    PropKey=D.Floaters.Add({nullptr,P,Axis,Yacht?9.:1.1});
    const FVector Side=Right(Axis);
    const FColor White=RGB(0xEEE8D3),Steel=RGB(0x3E5163),Tint=RGB(0x19506D);
    if(Yacht)
    {
        const auto V=[&](double X,double Y,double Z) {return Axis*X+Side*Y+Up(Z);};
        const double Hull[][2]={{-6.8,1.47},{-5.,1.97},{.5,2.13},{3.4,1.7},{5.5,.94},{7.45,.03}};
        for(int32 I=1;I<int32(UE_ARRAY_COUNT(Hull));++I)
        {
            const double X=Hull[I-1][0],Y=Hull[I][0],W=Hull[I-1][1],E=Hull[I][1];
            Quad(V(X,-W,1.39),V(Y,-E,1.39),V(Y,E,1.39),V(X,W,1.39),White);
            for(double S:{-1.,1.})
            {
                const FVector A=V(X,W*S,1.4),B=V(Y,E*S,1.4);
                Quad(A,B,B-Up(.54),A-Up(.54),White);
                Quad(A-Up(.54),B-Up(.54),V(Y-.6,E*S*.7,-1.3),V(X-.6,W*S*.7,-1.3),Accent);
                Pole(A+Up(.44),B+Up(.44),.04,.04,Steel,4);
                Pole(A,A+Up(.44),.05,.05,Steel,4);
            }
        }
        Box(V(-.9,0.,1.72),FVector(6.6,2.82,.67),White,EMat::Matte,Axis);
        Box(V(-.94,0.,2.17),FVector(6.39,2.65,.52),Tint,EMat::Glass,Axis);
        Box(V(-.86,0.,2.47),FVector(6.62,2.8,.14),White,EMat::Matte,Axis);
        Pole(V(1.,0.,1.31),V(1.,0.,16.),.15,.073,Steel);
        Pole(V(.88,0.,3.1),V(-5.52,0.,3.1),.1,.1,Steel);
        Tri(V(.92,0.,15.6),V(.92,0.,3.29),V(-5.47,.24,3.29),White);
        Tri(V(1.26,0.,13.3),V(1.26,0.,2.9),V(6.49,.21,2.02),Accent);
        Quad(V(.98,0.,16.),V(.98,0.,15.19),V(-.8,.2,15.03),V(-.8,.2,15.77),Accent);
    }
    else
    {
        Pole(-Up(.54),Up(.51),.66,.57,Accent,8);
        Pole(Up(.5),Up(1.38),.58,.22,White,8);
        Pole(Up(1.37),Up(2.12),.24,.18,Accent,7);
        Box(Up(2.18),FVector(.34,.34,.24),Accent,EMat::Neon);
    }
    Detail=Last;
}

void FCity::Marina()
{
    const FVector North=-FVector::RightVector,East=FVector::ForwardVector;
    const FColor Blue=RGB(0x225F85),Bright=RGB(0xF6ECDB),Orange=RGB(0xEA562A),Mint=RGB(0x24CB9B);
    const FColor Wood=RGB(0xB8895E),Ochre=RGB(0xEEA02D);
    TArray<FVector> Launch;
    for(int32 I=0;I<=43;++I)
    {
        const double Y=-800.-I*5.;
        double Z=4.08-6.2*Ramp(-867.,-1015.,Y);
        for(double Dx:{-13.,0.,13.}) Z=FMath::Max(Z,D.Bed(800.+Dx,Y)+.105);
        Launch.Add(FVector(800.,Y,Z));
    }
    Lane(Launch,25.,5);
    for(double S:{-1.,1.})
    {
        for(int32 I=1;I<Launch.Num();++I)
        {
            const FVector A=Launch[I-1]+East*S*12.4,B=Launch[I]+East*S*12.4;
            Stripe(A+Up(.045),B+Up(.045),.63,(I/2)%2 ? Orange:Bright);
            Quad(A,B,B-Up(1.25),A-Up(1.25),Wood);
        }
        Loose(FVector(800.+S*15.,-886.,4.),EProp::Sign,East,TEXT("RAMP"));
        for(int32 I=0;I<4;++I)
            Floating(FVector(800.+S*33.,-1040.-64.*I,0.),North,S<0?Orange:Mint,false);
    }
    Paint(FVector(800.,-860.,4.132),North,TEXT("MARINA"),3.5,Bright);
    const FVector P(899.,-1093.,1.63);
    const auto Dock=[&](FVector Base,double W,double L)
    {
        Box(Base-Up(.52),FVector(W,L,1.04),Wood,EMat::Matte,East,true);
        D.Wall(Base-Up(.97),FVector(W,L,1.94),East);
    };
    Dock(P,9.,152.);
    for(int32 I=0;I<5;++I)
    {
        const double Y=-1031.-I*32.;
        Dock(FVector(923.,Y,1.63),41.,4.5);
        Floating(FVector(918.,Y-7.,0.),-East,I%2?Blue:Orange,true);
        Floating(FVector(936.,Y-7.,0.),-East,I%2?Mint:Ochre,true);
        for(double X:{901.,941.})
            Pole(FVector(X,Y,-4.),FVector(X,Y,2.62),.21,.21,Bright,6);
    }
    // A sloped marina access links the mooring fingers with the shoreline.
    const FVector Start(899.,-903.,4.12),End(899.,-1017.,1.63);
    for(int32 I=0;I<19;++I)
    {
        FVector A=FMath::Lerp(Start,End,I/19.),B=FMath::Lerp(Start,End,(I+1)/19.);
        A.Z=FMath::Max(A.Z,D.Bed(A.X,A.Y)+.11);
        B.Z=FMath::Max(B.Z,D.Bed(B.X,B.Y)+.11);
        const FVector R=East*4.5;
        Quad(A-R,B-R,B+R,A+R,Wood);
        D.Floor(A-R,B-R,B+R,A+R,ESurface::Gravel);
    }
    Solid(FVector(933.,-910.,4.04),FVector(33.,21.,7.82),Bright);
    Box(FVector(933.,-910.,8.24),FVector(35.,23.,1.0),Blue);
    Board(FVector(933.,-922.,6.),North,29.,3.23,TEXT("PORT AURORA"),Blue,Bright);

    for(int32 I=0;I<13;++I)
    {
        const double Y=1100.+I*93.;
        const double X=-1570.-100.*FMath::Cos(Y*.008);
        const FVector Tangent=FVector(.8*FMath::Sin(Y*.008),1.,0.).GetSafeNormal();
        for(double Sign:{-1.,1.})
        {
            const FVector Marker=FVector(X,Y,0.)+Right(Tangent)*Sign*56.;
            if(D.Bed(Marker.X,Marker.Y)<-1.)
                Floating(Marker,Tangent,Sign>0?Orange:Mint,false);
        }
        if(I!=3&&I!=6&&I!=9) continue;
        double Low=X,High=X+196.;
        for(int32 Step=0;Step<12;++Step)
        {
            const double ProbeX=(Low+High)*.5;
            if(D.Bed(ProbeX,Y)>0.) High=ProbeX; else Low=ProbeX;
        }
        Dock(FVector(Low-21.,Y,1.36),46.,6.);
        Dock(FVector(Low-43.,Y,1.36),4.,29.);
        for(double Side:{-1.,1.})
            Pole(FVector(Low-43.,Y+Side*12.,-4.),FVector(Low-43.,Y+Side*12.,2.43),.28,.28,Bright,6);
        if(I!=9) Floating(FVector(Low-35.,Y-9.,0.),North,Blue,true);
        const FVector Hut(Low+20.,Y,D.Bed(Low+20.,Y));
        Solid(Hut+Up(1.39),FVector(16.,21.,8.04),Wood);
        Box(Hut+Up(5.57),FVector(18.,23.,.59),Blue,EMat::Matte,East,true);
        Board(Hut-East*8.2+Up(3.6),-East,19.,2.43,TEXT("CEDAR"),Blue,Bright);
    }
}
}
