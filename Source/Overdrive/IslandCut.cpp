#include "IslandPrivate.h"

namespace OD::Aurora
{
// One lane of the bridge is a 64 m bascule and a retracting 40 m tongue.
// The adjacent road is continuous even when the right lane is in the air.
static void Hydraulics(FCity& City)
{
    FBascule& Lift=City.D.Bascule;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Gold=RGB(0xFCB42E),White=RGB(0xEFF6EB),Signal=RGB(0xFD4E27),Green=RGB(0x35FBCA);
    const FColor Iron=RGB(0x364456),Steel=RGB(0x88939C),Mat=RGB(0x555E66);
    Lift.FirstFace=City.D.Surfaces.Num();
    City.Detail=8;
    for(int32 K=0;K<2;++K)
    {
        City.PropKey=K;
        const double L=K?40.:64.;
        const FVector A=(K?Lift.Tongue():Lift.Hinge)-South*7.,B=A+East*L;
        City.D.Floor(A,B,B+South*14.,A+South*14.);
        City.Box(East*(L*.5)-Up(.61),FVector(L,14.,1.16),Iron,EMat::Metal,East,true);
        City.Quad(-South*7.,East*L-South*7.,East*L+South*7.,South*7.,K?Steel:Mat,EMat::Road);
        City.RoadMask(-South*7.,1.,1.,1.);
        for(int32 J=0;J<FMath::RoundToInt(L);J+=4)
        {
            const FVector V=East*(J+.17)+Up(.031);
            City.Stripe(V-South*6.9,V+South*6.9,.13,Iron);
            for(double S:{1.,-1.})
            {
                City.Stripe(V+South*(S*5.92),V+East*3.86+South*(S*5.92),.69,J%8?Signal:Gold);
                City.Box(V+East*1.84+South*(S*6.84)-Up(.54),FVector(3.5,.41,.73),J%8?Gold:Iron);
            }
        }
        if(K==0)
        {
            for(int32 J=0;J<6;++J)
                for(double S:{-1.,1.})
                {
                    const FVector Q=East*(8.+J*9.)+Up(.078);
                    City.Stripe(Q-East*3.8+South*(S*4.5),Q,.98,J<3?Green:Gold,EMat::Lamp);
                }
            for(double S:{-1.,1.})
            {
                City.Pole(South*(S*6.5),South*(S*7.42),1.11,1.1,Steel,9,EMat::Metal);
                City.Pole(South*(S*7.41),South*(S*7.56),.82,.02,Signal,9,EMat::Lamp);
            }
        }
    }
    City.PropKey=2;
    for(double S:{-1.,1.})
        City.Pole(South*(5.3*S),South*(5.3*S)+Up(4.25),.54,.54,White,9,EMat::Metal);
    City.PropKey=3;
    for(double S:{-1.,1.})
        for(int32 I=0;I<5;++I)
            City.Box(FVector(-1564.-I*16.,2031.+S*7.14,15.82),FVector(.83,.72,.59),Green,EMat::Neon);
    City.Detail=0;
    for(double S:{-1.,1.})
    {
        const FVector Jack=Lift.JackBase+South*(S*5.3);
        City.Pole(Jack-Up(.95),Jack+Up(2.34),1.14,1.02,Signal,9,EMat::Metal);
        City.Pole(Jack+Up(2.1),Jack+Up(2.67),1.17,1.02,Steel,9,EMat::Metal);
        City.Box(Jack-East*18.-Up(.48),FVector(39.,3.4,2.35),Iron,EMat::Metal,East,true);
        City.Box(Jack-East*18.+Up(.38),FVector(39.,3.53,.63),Gold,EMat::Metal,East,true);
        for(int32 I=0;I<5;++I)
        {
            const FVector Guide(-1564.-I*16.,2031.+S*7.14,14.);
            City.Box(Guide+Up(.77),FVector(.83,.75,1.63),Iron);
            City.Box(Guide+Up(1.45),FVector(.91,.76,.29),Gold,EMat::Lamp);
        }
    }
    // Control room and counterweights on the outside of the moving lane.
    const FVector Booth(-1568.,2047.,14.);
    City.Solid(Booth,FVector(16.,15.,7.),Iron);
    City.Solid(Booth+Up(6.84),FVector(13.,12.,6.8),Steel);
    City.Box(Booth+Up(8.37),FVector(15.3,14.2,3.79),RGB(0x1C4C62),EMat::Glass);
    City.Box(Booth+Up(10.53),FVector(16.4,15.6,.86),Gold,EMat::Metal,East,true);
    City.Text(Booth-South*7.61+Up(1.),-South,TEXT("CEDAR LIFT"),1.18,White);
    City.Pole(Booth+Up(10.74),Booth+Up(18.),.26,.12,White);
    City.Box(Booth+Up(18.),FVector(.47,.48,.44),Signal,EMat::Neon);
}

void FCity::CedarLift()
{
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Concrete=RGB(0xB2BEBB),Gold=RGB(0xFDB839),Ink=RGB(0x293848),Red=RGB(0xE94221);
    const FColor White=RGB(0xE8E9D4),Tar=RGB(0x475057),Green=RGB(0x25F1C9);
    auto Road=Ribbon({
         Flat(-2600.,1420.),Flat(-2600.,1590.),Flat(-2585.,1720.),Flat(-2534.,1840.),
         Flat(-2460.,1945.),Flat(-2385.,1995.),Flat(-2340.,2014.),Flat(-2305.,2020.),Flat(-2280.,2020.)
    },false,9.);
    for(int32 X=-2272;X<=-600;X+=8)
        Road.Add(Flat(X,2020.));
    const auto End=Ribbon({
         Flat(-600.,2020.),Flat(-430.,2020.),Flat(-280.,2040.),Flat(-30.,2120.),
         Flat(255.,2175.),Flat(464.,2175.),Flat(658.,2110.),Flat(768.,2000.),
         Flat(795.,1920.),Flat(800.,1830.),Flat(800.,1800.)
    },false,9.);
    for(int32 I=1;I<End.Num();++I) Road.Add(End[I]);
    const auto Elevation=[](double X,double Y)
    {
        return 4.06+9.94*Ramp(-2250.,-1690.,X)*(X>690.?Ramp(1816.,1936.,Y):1.);
    };
    for(FVector& P:Road) P.Z=Elevation(P.X,P.Y);
    Map.Roads.Add(Road);
    Map.RoadWidths.Add(36.f);
    Hydraulics(*this);
    TArray<FVector> Normals;
    for(int32 I=0;I<Road.Num();++I)
    {
        const FVector P=Road[FMath::Max(0,I-1)],Q=Road[FMath::Min(Road.Num()-1,I+1)];
        Normals.Add(Right(Q-P).GetSafeNormal2D());
    }
    // The landing fans out on the seaward side. The fence follows the
    // runoff, leaving the lanes open for long or slightly yawed jumps.
    const auto Runoff=[](double X){ return 32.*Ramp(-600.,-920.,X); };
    double SincePost=0.;
    for(int32 I=1;I<Road.Num();++I)
    {
        const FVector A=Road[I-1],B=Road[I],U=Normals[I-1],V=Normals[I];
        const FVector F=(B-A).GetSafeNormal2D();
        const double L=FVector::Dist2D(A,B);
        const bool LiftLane=A.X>=-1544.&&B.X<=-1440.;
        const double Outer=LiftLane?4.:18.;
        const FVector L1=A-U*18.,L2=B-V*18.,R1=A+U*Outer,R2=B+V*Outer;
        Quad(L1,L2,R2,R1,Tar,EMat::Road);
        RoadMask(L1,2.1,1.,1.);
        D.Floor(L1,L2,R2,R1);
        if((A.X< -2500.&&A.Y<1726.)||(A.X>746.&&B.Y<1841.)) continue;
        const FVector H=Up(1.49);
        Quad(L2-H,L1-H,R1-H,R2-H,Ink);
        SincePost+=L;
        if(A.Z>7.)
        {
            const FVector DeckCenter=(L1+L2+R1+R2)*.25-Up(1.15);
            D.Wall(DeckCenter,FVector(L+.36,18.+Outer,.95),F,false);
            if(SincePost>81.&&(A.X< -1600.||A.X> -1350.)&&Open(A,28.,48,48))
            {
                const double Length=A.Z-D.Bed(A.X,A.Y);
                Solid(A-Up(Length*.5+1.53),FVector(5.,12.,Length),Concrete,EMat::Matte,F,false);
                Box(A-Up(2.12),FVector(6.85,32.,1.69),Ink,EMat::Matte,F,true);
                SincePost=0.;
            }
        }
        for(double S:{-1.,1.})
        {
            const bool Launch=S>0.&&A.X> -2190.&&A.X< -1440.;
            const auto Mark=[&](double Offset,double Size,FColor Tint)
            {
                RoadLine(A+U*Offset+Up(.029),B+V*Offset+Up(.029),Size,Tint);
            };
            Mark(-5.91+S*.23,.17,Gold);
            if(I%2&&S<0.) Mark(-11.5,.22,White);
            if(!LiftLane||S<0.) Mark(S*16.84,.28,Launch?Gold:White);
            if(S>0.)
            {
                if(I%2||Launch) Mark(4.,Launch?.52:.22,Launch?Gold:White);
                if(A.X>=-1744.&&A.X< -1450.)
                {
                    const FVector Center=(A+B)*.5+South*4.;
                    Solid(Center+Up(.47),FVector(L+.03,.53,.95),Ink,EMat::Matte,F,false);
                    Box(Center+Up(.83),FVector(L,.57,.34),I%2?White:Gold,EMat::Lamp,F);
                }
            }
            const FVector P=S<0.?L1:R1,Q=S<0.?L2:R2;
            if(S>0.&&A.X>=-1440.&&B.X<=-600.)
            {
                const FVector Tip=P+South*Runoff(P.X),Next=Q+South*Runoff(Q.X);
                const FVector Across=(Next-Tip).GetSafeNormal2D(),Out=Right(Across);
                const double Span=FVector::Dist2D(Tip,Next);
                Quad(P,Q,Next,Tip,RGB(0x556168),EMat::Road);
                RoadMask(P,2.,1.,1.);
                D.Floor(P,Q,Next,Tip);
                Quad(Tip-H,Next-H,Q-H,P-H,Ink);
                Quad(Tip-H,Next-H,Next,Tip,Ink);
                if(A.X==-1440.) Quad(P-H,Tip-H,Tip,P,Concrete);
                const FVector Center=(Tip+Next)*.5;
                Box(Center+Up(.77),FVector(Span+.16,.75,1.54),Concrete,EMat::Matte,Across);
                Box(Center+Up(1.17)-Out*.41,FVector(Span+.08,.14,.41),I%2?Red:Gold,EMat::Lamp,Across);
                D.Wall(Center+Up(2.34),FVector(Span+.3,.71,5.2),Across,false);
                Pole(Tip+Up(1.3),Tip+Up(4.98),.18,.14,Ink,5);
                for(double Z:{1.9,2.9,3.9,4.86})
                    Pole(Tip+Up(Z),Next+Up(Z),.066,.066,Z>4.?Gold:Ink,4);
                if(I%4==0)
                    Box(Center-Up(1.45)-South*Runoff(Center.X)*.5,FVector(1.29,Runoff(Center.X)+1.,1.4),Ink,EMat::Matte,East,true);
                continue;
            }
            Quad(P-H,Q-H,Q,P,Ink);
            if(LiftLane&&S>0.) continue;
            const FVector High=P+Up(1.24),Cap=Q+Up(1.24);
            Quad(P,Q,Cap,High,Concrete);
            Quad(High,Cap,Cap+V*(S*.50),High+U*(S*.50),Ink);
            Quad(P-H,High+U*(S*.50),Cap+V*(S*.50),Q-H,Concrete);
            Quad(P-U*(S*.09)+Up(.59),Q-V*(S*.09)+Up(.59),Cap-V*(S*.09),High-U*(S*.09),
                 I%4==0?White:(Launch?Gold:Red));
            D.Wall((P+Q)*.5+Up(.5),FVector(L+.32,.51,1.66),F,false);
            if(I%4==0) Box(High,FVector(.72,.56,.23),Launch?Gold:White,EMat::Lamp,F);
            if(A.Z<8.&&Open(P,19.,48,48))
            {
                FVector Root=P+U*(S*6.),Base=Q+V*(S*6.);
                Root.Z=D.Bed(Root.X,Root.Y)-.09;
                Base.Z=D.Bed(Base.X,Base.Y)-.09;
                Quad(P,Q,Base,Root,Concrete);
                D.Floor(P,Q,Base,Root,ESurface::Gravel);
            }
        }
    }

    for(int32 J=0;J<5;++J)
    {
        const double X=-2008.+J*45.;
        for(double S:{-1.,1.})
        {
            const FVector Point(X,2031.,Elevation(X,2031.)+.08);
            const FVector Wing(X-5.,2031.+S*4.32,Elevation(X-5.,2031.)+.08);
            Stripe(Wing,Point,1.21,Green,EMat::Lamp);
        }
    }
    for(double X:{-2150.,-1808.})
    {
        const FVector Foot(X,2038.43,Elevation(X,2031.));
        Solid(Foot+Up(5.),FVector(.76,.84,11.),Ink,EMat::Matte,East,false);
        const FVector C=Foot-South*7.54+Up(9.13);
        Board(C,-East,14.72,3.12,X< -1900.?TEXT("LIFT / 116"):TEXT("COMMIT"),Ink,Green);
        D.Wall(C,FVector(1.,14.72,3.12),East,false);
    }
    Paint(FVector(-1638.,2031.,14.042),East,TEXT("JUMP"),3.12,Gold);
    for(int32 I=1;I<=8;++I)
    {
        const double X=-1480.+I*100.;
        const FVector P(X,2031.,14.064);
        const double Far=7.+Runoff(X);
        RoadLine(P-South*6.29,P+South*(Far-1.),.64,Gold);
        const FString Label=FString::Printf(TEXT("%d M"),I*100);
        Paint(P+East*4.1,East,*Label,2.14,White);
        Pole(P+South*Far,P+South*Far+Up(6.91),.13,.12,Ink,6);
        Board(P+South*Far+Up(6.76),-East,6.78,2.49,*Label,Ink,Gold);
    }
}
}
