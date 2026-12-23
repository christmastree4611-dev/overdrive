#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::OutlyingTerrain()
{
    // Grade the airfield and farmland directly in the height grid shared by
    // the landscape, tyre probes, map and water-depth shader.
    for(int32 J=0;J<=NY;++J)
        for(int32 I=0;I<=NX;++I)
        {
            const double X=X0+Grid*I,Y=Y0+Grid*J;
            float& Height=D.Height[I+J*(NX+1)];
            if(X>3920.&&X<5060.&&Y>-120.&&Y<1680.)
            {
                const double U=FMath::Abs(X-4490.),V=FMath::Abs(Y-780.);
                const double Strip=Ramp(172.,89.,U)*Ramp(852.,736.,V);
                const double Field=(X<4490.?Ramp(482.,390.,U):Ramp(450.,286.,U))*Ramp(686.,485.,V);
                const double Approach=Ramp(3950.,4010.,X)*Ramp(96.,37.,V)*Ramp(4230.,4180.,X);
                Height=float(FMath::Lerp(double(Height),9.5,FMath::Max3(Strip,Field,Approach)));
            }
            if(X>1660.&&X<3220.&&Y>2800.&&Y<3700.)
            {
                const double DX=FMath::Max(0.,FMath::Abs(X-2440.)-320.);
                const double DY=Y-3250.;
                const double Offset=FMath::Sqrt(DX*DX+DY*DY)-308.;
                const double GradeZ=19.+FMath::Clamp(Offset,-27.,0.)*.43;
                const double Blend=Ramp(123.,54.,FMath::Abs(Offset));
                Height=float(FMath::Lerp(double(Height),GradeZ,Blend));
            }
            if(X>-2460.&&X<-1820.&&Y>1560.&&Y<=1780.)
            {
                const double Field=Ramp(311.,262.,FMath::Abs(X+2140.))*Ramp(97.,70.,FMath::Abs(Y-1665.));
                Height=float(FMath::Lerp(double(Height),Grade,Field));
                if(Y>=1660.&&FMath::Abs(X+2140.)<=40.) Height=float(Grade);
            }
            if(X>-1740.&&X<-1300.&&Y>=620.&&Y<=1140.)
            {
                const double U=(X+1520.)/157.,V=(Y-837.)/136.;
                const double Rim=FMath::Sqrt(U*U+V*V)+.065*FMath::Sin(X*.046)*FMath::Cos(Y*.029);
                const double Feed=FMath::Abs(X+1486.+15.*FMath::Cos(Y*.018));
                const double Channel=Ramp(94.,34.,Feed)*Ramp(848.,928.,Y)*Ramp(1140.,1050.,Y);
                const double Lake=Ramp(1.21,.69,Rim);
                const double Bottom=-17.5+4.5*FMath::Cos(X*.016+Y*.026);
                Height=float(FMath::Lerp(double(Height),Bottom,FMath::Max(Lake,Channel)));
                if(Y<=680.&&FMath::Abs(X+1520.)<=90.) Height=float(Grade);
            }
        }
}

void FCity::Farm()
{
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Cream=RGB(0xF2E9D5),Ruby=RGB(0xB84D38),Tin=RGB(0x74808C),Iron=RGB(0x3E4B54);
    const FColor Straw=RGB(0xE5B368),Leaf=RGB(0x58813D),Wood=RGB(0xAB7850);
    const FVector Center=Flat(-2140.,1665.);
    Lane({Flat(-2140.,1800.),Center},17.,2);
    Lane({Flat(-2380.,1665.),Center,Flat(-1900.,1665.)},15.,4);

    const auto Barn=[&](FVector Q,double W,double L,double H,FColor PaintColor)
    {
        const FVector Top=Q+Up(H),Peak=Top+Up(H*.47);
        Solid(Q+Up(H*.5),FVector(W,L,H),PaintColor);
        for(double S:{-1.,1.})
        {
            const FVector Side=South*(L*.5*S);
            const FVector A=Top+Side-East*(W*.5+1.),B=Top+Side+East*(W*.5+1.);
            const FVector Ridge=Peak+Side;
            const FVector Ledge=Top+East*((W*.5+1.)*S);
            const FVector End=South*(L*.5+1.);
            Tri(A,B,Ridge,PaintColor);
            Quad(Ledge-End,Ledge+End,Peak+End,Peak-End,Tin,EMat::Metal);
            D.Floor(Ledge-End,Ledge+End,Peak+End,Peak-End);
            const FVector Door=Q+Side+South*(S*.12)+Up(H*.4);
            Box(Door,FVector(W*.44,.23,H*.80),Iron);
            Box(Door+Up(H*.39),FVector(W*.47,.32,.61),Cream);
            for(double T:{-1.,1.})
            {
                Box(Door+East*(T*W*.22),FVector(.51,.33,H*.8),Cream);
                Box(Door+East*(T*W*.38),FVector(W*.16,.32,H*.36),Cream);
                Box(Door+East*(T*W*.38)+South*(S*.14),FVector(W*.135,.17,H*.27),Iron,EMat::Glass);
                Pole(Door+South*(S*.19)-East*(T*W*.21)-Up(H*.36),
                     Door+South*(S*.19)+East*(T*W*.21)+Up(H*.36),.14,.14,Cream,4);
            }
        }
        for(double T:{-1.,1.})
        {
            const FVector F=Q+East*W*(T*.5);
            for(int32 J=-3;J<=3;++J)
                Box(F+South*(L*J*.15)+Up(H*.52),FVector(.28,.42,H*1.04),Cream);
        }
    };

    // The main barn, equipment shed and silos sit clear of the service loop.
    Barn(Center+FVector(-98.,-47.,0.),38.,32.,13.,Ruby);
    Barn(Center+FVector(142.,48.,0.),28.,26.,9.,RGB(0x698479));
    Barn(Center+FVector(-134.,-46.,0.),19.,23.,8.,Cream);
    Board(Center+FVector(-98.,-30.5,12.55),South,23.,3.1,TEXT("HELIOS FARM"),Iron,Cream);
    for(int32 I=0;I<3;++I)
    {
        const FVector Silo=Center+FVector(-65.+I*13.,-51.,0.);
        const double H=I==0?21.:16.;
        Pole(Silo,Silo+Up(H),5.6,5.6,Cream,14);
        Pole(Silo+Up(H),Silo+Up(H+4.),5.9,.36,Tin,14);
        for(double Z=2.;Z<H;Z+=4.) Pole(Silo+Up(Z),Silo+Up(Z+.38),5.72,5.72,Tin,14);
        D.Wall(Silo+Up(H*.5),FVector(9.5,9.5,H));
        Loose(Silo+South*12.,EProp::Crate);
    }
    for(double T:{-1.,1.})
    {
        const FVector P=Center+East*(T*15.)+South*81.;
        Pole(P,P+Up(6.),.26,.24,Wood,5);
        Board(P+Up(4.8),South,9.4,1.75,TEXT("HELIOS"),Iron,Straw);
    }

    FRandomStream Seeds(15780);
    const auto Field=[&](double X,double Y,double W,bool Trees)
    {
        const FVector Mid=Center+FVector(X,Y,-.016);
        const FColor Rows=Trees?Leaf:Straw;
        Stripe(Mid-East*(W*.5),Mid+East*(W*.5),47.,Shade(Rows,.68));
        for(int32 K=1;K<W/5.;++K)
        {
            const FVector Row=Mid+East*(K*5.-W*.5)+Up(.035);
            const FColor Tint=Shade(Rows,Seeds.FRandRange(.80f,1.08f));
            Stripe(Row-South*22.,Row+South*22.,3.2,Tint);
            if(Trees)
                for(double T=-16.;T<=16.;T+=8.)
                {
                    const FVector Root=Row+South*T;
                    const double H=Seeds.FRandRange(3.5f,5.8f);
                    Pole(Root,Root+Up(H*.71),.23,.16,Wood,4);
                    Pole(Root+Up(H*.30),Root+Up(H*.63),1.3,2.21,Tint,5);
                    Pole(Root+Up(H*.63),Root+Up(H),2.21,.01,Shade(Tint,1.16),5);
                }
            else
            {
                const FVector N=Row-South*22.,S=Row+South*22.;
                Quad(N-East*1.4,S-East*1.4,S+Up(.78),N+Up(.78),Tint);
                Quad(N+Up(.78),S+Up(.78),S+East*1.4,N+East*1.4,Shade(Tint,.91));
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector A=Mid+South*(S*24.);
            for(double T=-W*.5;T<=W*.5;T+=6.)
                Box(A+East*T+Up(.61),FVector(.16,.16,1.25),Wood);
            for(double H:{.54,1.02}) Box(A+Up(H),FVector(W,.15,.19),Cream);
        }
    };
    Field(-194.,-43.,75.,true);
    Field(122.,-43.,208.,false);
    Field(-139.,42.,166.,false);
    Field(67.,42.,71.,true);
    for(int32 I=0;I<8;++I)
    {
        const FVector P=Center+FVector(177.+I*6.,32.+Seeds.FRandRange(-8.f,10.f),1.85);
        Pole(P-South*1.3,P+South*1.3,1.88,1.88,Straw,10);
        for(double S:{-1.,1.}) Pole(P+South*(1.31*S),P+South*(1.34*S),1.88,.001,Shade(Straw,.86),10);
        D.Wall(P,FVector(3.36,2.55,3.65));
    }
}

void FCity::Lake()
{
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor PineWood=RGB(0xB88956),Sand=RGB(0xD0C3A6),Blue=RGB(0x24798E),Cream=RGB(0xEFEAEC);
    const FVector Entry=Flat(-1520.,600.),Top=Flat(-1520.,681.);
    const FVector End(-1520.,755.,-2.15);
    Lane({Entry,Top,End},18.,1);
    for(double S:{-1.,1.})
    {
        const FVector W=East*(S*8.5);
        Stripe(Top+W+Up(.023),End+W+Up(.023),.29,Cream);
        Loose(Entry+South*29.+East*(S*12.),EProp::Sign,East,TEXT("LAKE"));
    }
    for(int32 I=0;I<2;++I)
    {
        const FVector P=FVector(-1550.-I*12.,767.,1.05);
        const FVector Start(P.X,681.,4.);
        const FVector A=P-South*33.;
        Quad(Start-East*2.3,Start+East*2.3,A+East*2.3,A-East*2.3,PineWood);
        D.Floor(Start-East*2.3,Start+East*2.3,A+East*2.3,A-East*2.3);
        Slab(P-Up(.19),FVector(4.6,66.,.38),PineWood,EMat::Matte,ESurface::Gravel);
        for(int32 J=-3;J<=3;++J)
        {
            const FVector Stem=P+South*(J*10.);
            for(double S:{-1.,1.})
            {
                const FVector Q=Stem+East*(S*2.1);
                Pole(Q-Up(17.),Q+Up(.71),.23,.25,PineWood);
                Pole(Q+Up(.60),Q+Up(.83),.27,.25,Cream);
                D.Wall(Q-Up(7.9),FVector(.5,.5,17.),East,false);
            }
        }
    }
    Slab(FVector(-1560.,659.,3.92),FVector(52.,45.,.18),Sand);
    Board(FVector(-1560.,637.,8.2),-South,21.,3.2,TEXT("CEDAR LAKE"),Blue,Cream);
    for(double S:{-1.,1.}) Pole(Flat(-1560.+S*8.,637.),Flat(-1560.+S*8.,637.)+Up(4.),.16,.16,PineWood);
}
}
