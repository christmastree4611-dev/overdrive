#include "IslandTandem.h"

namespace OD::Aurora::Tandem
{
void Earthworks(FCity& City)
{
    // The two sides of the track share a flat plinth with open water
    // beyond the revetment. Keep both existing boat channels untouched.
    for(int32 J=0;J<=NY;++J)
    {
        const double Y=Y0+Grid*J-CY;
        if(FMath::Abs(Y)>363.) continue;
        for(int32 I=0;I<=NX;++I)
        {
            const double X=X0+Grid*I-CX;
            if(FMath::Abs(X)>606.) continue;
            const double A=X/529.,B=Y/236.;
            const double R=FMath::Sqrt(FMath::Sqrt(A*A*A*A+B*B*B*B))+
                           .018*FMath::Sin(.029*Y)*FMath::Sin(.013*X);
            float& Bed=City.D.Height[J*(NX+1)+I];
            const double Plateau=8.51*Ramp(1.02,.923,R)-60.*Ramp(1.02,1.123,R);
            Bed=float(FMath::Max(Plateau,FMath::Min(double(Bed),7.83)));
        }
    }
}

double Camber(const TArray<FVector>& Line,int32 I)
{
    const int32 N=Line.Num()-1;
    const FVector A=Line[(I+N-3)%N],P=Line[I],B=Line[(I+3)%N];
    const double Curve=2.*((P-A).GetSafeNormal2D()^(B-P).GetSafeNormal2D()).Z/
                       FMath::Max(1.,FVector::Dist2D(A,B));
    const double GridBlend=Ramp(111.,161.,
        FMath::Min(FVector::Dist2D(P,Line[0]),FVector::Dist2D(P,Line[N/2])));
    return FMath::Clamp(-12.*Curve,-.153,.153)*GridBlend;
}

FCircuit::FCircuit(FCity& In):City(In),Land(In.D)
{
    // Only one heat is authored. Rotate the controls before interpolation
    // to obtain a continuous tangent at both grids, then mirror the final
    // samples so heights and accumulated distance cannot drift apart.
    TArray<FVector> Outline={
        {-342.,-154.,0.},
        {-262.,-154.,0.},
        {-190.,-126.,0.},
        {-128.,-17.,0.},
        {-72.,75.,0.},
        {0.,92.,0.},
        {74.,75.,0.},
        {140.,-27.,0.},
        {211.,-137.,0.},
        {300.,-154.,0.},
        {389.,-142.,0.},
        {461.,-92.,0.},
        {482.,0.,0.},
        {456.,97.,0.},
        {391.,147.,0.}
    };
    const int32 Count=Outline.Num();
    for(int32 I=0;I<Count;++I)
    {
        const FVector P=-Outline[I];
        Outline.Add(P);
    }
    Laps=Ribbon(Outline,true,5.);
    Half=(Laps.Num()-1)/2;
    double L=0.;
    for(int32 I=0;I<Half;++I)
    {
        if(I) L+=FVector::Dist2D(Laps[I],Laps[I-1]-Home());
        Along.Add(L);
        const double Over=16.*(Ramp(68.,261.,L)-Ramp(342.,542.,L));
        const double Crown=5.*(Ramp(805.,974.,L)-Ramp(1012.,1214.,L));
        Laps[I]+=Home()+Up(11.+Over+Crown);
        Laps[I+Half]=Mirror(Laps[I]);
    }
    Laps.Last()=Laps[0];
    for(int32 I=0;I<=2*Half;++I)
    {
        const FVector T=Laps[(I+1)%(Half*2)]-Laps[(I+Half*2-1)%(Half*2)];
        RightEdge.Add(Right(T).GetSafeNormal2D()+Up(Camber(Laps,I)));
    }

    Entry=Ribbon({
        {-820.,-2401.,0.},
        {-710.,-2401.,0.},
        {-647.,-2404.,0.},
        {-568.,-2423.,0.},
        {-461.,-2466.,0.},
        {-294.,-2485.,0.},
        {-177.,-2499.,0.},
        {-104.,-2533.,0.},
        {-93.,-2584.,0.},
        {-125.,-2625.,0.},
        {-198.,-2636.,0.}
    },false,7.);
    L=0.;
    for(int32 I=0;I<Entry.Num();++I)
    {
        if(I) L+=FVector::Dist2D(Entry[I],Entry[I-1]);
        Entry[I].Z=11.+22.05*Ramp(689.,311.,L);
    }
    Entry.Last()=Laps[Half];
}

void FCircuit::Rail(FVector P,FVector Q,FColor Signal,bool Reflector)
{
    const FVector F=(Q-P).GetSafeNormal2D();
    const double L=FVector::Dist2D(P,Q);
    const FVector Base=Up(.64),Top=Up(1.11);
    City.Quad(P-Up(.27),Q-Up(.27),Q+Base,P+Base,Ink);
    City.Quad(P+Base,Q+Base,Q+Up(.83),P+Up(.83),Signal);
    City.Pole(P+Top,Q+Top,.128,.128,Steel,4);
    City.Box(Q+Up(.97),FVector(.22,.27,.5),Steel,EMat::Metal,F);
    if(Reflector) City.Box(Q+Up(1.21),FVector(.47,.29,.13),Signal,EMat::Lamp,F);
    Land.Wall((P+Q)*.5+Up(.69),FVector(L+.24,.51,1.92),F,false);
}

void FCircuit::Exit()
{
    City.Map.Roads.Add(Entry);
    City.Map.RoadWidths.Add(float(ExitWidth*2.));
    double Support=0.;
    const auto Edge=[&](int32 I)
    {
        return Right(Entry[FMath::Min(Entry.Num()-1,I+1)]-Entry[FMath::Max(0,I-1)]).GetSafeNormal2D();
    };
    for(int32 I=1;I<Entry.Num();++I)
    {
        const FVector A=Entry[I-1],B=Entry[I];
        if(B.Y> -2406.85) continue;
        const FVector U=Edge(I-1),V=Edge(I);
        const FVector L=A-U*ExitWidth,K=B-V*ExitWidth,M=B+V*ExitWidth,R=A+U*ExitWidth;
        const FVector P=(A+B)*.5,F=(B-A).GetSafeNormal2D();
        const double Length=FVector::Dist2D(A,B);
        const FVector Drop=Up(1.41);
        City.Quad(L,K,M,R,Steel,EMat::Road);
        City.RoadMask(L,1.18,1.,1.);
        City.Quad(R-Drop,M-Drop,K-Drop,L-Drop,Ink);
        Land.Floor(L,K,M,R);
        Land.Wall(P-Up(1.16),FVector(Length+.22,2.*ExitWidth,.51),F,false);
        Support+=Length;
        if(Support>73.&&P.Y< -2454.&&P.Y> -2596.)
        {
            const double H=P.Z-Land.Bed(P.X,P.Y);
            City.Solid(P-Up(H*.5+1.72),FVector(6.5,5.5,H),Ink,EMat::Matte,F,false);
            City.Box(P-Up(2.1),FVector(7.01,21.77,1.46),Oxide,EMat::Metal,F,true);
            Support=0.;
        }
        for(double S:{-1.,1.})
        {
            const FVector Start=A+U*(S*ExitWidth),End=B+V*(S*ExitWidth);
            const FVector Shoulder=(Start+End)*.5;
            City.Quad(Start,End,End-Drop,Start-Drop,Steel);
            if(Shoulder.Y> -2419.9) continue;
            if(Shoulder.X< -122.&&Shoulder.X> -260.&&Shoulder.Y< -2614.&&S>0.) continue;
            if(Shoulder.X< -186.&&Shoulder.X> -260.&&Shoulder.Y< -2614.) continue;
            Rail(Start,End,S>0.?Blue:Amber,I%4==0);
            City.RoadLine(Start-U*(S*.89)+Up(.036),End-V*(S*.89)+Up(.036),.21,Cream);
        }
        if(P.Y< -2432.&&P.Y> -2621.&&I%2==1)
            City.RoadLine(A+Up(.035),B+Up(.035),.18,Pearl);
    }
}

void FCircuit::Pavement()
{
    City.Map.Roads.Add(Laps);
    City.Map.RoadWidths.Add(float(HalfWidth*2.));
    // Use the same physical deck for the opposing road-following AI.
    TArray<FVector> Return;
    Return.Reserve(Laps.Num());
    for(int32 I=0;I<=2*Half;++I) Return.Add(Laps[(I+Half)%(2*Half)]);
    City.Map.Roads.Add(MoveTemp(Return));
    City.Map.RoadWidths.Add(float(HalfWidth*2.));

    // Both grids open on matching pit aprons. The southern edge of B
    // also admits the access ramp arriving from the expressway.
    const FVector Pit(-180.,-2615.,10.45);
    City.Slab(Pit,FVector(104.,46.,1.03),Steel,EMat::Road);
    City.Slab(Mirror(Pit),FVector(104.,46.,1.03),Steel,EMat::Road);
    const FColor Asphalt=RGB(0x474951),Gravel=RGB(0xAA7754);
    for(int32 I=0;I<2*Half;++I)
    {
        const int32 J=I%Half;
        const double L=Along[J];
        const bool West=I<Half;
        const bool Dirt=L>386.&&L<835.;
        const bool Elevated=L>201.&&L<411.;
        const FColor Accent=West?Amber:Aqua;
        const FVector A=Laps[I],B=Laps[I+1],U=RightEdge[I],V=RightEdge[I+1];
        const FVector L0=A-U*HalfWidth,L1=B-V*HalfWidth,R1=B+V*HalfWidth,R0=A+U*HalfWidth;
        const FVector Lift=Up(.041);
        City.Quad(L0+Lift,L1+Lift,R1+Lift,R0+Lift,Dirt?Gravel:Asphalt,EMat::Road);
        City.RoadMask(L0+Lift,Dirt?HalfWidth:1.42,Dirt?-1.:1.,Dirt?-1.:1.);
        Land.BankedFloor(L0,L1,R1,R0,Dirt?ESurface::Gravel:ESurface::Asphalt);
        const FVector F=(B-A).GetSafeNormal2D();
        const FVector P=(A+B)*.5;
        if(Elevated)
        {
            const FVector Drop=Up(1.86);
            City.Quad(R0-Drop,R1-Drop,L1-Drop,L0-Drop,Ink);
            Land.Wall(P-Up(1.47),FVector(FVector::Dist2D(A,B)+.38,2.*HalfWidth,.81),F,false);
            if(J%13==3&&FMath::Abs(L-300.)>49.)
            {
                const double H=P.Z-Land.Bed(P.X,P.Y);
                City.Solid(P-Up(H*.5+2.),FVector(6.11,9.31,H),Steel,EMat::Metal,F,false);
                City.Box(P-Up(2.45),FVector(7.,23.7,1.63),Accent,EMat::Matte,F,true);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector Start=A+U*(S*HalfWidth),End=B+V*(S*HalfWidth);
            if(Elevated)
                City.Quad(Start,End,End-Up(1.91),Start-Up(1.91),Accent);
            else
            {
                const FVector Toe(Start.X,Start.Y,Land.Bed(Start.X,Start.Y)-.46);
                const FVector Foot(End.X,End.Y,Land.Bed(End.X,End.Y)-.46);
                City.Quad(Start,End,Foot,Toe,Steel);
            }
            const bool IsPitExit=S<0.&&(J>=Half-15||J<3);
            if(!IsPitExit) Rail(Start,End,Accent,J%4==0);
            const FVector K=Start-U*(S*1.23)+Up(.067),M=End-V*(S*1.23)+Up(.067);
            City.RoadLine(K,M,1.63,J%2?Accent:Cream);
            City.RoadLine(K-U*(S*1.24),M-V*(S*1.24),.17,Dirt?Ink:Cream);
        }
        if(J%11==4)
        {
            for(double S:{-1.,1.})
            {
                const FVector Q=A+U*(S*4.87)+Up(.083);
                City.Stripe(Q,B+V*(S*1.14)+Up(.083),.47,Accent);
            }
        }
    }
}

void Build(FCity& City)
{
    FCircuit Circuit(City);
    Circuit.Exit();
    Circuit.Pavement();
    Circuit.Stands();
}
}
