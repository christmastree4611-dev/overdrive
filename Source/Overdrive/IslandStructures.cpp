#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::Viaduct(const TArray<FVector>& Line,bool Main)
{
    const double Width=Main?24.:13.5;
    Lane(Line,Width,Main?2:6);
    const FColor Steel=RGB(0x405267),Rail=RGB(0xADB8BD),Orange=RGB(0xE65B36),Mint=RGB(0x39D2CA);
    double Span=0.;
    for(int32 I=1;I<Line.Num();++I)
    {
        const FVector A=Line[I-1],B=Line[I],C=(A+B)*.5;
        const FVector X=(B-A).GetSafeNormal2D(),R=Right(X),W=R*(Width*.5);
        const double L=FVector::Dist2D(A,B);
        Span+=L;

        // Deck fascia and soffit. The upper surface is sampled by Lane.
        Quad(A-W-Up(.68),A+W-Up(.68),B+W-Up(.68),B-W-Up(.68),Steel);
        if(C.Z>10. && FMath::Abs(B.Z-A.Z)<.96)
            D.Wall(C-Up(1.12),FVector(L,Width,.92),X,false);
        for(double Sign:{-1.,1.})
        {
            const FVector P=A+W*Sign,Q=B+W*Sign;
            Quad(P-Up(.73),Q-Up(.73),Q,P,Orange);
            if(!Main && (C.Y<-767. || C.Y>-734.)) continue;
            if(Main && (FMath::Abs(C.X)>2270. ||
               (Sign<0. && FMath::Abs(C.X)>1110. && FMath::Abs(C.X)<1380.))) continue;
            const FVector Rim=R*(Sign*.43);
            Quad(P,Q,Q+Up(.84),P+Up(.84),Rail);
            Quad(P+Rim,Q+Rim,Q+Rim+Up(.84),P+Rim+Up(.84),Steel);
            Quad(P+Up(.84),Q+Up(.84),Q+Rim+Up(.84),P+Rim+Up(.84),Rail);
            Quad(P-Rim*.01+Up(.31),Q-Rim*.01+Up(.31),Q-Rim*.01+Up(.52),P-Rim*.01+Up(.52),Steel);
            D.Wall((P+Q)*.5+Rim*.5+Up(.43),FVector(L+.20,.46,.86),X,false);
            if(I%3==0)
                Box(P+Rim*.5+Up(.88),FVector(.87,.37,.12),Mint,EMat::Lamp,X);
        }

        if(Span>=85. && C.Z>10.)
        {
            Span=0.;
            // Never plant a column in the path of an existing street.
            if(!Open(C,9.,0,40)) continue;
            const double H=C.Z-5.6;
            Solid(FVector(C.X,C.Y,3.9+H*.5),FVector(4.,Width*.33,H),Rail,EMat::Matte,X);
            Box(C-Up(1.31),FVector(4.5,Width-.5,1.35),Steel,EMat::Matte,X,true);
            for(double Sign:{-1.,1.})
                Pole(C-Up(6.),C+W*(Sign*.81)-Up(1.25),.95,.91,Rail,6);
        }
    }
    if(!Main) return;
    for(int32 I=-10;I<=10;++I)
    {
        const FVector Base(I*160.,-700.,22.);
        for(double Sign:{-1.,1.}) Light(Base+FVector(0.,Sign*12.33,.16),FVector(0.,-Sign,0.),8.2);
    }
    for(double X:{-1040.,1040.})
    {
        const FVector SpanBase(X,-700.,22.);
        for(double Sign:{-1.,1.})
            Solid(SpanBase+FVector(0.,Sign*12.61,5.4),FVector(.61,.61,10.8),Steel);
        Box(SpanBase+Up(10.),FVector(.92,25.8,.85),Steel,EMat::Matte,FVector::ForwardVector,true);
        for(double Sign:{-1.,1.})
        {
            const FVector Face=FVector::ForwardVector*Sign;
            Board(SpanBase+Face*.65+Up(10.),Face,22.,3.1,TEXT("COBALT SKYWAY"),Steel,RGB(0xADDCDF));
        }
    }
}

void FCity::Tunnel()
{
    constexpr double West=1260.,East=1830.;
    constexpr double Mid=(West+East)*.5,Length=East-West;
    const FColor Stone=RGB(0xA59E90),Inner=RGB(0x777A80),Accent=RGB(0xEE6D30),StripeColor=RGB(0xE2DBCB);
    const FColor Steel=RGB(0x37485B), Sand=RGB(0xDCAB73),Warm=RGB(0xFFD996),Blue=RGB(0x39C7E2);
    const FVector Center(Mid,1800.,4.);

    // The main expressway continues under a cut-and-cover section. A second
    // traversable ground surface follows both embankments and the roof above it.
    for(double Sign:{-1.,1.})
    {
        const FVector Out(0.,Sign,0.);
        Solid(Center+Out*19.1+Up(6.3),FVector(Length,3.4,12.8),Inner);
        Box(Center+Out*17.12+Up(.59),FVector(Length,.78,1.35),Stone);
        D.Wall(Center+Out*17.12+Up(.59),FVector(Length,.78,1.35),FVector::ForwardVector,false);
        Box(Center+Out*17.35+Up(2.16),FVector(Length,.25,.55),Accent);
        Box(Center+Out*17.35+Up(3.1),FVector(Length,.25,.25),StripeColor);
        const FVector A=Center+Out*21.+Up(14.)-FVector(Length*.5,0.,0.);
        const FVector B=A+FVector(Length,0.,0.);
        const FVector C=B+Out*43.-Up(14.17),E=A+Out*43.-Up(14.17);
        Quad(A,B,C,E,Sand);
        D.Floor(A,B,C,E,ESurface::Dirt);
        for(double X=West+13.;X<East;X+=26.)
        {
            const FVector F(X,1800.,4.);
            Box(F+Out*17.26+Up(6.5),FVector(.29,.28,12.2),Steel);
            Box(F+Out*11.+Up(12.25),FVector(15.,.63,.18),Warm,EMat::Lamp,FVector::ForwardVector,true);
            if(Owner) D.StreetLight(F+Out*11.+Up(12.),Warm,618.f,28.f);
            Box(F+Out*16.75+Up(1.52),FVector(2.34,.35,.20),Blue,EMat::Lamp);
        }
    }
    Box(Center+Up(13.2),FVector(Length,42.,1.6),Inner,EMat::Matte,FVector::ForwardVector,true);
    D.Wall(Center+Up(13.2),FVector(Length,42.,1.6));
    Stripe(FVector(West,1800.,18.015),FVector(East,1800.,18.015),42.,Sand);
    for(double Sign:{-1.,1.})
    {
        const FVector X=FVector::ForwardVector*Sign;
        const FVector Face=Center+X*(Length*.5);
        for(double Y:{-1.,1.})
        {
            const FVector Out(0.,Y,0.);
            const FVector A=Face+Out*20.85;
            Tri(A,A+Up(14.),A+Out*43.,Stone);
            // Staggered retaining walls shield the triangular end cuts.
            for(int32 K=0;K<7;++K)
            {
                const double H=(7.-K)*2.;
                Solid(A+Out*(K*6.1+3.0)+Up(H*.5),FVector(1.25,6.11,H),Stone);
            }
            Solid(Face+Out*19.4+Up(7.),FVector(1.6,4.25,14.),Stone);
            Box(Face+X*.88+Out*17.56+Up(6.),FVector(.22,.33,12.),Blue,EMat::Lamp);
        }
        Board(Face+X*.95+Up(13.41),X,34.7,3.05,TEXT("BASIN TUNNEL"),Steel,StripeColor);
    }
}
}
