#include "IslandPrivate.h"
#include "IslandCanopy.h"
#include "IslandMirador.h"

namespace OD::Aurora
{
bool FCity::Open(FVector P,double Buffer,int32 First,int32 Last) const
{
    for(int32 I=First;I<=Last && I<Map.Roads.Num();++I)
    {
        const auto& Road=Map.Roads[I];
        const double R=Buffer+Map.RoadWidths[I]*.5;
        for(int32 J=1;J<Road.Num();++J)
        {
            const FVector A=Road[J-1],B=Road[J];
            if(P.X<FMath::Min(A.X,B.X)-R || P.X>FMath::Max(A.X,B.X)+R ||
               P.Y<FMath::Min(A.Y,B.Y)-R || P.Y>FMath::Max(A.Y,B.Y)+R) continue;
            const FVector V=B-A;
            const double T=FMath::Clamp(((P.X-A.X)*V.X+(P.Y-A.Y)*V.Y)/FMath::Max(1.e-8,V.SizeSquared2D()),0.,1.);
            if(FVector::DistSquared2D(A+V*T,P)<R*R) return false;
        }
    }
    return true;
}

void FCity::Pine(FVector P,double H)
{
    const double R=H*.155;
    const float Tint=Gen.FRand();
    if(Mirador::Reserved(P,H*.31)) return;
    Canopy::Pine(*this,P,H,Tint);
    if(H>14.) D.Wall(P+Up(H*.32),FVector(R*.24,R*.24,H*.73),FVector::ForwardVector,false);
}

void FCity::Boulder(FVector P,double R,bool Desert)
{
    if(!Desert&&Mirador::Reserved(P,R*1.63)) return;
    constexpr int32 Count=8;
    const FColor Sandstone[]={RGB(0x873E2B),RGB(0xB66038),RGB(0xDD8760),RGB(0xB0674C),RGB(0xE1965A)};
    const FColor Granite[]={RGB(0x61625C),RGB(0x8B8B7E),RGB(0x787774),RGB(0x939388),RGB(0xA39F8B)};
    const double H=R*Gen.FRandRange(.65f,1.62f);
    const double Angle=Gen.FRandRange(.0f,.9f);
    const double Tall[]={-.9,.28,.45,.66,.85,1.};
    const double RingR[]={1.15,.85,.81,.64,.67,.53};
    FVector Base[Count],Top[Count];
    for(int32 I=0;I<Count;++I)
    {
        Base[I]=Az(I*.25*PI+Angle)*(R*Gen.FRandRange(.84f,1.17f));
        Base[I].Y*=.81;
    }
    for(int32 K=0;K<5;++K)
    {
        const FColor C=Desert?Sandstone[K]:Granite[K];
        for(int32 I=0;I<Count;++I)
        {
            const int32 J=(I+1)%Count;
            const FVector A=P+Base[I]*RingR[K]+Up(Tall[K]*H);
            const FVector B=P+Base[J]*RingR[K]+Up(Tall[K]*H);
            const FVector E=P+Base[I]*RingR[K+1]+Up(Tall[K+1]*H);
            const FVector F=P+Base[J]*RingR[K+1]+Up(Tall[K+1]*H);
            Quad(A,B,F,E,Shade(C,Gen.FRandRange(.900f,1.09f)));
            Top[I]=E;
        }
    }
    for(int32 J=0;J<Count;++J) Tri(P+Up(H),Top[J],Top[(J+1)%Count],Desert?Sandstone[4]:Granite[4]);
    if(R>2.) D.Wall(P,FVector(R*1.15,R*.95,H*2.),FVector::ForwardVector,true);
}

void FCity::Windmill(FVector P,double H)
{
    const FColor White=RGB(0xE7E1D4),Safety=RGB(0xF15D37);
    Pole(P-Up(1.),P+Up(H),H*.031,H*.013,White,10);
    Pole(P+Up(H*.13),P+Up(H*.17),H*.029,H*.028,Safety,10);
    Box(P+Up(H),FVector(9.,4.8,4.6),White,EMat::Matte,FVector::ForwardVector,true);
    D.Wall(P+Up(H*.49),FVector(H*.045,H*.045,H*1.02),FVector::ForwardVector,false);
    if(!Owner) return;
    const FVector Rotor=P+Up(H)+FVector(5.6,0.,0.);
    Pole(P+Up(H),Rotor,1.6,1.95,White,9);
    FProcMeshSection SectionData;
    const auto Face=[&](FVector A,FVector B,FVector C,FVector E,FColor Color)
    {
        const FVector N=FVector::ForwardVector;
        const uint32 ID=Vertex(SectionData,A,N,Color);
        Vertex(SectionData,B,N,Color);
        Vertex(SectionData,C,N,Color);
        Vertex(SectionData,E,N,Color);
        SectionData.ProcIndexBuffer.Append({ID,ID+2,ID+1,ID,ID+3,ID+2});
    };
    for(int32 I=0;I<3;++I)
    {
        const double Angle=I*2.*PI/3.;
        const FVector F(0.,FMath::Cos(Angle),FMath::Sin(Angle));
        const FVector W=FVector::ForwardVector^F;
        const auto Edge=[&](double T,double Side)
        {
            return F*(H*.5*T)+W*(Side*(1.85-1.27*T)+T*2.);
        };
        Face(Edge(0.,-1),Edge(.8,-1),Edge(.8,1),Edge(0.,1),White);
        Face(Edge(.8,-1),Edge(.91,-1),Edge(.91,1),Edge(.8,1),Safety);
        Face(Edge(.91,-1),Edge(1.,-1),Edge(1.,1),Edge(.91,1),White);
    }
    UProceduralMeshComponent* Blades=NewObject<UProceduralMeshComponent>(Owner);
    Blades->SetupAttachment(Owner->GetRootComponent());
    Blades->SetAbsolute(true,true,true);
    Blades->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Blades->SetCanEverAffectNavigation(false);
    Blades->SetCastShadow(false);
    Blades->SetProcMeshSection(0,SectionData);
    Blades->SetMaterial(0,Material(EMat::Matte));
    Blades->SetWorldLocation(Rotor*100.);
    Blades->RegisterComponent();
    D.Rotors.Add({Blades,float(P.X),float(41.+H*.18)});
    D.Meshes.Add(Blades);
}

void FCity::Wilderness()
{
    FRandomStream Flora(100319);
    // Density thins around racing lines so missed corners are recoverable.
    for(int32 I=0;I<1500;++I)
    {
        const double X=Flora.FRandRange(-2550.f,-850.f);
        const double Y=Flora.FRandRange(668.f,1727.f);
        if(Y>1587.&&X>-2400.&&X<-1880.) continue;
        if(Y<812.&&X>-1600.&&X<-1480.) continue;
        const double Z=D.Bed(X,Y);
        if(Z<2.7) continue;
        const FVector P(X,Y,Z);
        if(!Open(P,9.,29)) continue;
        const double H=Flora.FRandRange(7.5f,22.f);
        Pine(P,H);
        if((I%4)==0) Pine(P+FVector(4.,1.,-.25),H*.64);
    }

    for(int32 I=0;I<396;++I)
    {
        const double X=Flora.FRandRange(-685.f,675.f),Y=Flora.FRandRange(745.f,1635.f);
        const double Z=D.Bed(X,Y);
        const FVector P(X,Y,Z);
        if(!Open(P,9.,29,29)) continue;
        if(Z<95.) Pine(P,Flora.FRandRange(8.f,18.f));
        else if((I%3)==0) Boulder(P,Flora.FRandRange(2.f,8.f),false);
    }

    for(int32 I=0;I<165;++I)
    {
        const double X=Flora.FRandRange(895.f,2420.f),Y=Flora.FRandRange(740.f,1630.f);
        const double R=Flora.FRandRange(2.5f,22.f);
        const FVector P(X,Y,D.Bed(X,Y));
        if(X>2166.-R&&FMath::Abs(Y-814.)<29.+R) continue;
        if(!Open(P,R+12.,29)) continue;
        Boulder(P,R,true);
    }
    for(int32 I=0;I<8;++I)
    {
        const double X=1160.+I*154.,Y=1690.+Flora.FRandRange(-11.f,35.f);
        const FVector P(X,Y,D.Bed(X,Y));
        if(Open(P,10.,29)) Windmill(P,Flora.FRandRange(63.f,89.f));
    }

    Detail=1;
    for(int32 I=0;I<520;++I)
    {
        const double X=Flora.FRandRange(940.f,2530.f),Y=Flora.FRandRange(675.f,1745.f);
        const FVector P(X,Y,D.Bed(X,Y)-.12);
        if(X>2166.&&FMath::Abs(Y-814.)<26.) continue;
        if(!Open(P,6.,29)) continue;
        const FColor Leaf=Mix(RGB(0x5F774A),RGB(0xB2A67C),Flora.FRand());
        for(int32 K=0;K<8;++K)
        {
            const FVector Out=Az(.25*PI*K);
            const FVector Stem=P+Out*.13;
            Tri(Stem-Right(Out)*.24,Stem+Right(Out)*.24,Stem+Out*.74+Up(Flora.FRandRange(.47f,1.33f)),Leaf);
        }
    }
    Detail=0;
}
}
