#include "Arena.h"
#include "Session.h"
#include "Geo.h"
#include "OverdriveGame.h"

namespace OD {
class FArenaMesh {
public:
    TWeakObjectPtr<UProceduralMeshComponent> Deck,Decor,Target,Shade;
};
namespace Coliseum {
const FColor Navy(24,30,43),Ice(218,230,221),Aqua(20,241,191),Ember(255,80,29),Honey(250,206,39);
const FVector Z=FVector::UpVector;
static FVector Arc(double Angle,double Radius,double H=0) {return {FMath::Cos(Angle)*Radius,FMath::Sin(Angle)*Radius,H};}
static void Circle(FGeo& Geo,FVector Center,double R,double Width,FColor C,int Count=80) {
    for(int I=0;I<Count;++I) {
        double A=I*UE_DOUBLE_TWO_PI/Count,B=(I+1)*UE_DOUBLE_TWO_PI/Count;
        Geo.Face(Center+Arc(A,R),Center+Arc(B,R),Center+Arc(B,R-Width),Center+Arc(A,R-Width),C,Z);
    }
}
static void BallMesh(FGeo& Shell,FGeo& Trim) {
    constexpr double T=1.61803398875;
    TArray<FVector> Corners;
    for(double X:{-1.,1.})for(double Y:{-T,T}){
        Corners.Add({0,X,Y});Corners.Add({Y,0,X});Corners.Add({X,Y,0});
    }
    auto Edge=[](FVector A,FVector B){return (A*2+B).GetSafeNormal();};
    auto Near=[](FVector A,FVector B){return FVector::DistSquared(A,B)<4.01;};
    auto Panel=[&](const TArray<FVector>& Points,bool Dark) {
        FVector Center=FVector::ZeroVector;
        for(auto V:Points)Center+=V;
        Center.Normalize();
        for(int I=0;I<Points.Num();++I) {
            FVector A=Points[I],B=Points[(I+1)%Points.Num()];
            constexpr int Steps=4;
            const auto Sample=[&](double U,double V){return FMath::Lerp(Center,FMath::Lerp(A,B,U),V).GetSafeNormal()*2.25;};
            for(int X=0;X<Steps;++X)for(int Y=0;Y<Steps;++Y) {
                const double U=double(X)/Steps,V=double(Y)/Steps;
                const auto P=Sample(U,V),Q=Sample(U,V+.25),R=Sample(U+.25,V+.25),S=Sample(U+.25,V);
                Shell.Face(P,Q,R,S,Dark?Navy:Ice,(P+Q+R+S).GetSafeNormal());
            }
            if(Dark)Trim.Beam(A*2.26,B*2.26,.042,Honey);
        }
    };
    for(int I=0;I<12;++I) {
        const auto A=Corners[I];
        FVector X,Y;A.GetSafeNormal().FindBestAxisVectors(X,Y);
        TArray<FVector> Five;
        for(int J=0;J<12;++J)if(J!=I&&Near(A,Corners[J]))Five.Add(Edge(A,Corners[J]));
        Five.Sort([&](FVector P,FVector Q){return FMath::Atan2(P|X,P|Y)<FMath::Atan2(Q|X,Q|Y);});
        Panel(Five,true);
        for(int J=I+1;J<12;++J)for(int K=J+1;K<12;++K) {
            const auto B=Corners[J],C=Corners[K];
            if(Near(A,B)&&Near(A,C)&&Near(B,C))Panel({Edge(A,B),Edge(B,A),Edge(B,C),Edge(C,B),Edge(C,A),Edge(A,C)},false);
        }
    }
}
}
void FArena::Clear() {
    if(!View)return;
    for(auto Mesh:{View->Deck,View->Decor,View->Target,View->Shade})if(Mesh.IsValid())Mesh->DestroyComponent();
    View.Reset();
}
void FArena::SetupVisuals(FSession& Game) {
    using namespace Coliseum;
    if(!Game.Scene)return;
    View=MakeShared<FArenaMesh>();
    auto Spawn=[&](bool Shadow){
        auto* Mesh=Surface(Game.Scene,Shadow);
        Mesh->SetWorldLocation(Origin*100);return Mesh;
    };
    auto* Deck=Spawn(true);
    auto* Decor=Spawn(true);
    auto* Target=Spawn(false);
    View->Deck=Deck;View->Decor=Decor;View->Target=Target;
    FGeo Mat,Strip,Shell,Glow,Button,Lamp;
    const FQuat Q=FQuat::Identity;
    if(Mode==EMode::Football) {
        Mat.Box({0,0,-1},Q,{83,52,.98},Navy);
        for(int I=0;I<16;++I) {
            Mat.Box({-75.+10*I,0,-.06},Q,{5,48,.06},I%2?FColor(29,92,83):FColor(31,104,92));
        }
        Strip.Box({0,0,.012},Q,{.16,48,.012},Ice);
        Circle(Strip,Z*.025,14,.32,Ice);
        for(int Side:{-1,1}) {
            const auto C=Side<0?Aqua:Ember;
            const double End=Side*78.;
            Shell.Box({0,Side*48.6,1.35},Q,{81,.78,1.35},Navy);
            Glow.Beam({-81,Side*48.,2.67},{81,Side*48.,2.67},.09,Ice);
            for(int Wing:{-1,1}) {
                Strip.Box({Side*40.,46.*Wing,.025},Q,{40,.18,.02},C);
                Strip.Box({Side*69.,23.*Wing,.025},Q,{9,.18,.02},Ice);
                Shell.Box({Side*79.,31.*Wing,1.6},Q,{1.,17.,1.6},Navy);
                Glow.Box({End,31.*Wing,3.1},Q,{.21,17.,.12},C);
                Shell.Box({Side*81.,14.*Wing,5.2},Q,{3,.18,5.2},C);
                Glow.Box({End,14.*Wing,5.2},Q,{.25,.25,5.2},C);
            }
            Strip.Box({Side*60.,0,.025},Q,{.18,23,.02},Ice);
            Shell.Box({Side*81.,0,10.5},Q,{3,14,.16},Navy);
            Glow.Box({End,0,10.45},Q,{.26,14.4,.3},C);
            for(int Y=-14;Y<=14;++Y)Shell.Beam({Side*84.,double(Y),0},{Side*84.,double(Y),10.5},.036,Ice);
            for(int H=0;H<11;++H)Shell.Beam({Side*84.,-14.,double(H)},{Side*84.,14.,double(H)},.036,Ice);
            for(int Row=0;Row<6;++Row)for(int I=0;I<12;++I) {
                double Height=3.7+Row*1.28,Offset=Side*(51.+Row*2.35);
                Shell.Box({-71.5+I*13.,Offset,Height},Q,{6.2,1.12,.61},I<6?FColor(28,109,132):FColor(162,65,58));
                for(int Chair=0;Chair<7;++Chair)
                    Shell.Box({-76.9+I*13.+Chair*1.8,Offset,Height+.78},Q,{.65,.61,.22},(Chair+I+Row)%3==0?Navy:(I<6?Aqua:Ember));
            }
        }
        BallMesh(Button,Lamp);
        auto* Shadow=Spawn(false);View->Shade=Shadow;
        FGeo Mark;
        Circle(Mark,FVector::ZeroVector,1.87,1.87,Navy,40);
        Circle(Mark,Z*.01,2.3,.12,Honey,40);
        Mark.Upload(Shadow,0,EMat::Matte);
    } else {
        const bool Open=Mode==EMode::Sumo;
        for(int I=0;I<120;++I) {
            const double A=UE_DOUBLE_TWO_PI*I/120.,B=UE_DOUBLE_TWO_PI*(I+1)/120.;
            FColor C=I/5%2?FColor(57,69,92):FColor(51,64,85);
            Mat.Face(FVector::ZeroVector,Arc(A,Ring),Arc(B,Ring),FVector::ZeroVector,C,Z);
            Mat.Face(Arc(A,Ring,-2),Arc(B,Ring,-2),Arc(B,Ring),Arc(A,Ring),Navy);
            Strip.Face(Arc(A,Ring,.03),Arc(B,Ring,.03),Arc(B,Ring-2.7,.03),Arc(A,Ring-2.7,.03),I%2?Ice:Ember,Z);
            if(!Open) {
                Shell.Beam(Arc(A,Ring,1.12),Arc(B,Ring,1.12),1.12,Navy);
                Glow.Beam(Arc(A,Ring-1,2.25),Arc(B,Ring-1,2.25),.16,I/5%2?Aqua:Ember);
            }
            if(I%5==0) {
                for(int J=0;J<7;++J) {
                    double M=Ring-6.-.65*J;
                    Strip.Beam(Arc(A-.018,M-1.,.037),Arc(A,M,.037),.05,Ice);
                    Strip.Beam(Arc(A+.018,M-1.,.037),Arc(A,M,.037),.05,Ice);
                }
            }
        }
        for(double R:{.21,.46,.75,.88})Circle(Strip,Z*.035,R*Ring,.17,Ice,120);
        Circle(Strip,Z*.04,Ring-.23,.26,Ember,120);
        if(Mode==EMode::Crown) {
            Circle(Lamp,Z*.075,11.,.55,Honey);
            Circle(Lamp,Z*.081,1.55,.48,Honey,36);
            Circle(Lamp,Z*.084,.72,.69,Ice,24);
            Circle(Lamp,Z*.055,10.2,.15,Aqua);
            for(int I=0;I<16;++I){
                double A=I*UE_DOUBLE_TWO_PI/16;
                Lamp.Beam(Arc(A,10.8,.08),Arc(A,10.8,.63),.06,Honey);
            }
        }
    }
    const double Outer=Mode==EMode::Football?113.:Ring+15.;
    for(int I=0;I<12;++I) {
        double A=I*UE_DOUBLE_TWO_PI/12.;
        FVector Tower=Arc(A,Outer);
        FQuat Turn0=FRotator(0,A*180./UE_DOUBLE_PI,0).Quaternion();
        Shell.Box(Tower+Z*5,Turn0,{.78,.78,16},Navy);
        Glow.Box(Tower+Z*9,Turn0,{.81,.81,3},I%2?Ember:Aqua);
        Shell.Box(Tower+Z*22,Turn0,{.52,5.4,1.88},Navy);
        for(int J=-3;J<=3;++J)
            Glow.Box(Tower+Z*22+Turn0.RotateVector({-.55,J*1.5,0}),Turn0,{.22,.59,1.41},Ice);
        Shell.Beam(Arc(A,Outer,-6),Arc(A+UE_DOUBLE_TWO_PI/12.,Outer,-6),.65,Navy);
    }
    Mat.Upload(Deck,0,EMat::Matte);Strip.Upload(Deck,1,EMat::Unlit);
    Shell.Upload(Decor,0,EMat::Metal);Glow.Upload(Decor,1,EMat::Lamp);
    Button.Upload(Target,0,EMat::Matte);Lamp.Upload(Target,1,EMat::Lamp);
}
void FArena::Render(FSession& Game,float Dt) {
    if(!View)return;
    if(Mode==EMode::Sumo&&View->Deck.IsValid()) View->Deck->SetWorldScale3D({Ring/66.,Ring/66.,1.});
    if(!View->Target.IsValid())return;
    if(Mode==EMode::Football) {
        if(Game.Screen==EScreen::Drive||Game.Online) {
            FVector Axis=FVector::UpVector^Velocity;
            if(!Axis.IsNearlyZero())Spin=(FQuat(Axis.GetSafeNormal(),Velocity.Size2D()*Dt/2.25)*Spin).GetNormalized();
        }
        View->Target->SetWorldLocationAndRotation(Ball*100,Spin);
        if(View->Shade.IsValid())View->Shade->SetWorldLocation(FVector(Ball.X,Ball.Y,Origin.Z+.07)*100.);
    }
    if(Mode==EMode::Crown)View->Target->SetWorldLocation(Crown()*100);
}
}
