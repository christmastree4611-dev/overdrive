#include "IslandStarlingPrivate.h"

namespace OD::Aurora::Starling
{
void FVenue::Barrier(FVector A,FVector B,FColor Hue,bool Screen)
{
    const FVector F=(B-A).GetSafeNormal2D();
    const double L=FVector::Dist2D(A,B);
    const FVector P=(A+B)*.5;
    City.Quad(A-Up(.37),B-Up(.37),B+Up(.79),A+Up(.79),Hue);
    City.Quad(A+Up(.79),B+Up(.79),B+Up(.91),A+Up(.91),White);
    City.Pole(A+Up(1.04),B+Up(1.04),.136,.136,Edge,4);
    Land.Wall(P+Up(.63),FVector(L+.27,.67,Screen?3.7:1.94),F,false);
    if(Screen)
    {
        City.Pole(B+Up(.75),B+Up(3.03),.094,.069,Edge,4);
        City.Pole(A+Up(3.),B+Up(3.),.053,.053,Silver,4);
    }
}

void FVenue::Approach()
{
    const TArray<FVector> Link=Ribbon({
        {4550.,-2776.,41.},{4550.,-2825.,41.},{4535.,-2904.,41.},
        {4510.,-2992.,41.},{4510.,-3047.,41.},{4510.,-3088.,41.}
    },false,5.);
    City.Map.Roads.Add(Link);
    City.Map.RoadWidths.Add(float(2.*ExitHalf));
    const auto Out=[&](int32 I)
    {
        return Right(Link[FMath::Min(I+1,Link.Num()-1)]-Link[FMath::Max(I-1,0)]).GetSafeNormal2D();
    };
    for(int32 I=1;I<Link.Num();++I)
    {
        const FVector A=Link[I-1],B=Link[I],P=(A+B)*.5;
        const FVector U=Out(I-1),V=Out(I),L=A-U*ExitHalf,G=B-V*ExitHalf,H=B+V*ExitHalf,R=A+U*ExitHalf;
        const FVector Rise=Up(.008);
        City.Quad(L+Rise,G+Rise,H+Rise,R+Rise,Edge,EMat::Road);
        City.RoadMask(L+Rise,1.71,1.,1.);
        Land.Floor(L,G,H,R);
        const bool Merge=P.Y> -2794.||P.Y< -3062.;
        if(!Merge&&I%3!=0) City.RoadLine(A+Up(.061),B+Up(.061),.2,White);
        if(I%14==0)
        {
            const double Ht=FMath::Max(3.,P.Z-Land.Bed(P.X,P.Y));
            City.Solid(P-Up(Ht*.5+2.1),FVector(6.57,5.,Ht),Slate,EMat::Matte,East,false);
            City.Box(P-Up(2.28),FVector(21.,5.47,1.41),Navy,EMat::Metal,East,true);
        }
        for(double S:{-1.,1.})
        {
            const FVector Q=A+U*(S*ExitHalf),T=B+V*(S*ExitHalf);
            City.Quad(Q,T,T-Up(1.81),Q-Up(1.81),Navy);
            if(Merge) continue;
            Barrier(Q,T,I%8<4?Blue:Navy);
            City.RoadLine(Q-U*(S*.78)+Up(.05),T-V*(S*.78)+Up(.05),.21,White);
        }
    }
}

void FVenue::Circuit()
{
    const TArray<FVector>& Path=City.Map.Roads[FStarling::GP];
    const int32 N=Path.Num()-1;
    TArray<FVector> RightEdge;
    for(int32 I=0;I<=N;++I)
        RightEdge.Add(Right(Path[(I+1)%N]-Path[(I+N-1)%N]).GetSafeNormal2D()+Up(Bank(Path,I)));
    const FVector Lift=Up(.048),Mark=Up(.086);
    for(int32 I=1;I<=N;++I)
    {
        const FVector A=Path[I-1],B=Path[I],P=(A+B)*.5,U=RightEdge[I-1],V=RightEdge[I];
        const FVector L=A-U*Half,G=B-V*Half,H=B+V*Half,R=A+U*Half;
        City.Quad(L+Lift,G+Lift,H+Lift,R+Lift,Road,EMat::Road);
        City.RoadMask(L+Lift,1.67,1.,1.);
        Land.BankedFloor(L,G,H,R);
        for(double S:{-1.,1.})
        {
            const bool Access=S<0.&&P.Y> -3115.&&FMath::Abs(P.X-4510.)<18.;
            const bool Pits=S>0.&&P.Y< -4005.&&P.X>=4000.&&P.X<4610.;
            const bool Opening=Pits&&(P.X<4098.||P.X>4512.);
            const FVector Q=A+U*(S*Half),T=B+V*(S*Half);
            if(!Access&&!Opening)
                City.RoadLine(Q-U*(S*.25)+Mark,T-V*(S*.25)+Mark,.184,White);
            if(Access) continue;
            if(Pits)
            {
                if(!Opening) Barrier(Q+South*4.22,T+South*4.22,I%8<4?Navy:Blue,true);
                continue;
            }
            const FVector C=Q+U*(S*1.51),D=T+V*(S*1.51);
            const FVector E=C+U*(S*7.6),K=D+V*(S*7.6);
            const bool Bend=FMath::Abs(U.Z)>.016;
            const FColor Kerb=Bend?(I%2?Red:White):Cyan;
            const FColor Strip=Bend?Blue:Runoff;
            if(S>0.)
            {
                City.Quad(Q+Lift,T+Lift,D+Lift,C+Lift,Kerb);
                City.Quad(C+Lift,D+Lift,K+Lift,E+Lift,Strip);
            }
            else
            {
                City.Quad(T+Lift,Q+Lift,C+Lift,D+Lift,Kerb);
                City.Quad(D+Lift,C+Lift,E+Lift,K+Lift,Strip);
            }
            Land.BankedFloor(Q,T,D,C);
            Land.BankedFloor(C,D,K,E,Bend?ESurface::Asphalt:ESurface::Gravel);
            City.RoadLine(C+U*(S*.31)+Mark,D+V*(S*.31)+Mark,.29,White);
            if(Bend&&I%3==0) City.Stripe(C+Mark,K+Mark,.47,Cyan);
            Barrier(E,K,I%12<6?Navy:Blue,I%8<=3);
            const FVector Start=E+U*(S*7.47),End=K+V*(S*7.47);
            const FVector Foot(Start.X,Start.Y,Land.Bed(Start.X,Start.Y)-.24);
            const FVector Toe(End.X,End.Y,Land.Bed(End.X,End.Y)-.24);
            if(S>0.) City.Quad(E,K,Toe,Foot,Sand);
            else City.Quad(K,E,Foot,Toe,Sand);
            Land.Floor(E,K,Toe,Foot,ESurface::Gravel);
        }
    }
}

void FVenue::Lane()
{
    using T=FStarling;
    const auto& LanePath=City.Map.Roads[T::PitLane];
    const FVector Rise=Up(.023);
    // Common support under the main deck, the lane and the service
    // apron gives a continuous crossing even while a tyre straddles a line.
    City.Slab(FVector(4305.,-3972.,21.36),FVector(612.,75.,1.28),Edge,EMat::Road);
    for(int32 I=1;I<LanePath.Num();++I)
    {
        const FVector A=LanePath[I-1],B=LanePath[I],M=(A+B)*.5;
        const FVector L=A-South*PitHalf,G=B-South*PitHalf,H=B+South*PitHalf,R=A+South*PitHalf;
        City.Quad(L+Rise,G+Rise,H+Rise,R+Rise,Slate,EMat::Road);
        City.RoadMask(L+Rise,1.38,1.,1.);
        Land.Floor(L,G,H,R);
        City.RoadLine(L+Up(.088),G+Up(.088),.21,White);
        const auto Boundary=[&](FVector P)
        {
            return P-South*(1.48*Ramp(4160.,4191.,P.X)*Ramp(4450.,4419.,P.X))+Up(.088);
        };
        City.RoadLine(Boundary(R),Boundary(H),.23,Halo);
        if(I%4==0) City.RoadLine(A+Up(.091),B+Up(.091),.18,White);
        if(M.X<4158.||M.X>4452.)
        {
            Barrier(R+South*6.,H+South*6.,I%8<4?Halo:Navy);
            if(M.Y>T::MainY+29.)
                Barrier(L-South*3.,G-South*3.,I%8<4?White:Navy);
        }
    }
    for(int32 Slot=0;Slot<T::Count;++Slot)
    {
        const FVector B=T::Box(Slot),Paint=Up(.114);
        const FColor Hue=Slot%2?Lemon:Cyan;
        City.Quad(B+FVector(-6.,-2.,.084),B+FVector(6.,-2.,.084),
                  B+FVector(6.,5.,.084),B+FVector(-6.,5.,.084),Navy);
        for(double S:{-1.,1.})
        {
            City.Stripe(B+East*(S*5.7)+Paint-South*2.,B+East*(S*5.7)+Paint+South*5.,.32,Hue);
            const FVector End=B+East*(S*3.47)+Paint;
            City.Stripe(End-South*1.52,End+South*1.52,.23,White);
            City.Stripe(End-South*1.52,End-South*1.52-East*(S*1.52),.23,White);
        }
        City.Stripe(B+Paint-East*1.21,B+Paint+East*1.21,.21,Hue);
        City.Stripe(B+Paint-South*1.21,B+Paint+South*1.21,.21,Hue);
    }
    for(double D:{T::LimitOn,T::LimitOff})
    {
        const FVector At=T::PitAt(D)+Up(.098);
        City.Stripe(At-South*6.39,At+South*6.39,.61,White);
        City.Paint(At-East*4.,East,TEXT("80"),2.5,Halo);
    }
}
}
