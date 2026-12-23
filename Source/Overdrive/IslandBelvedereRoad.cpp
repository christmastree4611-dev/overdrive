#include "IslandBelvederePrivate.h"

namespace OD::Aurora::Belvedere
{
void FDowns::Rail(FVector A,FVector B,FColor Hue,bool Fence)
{
    const FVector F=(B-A).GetSafeNormal2D();
    const double Width=FVector::Dist2D(A,B);
    City.Quad(A-Up(.36),B-Up(.36),B+Up(.63),A+Up(.63),Hue);
    City.Quad(A+Up(.63),B+Up(.63),B+Up(.79),A+Up(.79),Cream);
    City.Pole(A+Up(.98),B+Up(.98),.097,.097,Steel,4);
    Land.Wall((A+B)*.5+Up(.59),FVector(Width+.39,.65,Fence?3.72:1.83),F,false);
    if(Fence)
    {
        City.Pole(B+Up(.44),B+Up(3.12),.087,.086,Iron,4);
        City.Pole(A+Up(3.),B+Up(3.),.041,.041,Chrome,4);
    }
}

double CrossSlope(double X)
{
    return -.0835123*Ramp(5272.,5183.,X);
}

void FDowns::Viaduct()
{
    // Join the outside of Cutwater at its easternmost bend. Match its
    // descent across both lanes before rolling onto the level viaduct.
    const auto& Hill=City.Map.Roads[82];
    int32 Join=0;
    for(int32 I=1;I<Hill.Num();++I) if(Hill[I].X>Hill[Join].X) Join=I;
    const FVector Zero=Hill[Join];
    TArray<FVector> Route=Ribbon({
        {Zero.X,Zero.Y,0.},{5230.,3390.,0.},{5390.,3372.,0.},{5590.,3280.,0.},
        {5750.,3090.,0.},{5830.,2790.,0.},{5940.,2460.,0.},{6110.,2220.,0.},
        {6180.,1990.,0.},{6180.,1730.,0.},{6100.,1460.,0.},{6090.,1310.,0.},
        {6090.,1170.,0.},{6090.,1060.,0.},{6090.,980.,0.}
    },false,6.);
    double Along=0.;
    TArray<FVector> Side;
    for(int32 I=0;I<Route.Num();++I)
    {
        FVector& P=Route[I];
        if(I) Along+=FVector::Dist2D(P,Route[I-1]);
        P.Z=FMath::Lerp(Zero.Z,32.,Ramp(94.,2270.,Along))+.03245*Along*Ramp(78.,16.,Along);
        const FVector F=Route[FMath::Min(I+1,Route.Num()-1)]-Route[FMath::Max(I-1,0)];
        Side.Add(Right(F).GetSafeNormal2D()+Up(CrossSlope(P.X)));
    }
    City.Map.Roads.Add(Route);
    City.Map.RoadWidths.Add(float(2.*EntryHalf));
    const FVector Lift=Up(.014),Mark=Up(.068),Drop=Up(2.43);
    for(int32 I=1;I<Route.Num();++I)
    {
        const FVector A=Route[I-1],B=Route[I],U=Side[I-1],V=Side[I],P=(A+B)*.5;
        const FVector L=A-U*EntryHalf,G=B-V*EntryHalf,H=B+V*EntryHalf,R=A+U*EntryHalf;
        Land.BankedFloor(L,G,H,R);
        City.Quad(L+Lift,G+Lift,H+Lift,R+Lift,Slate,EMat::Road);
        City.RoadMask(L+Lift,1.78,1.,1.);
        const bool Span=P.X>5205.&&P.Y>1410.;
        const bool Merge=P.X<5195.||P.Y<1001.||FMath::Abs(P.Y-1140.)<21.;
        if(!Merge&&I%3) City.RoadLine(A+Mark,B+Mark,.162,Cream);
        if(Span)
        {
            City.Quad(L-Drop,R-Drop,H-Drop,G-Drop,Navy);
            if(I%16==0)
            {
                const double Height=P.Z-Land.Bed(P.X,P.Y);
                const FVector F=(B-A).GetSafeNormal2D();
                City.Solid(P-Up(Height*.5+2.41),FVector(4.72,7.62,Height),Stone,EMat::Matte,F,false);
                City.Box(P-Up(3.5),FVector(5.06,24.02,2.33),Emerald,EMat::Matte,F,true);
                for(double S:{-1.,1.})
                    City.Pole(P-Up(12.41),P+Right(F)*(8.11*S)-Up(4.),2.1,1.49,Stone,7);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector Q=A+U*(EntryHalf*S),T=B+V*(EntryHalf*S);
            if(Span) City.Quad(Q,T,T-Drop,Q-Drop,Stone);
            // Eastbound turn from the viaduct onto the garden bridge.
            if(S>0.&&FMath::Abs(P.Y-1880.)<19.) continue;
            if(Merge) continue;
            City.RoadLine(Q-U*(S*.54)+Mark,T-V*(S*.54)+Mark,.19,White);
            if(I%3==0) City.RoadLine(A+U*(S*5.87)+Mark,B+V*(S*5.87)+Mark,.183,White);
            Rail(Q,T,I%9<6?Emerald:Fir);
            if(I%7==0) City.Box(Q+Up(.81),FVector(.21,.25,.27),Gold,EMat::Lamp);
        }
    }
}

void FDowns::Circuit()
{
    const FLayout& Track=Lap();
    const FVector Lift=Up(.047),Mark=Up(.092);
    for(int32 I=1;I<Track.P.Num();++I)
    {
        const FVector A=Track.P[I-1],B=Track.P[I],U=Track.Across[I-1],V=Track.Across[I];
        const FVector L=A-U*Half,G=B-V*Half,H=B+V*Half,R=A+U*Half;
        const FVector P=(A+B)*.5;
        const double S=Track.S[I];
        const bool Bowl=S>291.&&S<1165.;
        Land.BankedFloor(L,G,H,R);
        if(City.Owner)
        {
            // Separate the racing surface from the weathered outside line.
            // Narrow strips hide interpolation seams in the twist sections.
            const int32 Count=FMath::Abs(U.Z-V.Z)>.0014?4:1;
            for(int32 K=0;K<Count;++K)
            {
                const double T=double(K)/Count,E=double(K+1)/Count;
                const FVector Start=FMath::Lerp(L,R,T)+Lift;
                City.Quad(Start,FMath::Lerp(G,H,T)+Lift,FMath::Lerp(G,H,E)+Lift,
                          FMath::Lerp(L,R,E)+Lift,Tarmac,EMat::Road);
                auto& Vertices=City.Section(Start,EMat::Road).ProcVertexBuffer;
                Vertices.Last(3).UV1=Vertices.Last(2).UV1=FVector2D(T*4.-2.,1.);
                Vertices.Last(1).UV1=Vertices.Last(0).UV1=FVector2D(E*4.-2.,1.);
            }
        }
        for(double Side:{-1.,1.})
        {
            const bool Link=Side>0.&&P.Y>966.&&FMath::Abs(P.X-6090.)<19.;
            const bool LaneOpen=Side>0.&&P.Y>977.&&P.X>6129.&&P.X<6741.;
            const bool Opening=LaneOpen&&(P.X<6238.||P.X>6632.);
            const FVector Q=A+U*(Side*Half),T=B+V*(Side*Half);
            if(!Link&&!Opening)
                City.RoadLine(Q-U*(Side*.38)+Mark,T-V*(Side*.38)+Mark,.211,Cream);
            if(Link) continue;
            if(LaneOpen)
            {
                if(!Opening) Rail(Q+South*3.8,T+South*3.8,I%8<4?Emerald:Fir,true);
                continue;
            }
            const bool Turn=FMath::Abs(U.Z)>.042;
            const double Width=Side>0.&&Bowl?10.4:7.72;
            const FVector C=Q+U*(Side*1.41),D=T+V*(Side*1.41);
            const FVector E=C+U*(Side*Width),J=D+V*(Side*Width);
            const FColor Kerb=Turn?(I%2?White:Scarlet):Emerald;
            const FColor Outer=Turn?Slate:Gravel;
            if(Side>0.)
            {
                City.Quad(Q+Lift,T+Lift,D+Lift,C+Lift,Kerb);
                City.Quad(C+Lift,D+Lift,J+Lift,E+Lift,Outer,EMat::Road);
            }
            else
            {
                City.Quad(T+Lift,Q+Lift,C+Lift,D+Lift,Kerb);
                City.Quad(D+Lift,C+Lift,E+Lift,J+Lift,Outer,EMat::Road);
            }
            Land.BankedFloor(Q,T,D,C);
            Land.BankedFloor(C,D,J,E,Turn?ESurface::Asphalt:ESurface::Gravel);
            City.RoadLine(E-U*(Side*.47)+Mark,J-V*(Side*.47)+Mark,.19,White);
            Rail(E,J,I%14<7?Emerald:Fir,Turn||P.Y>900.);
            if(P.Y>892.&&P.X>=7140.&&P.X<=7245.)
            {
                // The estate approach passes underneath this section.
                // Do not run an embankment or a gravel face into its bore.
                City.Quad(E,J,J-Up(2.54),E-Up(2.54),Stone);
                if(Side>0.)
                    City.Quad(A-U*22.38-Up(2.54),E-Up(2.54),J-Up(2.54),B-V*22.38-Up(2.54),Slate);
                continue;
            }
            const FVector Far=E+U*(Side*8.4),Next=J+V*(Side*8.4);
            const FVector Foot(Far.X,Far.Y,Land.Bed(Far.X,Far.Y)-.17),Toe(Next.X,Next.Y,Land.Bed(Next.X,Next.Y)-.17);
            if(Side>0.) City.Quad(E,J,Toe,Foot,Lawn);
            else City.Quad(J,E,Foot,Toe,Lawn);
            Land.Floor(E,J,Toe,Foot,ESurface::Gravel);
        }
    }
}

void FDowns::Lane()
{
    using T=FBelvedere;
    const TArray<FVector>& Path=City.Map.Roads[T::PitLane];
    const FVector Lift=Up(.029),Mark=Up(.089);
    City.Slab(FVector(6435.,1018.,31.36),FVector(612.,75.,1.28),Slate,EMat::Road);
    City.Slab(FVector(6420.,1108.,31.25),FVector(734.,145.,1.5),Slate,EMat::Road);
    for(int32 I=1;I<Path.Num();++I)
    {
        const FVector A=Path[I-1],B=Path[I],P=(A+B)*.5;
        const FVector L=A-South*6.5,G=B-South*6.5,H=B+South*6.5,R=A+South*6.5;
        Land.Floor(L,G,H,R);
        City.Quad(L+Lift,G+Lift,H+Lift,R+Lift,Steel,EMat::Road);
        City.RoadMask(L+Lift,1.4,1.,1.);
        City.RoadLine(L+Mark,G+Mark,.22,White);
        const auto Outer=[&](FVector Q)
        {
            return Q-South*(1.48*Ramp(6290.,6321.,Q.X)*Ramp(6580.,6549.,Q.X))+Mark;
        };
        City.RoadLine(Outer(R),Outer(H),.223,Gold);
        if(I%4==0) City.RoadLine(A+Mark,B+Mark,.17,Cream);
        if(P.X<6288.||P.X>6582.)
        {
            Rail(R+South*6.,H+South*6.,I%10<5?Emerald:Fir);
            if(P.Y>T::MainY+29.) Rail(L-South*3.,G-South*3.,I%8<4?Cream:Scarlet);
        }
    }
    for(int32 K=0;K<T::Count;++K)
    {
        const FVector B=T::Box(K);
        const FColor Hue=K%4<2?Gold:White;
        City.Quad(B+FVector(-6.,-2.,.084),B+FVector(6.,-2.,.084),
                  B+FVector(6.,5.,.084),B+FVector(-6.,5.,.084),Emerald);
        for(double S:{-1.,1.})
        {
            const FVector Start=B+East*(S*5.7)+Up(.114);
            City.Stripe(Start-South*2.,Start+South*5.,.32,Hue);
            City.Stripe(Start-South*2.,Start-South*2.-East*(S*1.72),.32,Hue);
        }
        City.Stripe(B-East*.53+Up(.118),B+East*.53+Up(.118),.112,White);
        City.Stripe(B-South*.53+Up(.118),B+South*.53+Up(.118),.112,White);
    }
}
}
