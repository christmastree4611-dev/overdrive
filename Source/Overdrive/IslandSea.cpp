#include "IslandPrivate.h"

namespace OD
{
using namespace Aurora;

// Camera-centred geometric spacing puts the strongest chop at the hull. Only
// 9,409 vertices span the entire strait, irrespective of the travel distance.
void FIslandData::Water(AActor* Owner,float Time,FVector ViewPos,float Wet)
{
    constexpr int32 Radius=48, N=Radius*2+1;
    constexpr float Interval=1.f/40.f;
    const bool Near=FMath::Abs(ViewPos.Z)<65. && Bed(ViewPos.X,ViewPos.Y)<8.;
    const bool Sailing=Near && (Bed(ViewPos.X,ViewPos.Y)<1. || FMath::Abs(ViewPos.Y)>820.);
    const double Snap=Sailing ? .8 : 8.;
    const float Refresh=Sailing ? Interval : Near ? .095f:.25f;
    if(!Owner && Time>=LastWaveTime && Time-LastWaveTime<Refresh && FVector::DistSquared(ViewPos,LastWavePos)<1600.) return;
    if(!Owner && !Sailing && FVector::DistSquared(ViewPos,LastWavePos)<16.) return;
    LastWaveTime=Time;
    LastWavePos=ViewPos;
    if(Owner)
    {
        WaterPositions.SetNumUninitialized(N*N);
        WaterNormals.SetNumUninitialized(N*N);
        DepthUV.SetNumUninitialized(N*N);
        WaterColors.SetNumUninitialized(N*N);
    }

    const double XCenter=FMath::RoundToDouble(ViewPos.X/Snap)*Snap;
    const double YCenter=FMath::RoundToDouble(ViewPos.Y/Snap)*Snap;
    const double Scale=FMath::Clamp(1.+FMath::Max(0.,ViewPos.Z-35.)*.018,1.,7.);
    double Offset[N];
    for(int32 I=0;I<N;++I)
    {
        const int32 A=FMath::Abs(I-Radius);
        double Span=A*1.04;
        if(A>22) Span=22.88*FMath::Pow(1.19,A-22);
        if(A>42) Span=22.88*FMath::Pow(1.19,20)*FMath::Pow(1.78,A-42);
        Offset[I]=Span*(I<Radius?-Scale:Scale);
    }

    for(int32 J=0;J<N;++J)
        for(int32 I=0;I<N;++I)
        {
            const int32 K=J*N+I;
            FVector P(XCenter+Offset[I],YCenter+Offset[J],0.);
            const double R=FMath::Max(FMath::Abs(Offset[I]),FMath::Abs(Offset[J]));
            const double Fade=1.-Ramp(45.,140.,R);
            const double Ground=Bed(P.X,P.Y);
            DepthUV[K]=FVector2D(FMath::Clamp(-Ground,-7.,25.),0.);
            if(Fade>0. && Ground<2.) P.Z=Wave(P,Time,Wet)*Fade;
            WaterPositions[K]=P*100.;
            const double Deep=Ramp(2.,29.,-Ground);
            const double Foam=Ramp(.9,.0,FMath::Abs(P.Z-Ground))*Fade;
            const double Light=Ramp(-.16,.18,P.Z);
            FColor Tint=Mix(RGB(0x2DCAC2),RGB(0x095673),Deep);
            Tint=Mix(Tint,RGB(0x76E4DE),Light*Fade*.11);
            Tint=Mix(Tint,RGB(0xC5EDE6),Foam*.86);
            Tint=Mix(Tint,RGB(0x366371),Wet*.45);
            WaterColors[K]=FLinearColor::FromSRGBColor(Tint).ToFColor(false);
        }

    for(int32 J=0;J<N;++J)
        for(int32 I=0;I<N;++I)
        {
            const int32 K=J*N+I;
            if(I==0||J==0||I==N-1||J==N-1)
            {
                WaterNormals[K]=FVector::UpVector;
                continue;
            }
            const FVector Along=WaterPositions[K+1]-WaterPositions[K-1];
            const FVector Across=WaterPositions[K+N]-WaterPositions[K-N];
            WaterNormals[K]=(Along^Across).GetSafeNormal();
        }
    if(Owner)
    {
        TArray<int32> Indices;
        Indices.Reserve((N-1)*(N-1)*6);
        for(int32 J=0;J<N-1;++J)
            for(int32 I=0;I<N-1;++I)
            {
                const int32 A=J*N+I;
                Indices.Append({A,A+N+1,A+1,A,A+N,A+N+1});
            }
        UProceduralMeshComponent* Surface=NewObject<UProceduralMeshComponent>(Owner);
        Surface->SetupAttachment(Owner->GetRootComponent());
        Surface->SetAbsolute(true,true,true);
        Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Surface->SetCanEverAffectNavigation(false);
        Surface->SetCastShadow(false);
        Surface->SetGenerateOverlapEvents(false);
        Surface->CreateMeshSection(0,WaterPositions,Indices,WaterNormals,{},DepthUV,{},{},WaterColors,{},false);
        Surface->SetMaterial(0,Sea.IsValid()?Sea.Get():Material(EMat::Water));
        Surface->RegisterComponent();
        Ocean=Surface;
        Meshes.Add(Surface);
    }
    else if(Ocean.IsValid())
        Ocean->UpdateMeshSection(0,WaterPositions,WaterNormals,{},DepthUV,{},{},WaterColors,{});
}
}
