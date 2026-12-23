#include "IslandPrivate.h"

namespace OD::Aurora
{
// Low-speed suspension and traction course west of the apron. The shapes
// are contact geometry, so tread width, axle spacing and travel all matter.
void FCity::Crawl()
{
    constexpr double Base=4.078;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Ink=RGB(0x283548),White=RGB(0xE6E7DF),Gold=RGB(0xFFA92C),Red=RGB(0xFA532B);
    const FColor Steel=RGB(0x697882),Blue=RGB(0x357BAD),Mint=RGB(0x2FEAB9),Gravel=RGB(0x978672);
    Slab(FVector(977.,358.,3.992),FVector(85.,383.,.12),RGB(0x697174),EMat::Road);
    static const TCHAR* Names[]={TEXT("FLEX"),TEXT("ROCK"),TEXT("CLIMB"),TEXT("LINE")};
    for(int32 I=0;I<4;++I)
    {
        const double X=950.+18.*I;
        const FVector Start(X,195.,Base);
        Paint(Start,South,Names[I],2.45,White);
        Paint(FVector(X,510.,Base),-South,Names[I],2.45,White);
        for(double S:{-1.,1.})
        {
            const FVector A=Start+East*(S*8.63);
            Stripe(A,A+South*315.,.24,White);
            for(int32 J=0;J<5;++J)
                if(S>0. || I==0)
                    Loose(A+South*(20.+J*67.),EProp::Cone);
        }
        for(double Y:{213.,492.})
        {
            const FVector Marker(X+7.39,Y,Base);
            Pole(Marker,Marker+Up(3.41),.11,.10,Steel,5);
            Board(Marker+Up(2.9),Y<265.?-South:South,5.78,1.87,Names[I],Ink,Mint);
        }
    }

    // Taper to a flat apron at every section boundary. The staggered crowns
    // exercise cross-axle articulation while a second lane uses random stones.
    const double Offsets[]={-4.35,-1.72,-.63,0.,.63,1.72,4.35};
    for(int32 LaneID=0;LaneID<2;++LaneID)
    {
        const bool Rock=LaneID==1;
        const double X=Rock?968.:950.;
        FRandomStream Stones(78155);
        for(int32 SectionID=0;SectionID<3;++SectionID)
        {
            const double StartY=228.+87.*SectionID,Length=60.;
            const int32 Count=Rock?51:48;
            FVector Previous[7],Next[7];
            for(int32 J=0;J<=Count;++J)
            {
                const double T=double(J)/Count;
                const double Envelope=Ramp(0.,.08,T)*Ramp(1.,.92,T);
                for(int32 K=0;K<7;++K)
                {
                    const double Xp=Offsets[K],Y=StartY+Length*T;
                    const double Peak=Rock?Stones.FRandRange(.04f,.29f+.16f*SectionID):
                        (.18+.16*SectionID)*(1.+(Xp<0.?-1.:1.)*FMath::Sin(T*PI*12.));
                    const double Profile=K==0||K==6 ? 0. : K==3&&!Rock ? .18:1.;
                    Next[K]=FVector(X+Xp,Y,Base+Envelope*Peak*Profile);
                }
                if(J>0)
                    for(int32 K=0;K<6;++K)
                    {
                        const FVector A=Previous[K],B=Previous[K+1],C=Next[K+1],E=Next[K];
                        const FColor Tint=Rock?Shade(Gravel,Stones.FRandRange(.75f,1.23f)):
                                          (K==1||K==4?((J-1)/4+K)%2?Gold:Blue:Steel);
                        Tri(A,B,C,Tint);
                        Tri(A,C,E,Rock?Shade(Tint,.89):Tint);
                        D.Floor(A,B,C,E,Rock?ESurface::Gravel:ESurface::Asphalt);
                    }
                for(int32 K=0;K<7;++K) Previous[K]=Next[K];
            }
        }
    }

    // Three slopes measured in percent grade. Separate rails on the fourth
    // lane become progressively narrower, with unrestrained drops to sand.
    constexpr double Grades[]={.15,.30,.50},Widths[]={1.62,1.16,.76};
    for(int32 I=0;I<3;++I)
    {
        const double Y=228.+87.*I,H=24.*Grades[I];
        const double Along[]={0.,24.,36.,60.},Rise[]={0.,H,H,0.};
        const FString Label=FString::Printf(TEXT("%02d"),FMath::RoundToInt(100.*Grades[I]));
        Paint(FVector(986.,Y-4.,Base),South,*Label,2.78,Gold);
        for(int32 J=0;J<3;++J)
        {
            const FVector A(986.,Y+Along[J],Base+Rise[J]),B(986.,Y+Along[J+1],Base+Rise[J+1]);
            const FVector W=East*5.39;
            Quad(A-W,A+W,B+W,B-W,Steel,EMat::Road);
            D.Floor(A-W,A+W,B+W,B-W,ESurface::Asphalt);
            for(double S:{-1.,1.})
            {
                const FVector P=A+W*S,Q=B+W*S;
                const FVector Start(P.X,P.Y,Base),End(Q.X,Q.Y,Base);
                if(J==0) Tri(P,Q,End,Ink);
                else if(J==2) Tri(Start,P,Q,Ink);
                else Quad(P,Q,End,Start,Ink);
                if(J==1) D.Wall((Start+End)*.5+Up(H*.46),FVector(.25,11.92,H*.9),East,false);
                else for(int32 Part=1;Part<8;++Part)
                {
                    const double Block=H*Part/8.;
                    const FVector Foot=FMath::Lerp(Start,End,(Part+.5)/8.);
                    const FVector BeamBase=J==0?Foot:Start+End-Foot;
                    D.Wall(BeamBase+Up(Block*.46),FVector(.28,2.97,Block*.9),East,false);
                }
                Stripe(P+Up(.03),Q+Up(.03),.36,I==2?Red:White);
                Stripe(A+Up(.036)+East*(S*.92),B+Up(.036)+East*(S*.92),.082,White);
                if(J==1)
                {
                    Pole(P-Up(H),P+Up(1.24),.19,.16,Gold,5);
                    Pole(Q-Up(H),Q+Up(1.24),.19,.16,Gold,5);
                    Pole(P+Up(1.24),Q+Up(1.24),.13,.13,Gold,5);
                }
            }
        }

        Slab(FVector(1004.,Y+30.,4.003),FVector(13.8,64.,.154),Gravel,EMat::Matte,ESurface::Sand);
        const double Beam=Widths[I],Top=Base+1.72+I*.51;
        for(double S:{-1.,1.})
        {
            const FVector W=East*(Beam*.5);
            const double X=1004.+S*.98;
            const FVector Rail[]={FVector(X,Y,Base+.036),FVector(X,Y+10.,Top),
                                  FVector(X,Y+50.,Top),FVector(X,Y+60.,Base+.036)};
            for(int32 K=0;K<3;++K)
            {
                const FVector P=Rail[K],Q=Rail[K+1],Low=Up(.25);
                Quad(P-W,P+W,Q+W,Q-W,K==1?White:Gold,EMat::Metal);
                D.Floor(P-W,P+W,Q+W,Q-W);
                Quad(P-W,Q-W,Q-W-Low,P-W-Low,Ink);
                Quad(P+W,P+W-Low,Q+W-Low,Q+W,Ink);
                Stripe(P+W*S+Up(.015),Q+W*S+Up(.015),.093,Red);
            }
            for(int32 K=0;K<=5;++K)
            {
                const FVector P=Rail[1]+South*(8.*K);
                Box(P-Up((Top-Base)*.5),FVector(Beam*.84,.58,Top-Base),Ink);
            }
        }
    }
}
}
