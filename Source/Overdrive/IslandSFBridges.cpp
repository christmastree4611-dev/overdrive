#include "IslandSanFrancisco.h"
#include "IslandCanopy.h"

namespace OD::Aurora::SF
{
namespace
{
const FColor Orange=RGB(0xC54527),Red=RGB(0x8B241A),Steel=RGB(0x647D8F),Slate=RGB(0x3C5266);
const FColor Pearl=RGB(0xEFEFE7),Amber=RGB(0xFFBA24),Concrete=RGB(0x9D9589);

// A single deck builder for the viaducts, with a gap at each merging
// street. Sloping collision quads follow the same frames as the steelwork.
void Viaduct(FCity& City,const FLine& Path,double R,FColor Color,bool JoinStart,bool JoinEnd,bool Scenic=false)
{
    const int End=Path.Num()-1;
    auto Side=[&](int I) {
        const auto A=Path[I==0?Scenic?End-1:0:I-1];
        const auto B=Path[I==End?Scenic?1:End:I+1];
        return Right(B-A).GetSafeNormal();
    };
    for(int I=0;I<End;++I) {
        const auto A=Path[I],B=Path[I+1],P=(A+B)*.5;
        const auto F=(B-A).GetSafeNormal2D(),U=Side(I),V=Side(I+1);
        const auto L=A-U*R,Q=B-V*R,T=B+V*R,W=A+U*R;
        const bool Open=(JoinStart&&FVector::Dist2D(P,Path[0])<18.)||(JoinEnd&&FVector::Dist2D(P,Path.Last())<18.);
        const auto Lift=Up(.045);
        City.D.BankedFloor(L,Q,T,W);
        City.Quad(L+Lift,Q+Lift,T+Lift,W+Lift,RGB(0x54535B),EMat::Road);
        City.RoadMask(L+Lift,1.45,1.,1.);
        if(!Scenic)City.Quad(L-Up(1.28),W-Up(1.28),T-Up(1.28),Q-Up(1.28),Slate);
        for(double S:{-1.,1.}) {
            const auto Y=U*S,Z=V*S,C=A+Y*R,D=B+Z*R;
            if(Scenic) {
                const auto H=C+Y*10.-Up(2.95),K=D+Z*10.-Up(2.95);
                if(S>0)City.Quad(C,D,K,H,RGB(0x958869));
                else City.Quad(D,C,H,K,RGB(0x958869));
                City.D.Floor(C,D,K,H,ESurface::Gravel);
            }
            if(Open)continue;
            City.RoadLine(A+Y*.16+Up(.084),B+Z*.16+Up(.084),.145,Amber);
            City.RoadLine(C-Y*.52+Up(.084),D-Z*.52+Up(.084),.2,Pearl);
            if(I%3==1)City.RoadLine(A+Y*R*.48+Up(.084),B+Z*R*.48+Up(.084),.14,Pearl);
            City.D.Wall((C+D)*.5+Up(.58),FVector(FVector::Dist2D(C,D)+.22,.52,1.43),F,false);
            if(!City.Owner)continue;
            City.Pole(C+Up(.22),D+Up(.22),.28,.28,Concrete,4);
            City.Pole(C+Up(.75),D+Up(.75),.085,.085,Color,4);
            City.Pole(C+Up(1.23),D+Up(1.23),.138,.138,Color,5);
            City.Pole(C-Up(.1),C+Up(1.25),.16,.16,Color,4);
            if(Scenic)continue;
            // Pedestrian outriggers and diagonal Warren truss beneath.
            City.Quad(C-Up(1.29),D-Up(1.29),D,C,Color);
            if(S>0.)City.Quad(C,D,D+Z*2.9,C+Y*2.9,Concrete);
            else City.Quad(D,C,C+Y*2.9,D+Z*2.9,Concrete);
            City.Pole(C+Y*2.8+Up(1.25),D+Z*2.8+Up(1.25),.087,.087,Color,4);
            City.Pole(C+Y*2.8,C+Y*2.8+Up(1.25),.097,.097,Color,4);
            City.Pole(C-Up(6.4),D-Up(6.4),.35,.35,Color,4);
            City.Pole(C-Up(I%2?1.:6.4),D-Up(I%2?6.4:1.),.282,.282,Color,4);
            if(I%6==1)City.Pole(C-Up(6.4),A-Up(.9),.23,.23,Color,4);
            if(I%9==1)StreetLamp(City,C+Y*.44,-Y,RGB(0xFFE6B9));
        }
    }
}

void Span(FCity& City,FVector Base,FVector F,bool Golden)
{
    const FVector Side=Right(F);
    const auto Tint=Golden?Orange:Steel,Shadow=Golden?Red:Slate;
    const double X1=Golden?650.:380.,X2=Golden?1930.:1110.;
    const double Top=Golden?227.:148.,Width=Golden?14.8:14.;
    const double FloorZ=Golden?68.:47.;
    const double StartZ=FloorZ+8.;
    auto At=[&](double X,double Y,double Z){return Base+F*X+Side*Y+Up(Z);};
    for(double X:{X1,X2}) {
        // Three-stage fluted towers, hollow portals and aircraft beacons.
        City.Solid(At(X,0.,-6.),FVector(29.,54.,25.),Concrete,EMat::Matte,F);
        City.Box(At(X,0.,8.),FVector(21.,48.,4.5),Shadow,EMat::Metal,F);
        for(double S:{-1.,1.}) {
            const double H=(Top-10.)/3.;
            for(int K=0;K<3;++K) {
                const double Z=10.+(K+.5)*H;
                const double Thick=10.-K*1.7;
                City.Solid(At(X,S*Width,Z),FVector(Thick,6.8-K*.66,H+.25),Tint,EMat::Matte,F,false);
                for(double D:{-1.,1.})for(int J=-2;J<=2;++J)
                    City.Box(At(X+Thick*.5*D,S*Width+J*1.1,Z),FVector(.32,.29,H+.08),Shadow,EMat::Matte,F);
                City.Box(At(X,S*Width,Z+H*.49),FVector(Thick+.58,7.14-K*.66,1.35),Shadow,EMat::Matte,F);
            }
            City.Box(At(X,S*Width,Top+.27),FVector(7.,6.,1.),Tint,EMat::Matte,F);
            City.Box(At(X,S*Width,Top+1.17),FVector(1.1,1.1,1.2),RGB(0xFF3024),EMat::Lamp,F);
        }
        const int Bars=Golden?5:4;
        for(int K=0;K<=Bars;++K) {
            const double Z=K==0?FloorZ-9.:FMath::Lerp(FloorZ+28.,Top-12.,double(K-1)/(Bars-1));
            City.Box(At(X,0.,Z),FVector(6.2,Width*2.,6.),Tint,EMat::Matte,F,true);
            for(double D:{-1.,1.}) {
                City.Box(At(X+D*3.15,0.,Z),FVector(.22,Width*2.,.42),Shadow,EMat::Matte,F);
                City.Pole(At(X,Width*D*.57,Z-2.5),At(X,Width*D,Z-10.),1.45,1.45,Tint,4);
                if(!Golden&&K>1)
                    City.Pole(At(X,-Width*D*.85,Z-2.),At(X,Width*D*.85,Z-(Top-FloorZ-40.)/(Bars-1)+2.),.6,.6,Tint,4);
            }
        }
    }
    if(!City.Owner)return;
    for(double S:{-1.,1.}){
        for(int K=0;K<3;++K){
            const double Begin=K==0?X1*.28:K==1?X1:X2;
            const double End=K==0?X1:K==1?X2:X2+(Golden?398.:251.);
            const int Count=FMath::CeilToInt((End-Begin)/12.5);
            auto Cable=[&](int I){
                const double T=double(I)/Count;
                const double Lift=K==1?FMath::Square(T*2.-1.):FMath::Square(K==0?T:1.-T);
                const double H=FMath::Lerp(StartZ+(K==1?14.:3.),Top-1.,Lift);
                return At(FMath::Lerp(Begin,End,T),S*Width,H);
            };
            for(int I=0;I<Count;++I) {
                const auto A=Cable(I),B=Cable(I+1);
                City.Pole(A,B,.68,.68,Tint,8);
                const double X=(A-Base)|F;
                double Deck=FMath::Lerp(FloorZ,StartZ,1.-FMath::Square(FMath::Clamp(2.*(X-X1)/(X2-X1)-1.,-1.,1.)));
                if(K==0)Deck=FMath::Lerp(6.,FloorZ,Ramp(17.,X1,X));
                if(K==2&&!Golden)Deck=FMath::Lerp(FloorZ,14.,Ramp(X2,1460.,X));
                City.Pole(A,At(X,S*12.72,Deck-1.3),.127,.127,Tint,5);
                if(I%5==0)City.Box(A,FVector(.75,1.6,.73),RGB(0xFFB373),EMat::Lamp);
            }
        }
    }
}

double RiseTo(double X,double P,double Q,double Finish)
{
    if(X<P)return FMath::Lerp(6.,Finish,Ramp(17.,P,X));
    return Finish+8.*(1.-FMath::Square(FMath::Clamp(2.*(X-P)/(Q-P)-1.,-1.,1.)));
}

void IslandFloor(FCity& City,FVector Coast,const FLine* Loop=nullptr)
{
    const double W=Loop?770.:232.,H=Loop?544.:204.;
    const int Count=Loop?112:28;
    TArray<FVector> Nodes;
    Nodes.Reserve((Count+1)*(Count+1));
    FRandomStream Trees(1943);
    auto Point=[&](int I,int J){
        const double X=W*(2.*I/Count-1.),Y=H*(2.*J/Count-1.);
        const double D=FMath::Sqrt(FMath::Square(X/W)+FMath::Square(Y/H));
        const double Shore=Ramp(.96,.75,D+.024*FMath::Sin(Y*.042)+.021*FMath::Sin(X*.092));
        FVector P=Coast+FVector(X,Y,FMath::Lerp(-6.,10.,Shore));
        if(!Loop||D>1.01)return P;

        // Grade the hills into the actual road bench. The same samples
        // drive collision and rendering, including the cuts at the bends.
        double Best=1.e10,Track=68.;
        for(int K=0;K<Loop->Num();K+=2) {
            const FVector& Q=(*Loop)[K];
            const double Delta=FVector::DistSquared2D(P,Q);
            if(Delta<Best){Best=Delta;Track=Q.Z;}
        }
        if(Y>192.&&FMath::Square(X)<Best){Best=X*X;Track=68.;}
        const double Dist=FMath::Sqrt(Best);
        const double Bluff=87.+35.*FMath::Cos(X*.012-Y*.008)+28.*FMath::Sin(Y*.021+X*.008)
            +49.*Ramp(175.,-9.,Y)+6.*FMath::Sin(Y*.053-X*.019);
        P.Z=FMath::Lerp(Track-2.,Bluff,Ramp(29.,161.,Dist));
        P.Z=FMath::Lerp(-6.,P.Z,Shore);
        if(Dist>26.&&P.Z>32.&&City.Owner&&Trees.FRand()<.095f)
            Canopy::Pine(City,P,Trees.FRandRange(7.f,21.f),.45*Trees.FRand());
        return P;
    };
    for(int I=0;I<=Count;++I)for(int J=0;J<=Count;++J)Nodes.Add(Point(I,J));
    for(int I=0;I<Count;++I)for(int J=0;J<Count;++J) {
        const int K=I*(Count+1)+J;
        const auto A=Nodes[K],B=Nodes[K+Count+1],C=Nodes[K+Count+2],D=Nodes[K+1];
        if(FMath::Max(FMath::Max(A.Z,B.Z),FMath::Max(C.Z,D.Z))< -4.)continue;
        City.D.Floor(A,B,C,D,ESurface::Grass);
        const FColor Grass=Mix(RGB(0x66763A),RGB(0xA8A355),.5+.5*FMath::Cos(A.X*.024+A.Y*.013));
        const double Slope=FMath::Abs(A.Z-C.Z)/FVector::Dist2D(A,C);
        City.Quad(A,B,C,D,Mix(RGB(0x8D755B),Grass,Ramp(.94,.28,Slope)*Ramp(1.,29.,A.Z)));
    }
}
}

FLine GoldenGate(FCity& City)
{
    const FVector South(9400.,-1000.,0.);
    const FVector Axis=-FVector::RightVector;
    FLine Deck,Route;
    for(int Y=-200;Y> -1000;Y-=5)Route.Add(FVector(9400.,Y,Level(9400.,Y)));
    for(int I=0;I<=410;++I) {
        const double Dist=I*6.;
        const FVector P=South+Axis*Dist+Up(RiseTo(Dist,650.,1930.,68.));
        Deck.Add(P);
        Route.Add(P);
    }
    Viaduct(City,Deck,10.,Orange,true,true);
    Span(City,South,Axis,true);
    for(double Y:{-1170.,-1340.,-1490.,-3100.,-3290.}) {
        const double Z=RiseTo(-Y-1000.,650.,1930.,68.)-6.;
        for(double S:{-1.,1.})
            City.Solid(FVector(9400.+S*8.,Y,Z*.5-2.),FVector(3.,4.,Z+4.),Red);
    }
    Sign(City,Deck[39],-Axis,TEXT("MARIN COUNTY"));
    Sign(City,Deck[355],Axis,TEXT("SAN FRANCISCO"));
    return Route;
}

FLine EastBay(FCity& City)
{
    const FVector Start(12600.,800.,0.);
    const auto Axis=FVector::ForwardVector;
    FLine Route,Deck;
    for(int X=11600;X<12600;X+=5)Route.Add(FVector(X,800.,Level(X,800.)));
    for(int I=0;I<=250;++I) {
        const double Dist=I*6.;
        const double H=Dist>1110.?FMath::Lerp(47.,14.,Ramp(1110.,1460.,Dist)):RiseTo(Dist,380.,1110.,47.);
        const FVector P=Start+Axis*Dist+Up(H);
        Deck.Add(P); Route.Add(P);
    }
    Viaduct(City,Deck,10.,Steel,true,false);
    Span(City,Start,Axis,false);
    IslandFloor(City,FVector(14185.,800.,0.));
    City.Slab(FVector(14167.,800.,11.685),FVector(162.,125.,4.6),RGB(0x8D8987));
    Sign(City,Deck[233],-Axis,TEXT("YERBA BUENA"));
    for(int I=-2;I<=2;++I) {
        const FVector Tip(14228.,800.+I*26.,14.);
        City.Solid(Tip+Up(1.8),FVector(5.,21.,3.6),Concrete);
        City.Solid(Tip+Up(7.),FVector(4.,19.,7.),Steel,EMat::Glass);
        City.Box(Tip+Up(10.8),FVector(5.8,22.,.65),Pearl);
    }
    return Route;
}

FLine Marin(FCity& City)
{
    const auto Route=Ribbon({{9400.,-3460.,68.},{9510.,-3460.,68.},{9640.,-3480.,72.},{9780.,-3550.,81.},
        {9860.,-3680.,94.},{9770.,-3780.,104.},{9540.,-3850.,84.},{9430.,-3970.,77.},
        {9270.,-3920.,84.},{9100.,-3840.,102.},{8990.,-3850.,95.},{8930.,-3650.,75.},
        {9030.,-3580.,71.},{9150.,-3460.,68.},{9280.,-3460.,68.}},true,5.);
    IslandFloor(City,FVector(9400.,-3670.,0.),&Route);
    Viaduct(City,Route,9.,Concrete,true,true,true);
    return Route;
}

FLine PacificLink(FCity& City)
{
    const auto Path=Ribbon({{7550.,2030.,65.},{7650.,2030.,65.},{7800.,1990.,72.},{7890.,1850.,78.},
        {7950.,1580.,58.},{8000.,1390.,47.},{8140.,1210.,37.},{8250.,1070.,21.},
        {8420.,1000.,7.},{8500.,1000.,6.},{8600.,1000.,6.}},false,5.);
    Viaduct(City,Path,9.,Steel,true,true);
    for(int I=15;I<Path.Num()-6;I+=17) {
        const auto H=Path[I].Z;
        const auto Forward=(Path[I+1]-Path[I]).GetSafeNormal2D();
        City.Solid(Path[I]-Up(H*.5+4.),FVector(3.,16.,H-4.),Concrete,EMat::Matte,Forward,false);
    }
    Sign(City,Path[40],-FVector::ForwardVector,TEXT("SAN FRANCISCO"));
    return Path;
}
}
