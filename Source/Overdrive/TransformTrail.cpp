#include "TransformTrail.h"
#include "Session.h"
#include "Geo.h"

namespace OD {
namespace {
static FVector Shell(const FSpec& Car) {
    return FVector(FMath::Clamp(Car.Length*.51,1.05,24.),
        FMath::Clamp(Car.Width*.59,.68,19.),FMath::Clamp(Car.Height*.59,.76,7.));
}
static void Stroke(FGeo& M,FVector A,FVector B,float Width,FColor C,const FVector& Eye) {
    const FVector Normal=(Eye-(A+B)*.5).GetSafeNormal();
    const FVector Axis=(B-A).GetSafeNormal();
    const FVector Across=(Axis^Normal).GetSafeNormal()*Width;
    if(Across.IsNearlyZero())return;
    const FVector Extend=Axis*Width*.7;
    M.Face(A-Across-Extend,A+Across-Extend,B+Across+Extend,B-Across+Extend,C,Normal);
    for(int I=1;I<=4;++I)M.C[M.C.Num()-I].A=C.A;
}
}
void FTransformTrail::Start(FSession& G,FRacer& R,int Previous) {
    if(!G.Fleet.IsValidIndex(Previous))return;
    const int Seat=int(&R-G.Racers.GetData());
    if(Seat!=G.ViewSeat()&&FVector::DistSquared(G.CamPos,R.S.Pos)>240.*240.)return;
    Waves.RemoveAllSwap([&](const FWave& W){return W.Index==Seat;});
    auto& Wave=Waves.AddDefaulted_GetRef();
    Wave.Index=Seat;
    Wave.From=Shell(G.Fleet[Previous]);Wave.To=Shell(R.V);
    Wave.Color=R.V.Air()?FColor(91,215,255):R.V.Sea()?FColor(34,255,211):FColor(231,255,69);
    Wave.Model=FCrc::StrCrc32(*R.V.Id);
    Wave.Replay=G.Screen==EScreen::Replay;
}
void FTransformTrail::Draw(FSession& G,FGeo& Flare,float Dt) {
    for(int Index=Waves.Num()-1;Index>=0;--Index) {
        auto& W=Waves[Index];
        const bool Replay=G.Screen==EScreen::Replay;
        W.Age+=Replay?(G.FilmPause?0.f:Dt*G.FilmSpeed):Dt;
        if(W.Age>.73f||W.Replay!=Replay||!G.Racers.IsValidIndex(W.Index)||
            FCrc::StrCrc32(*G.Racers[W.Index].V.Id)!=W.Model||
            (G.Screen!=EScreen::Drive&&G.Screen!=EScreen::Spectate&&!Replay)) {
            Waves.RemoveAtSwap(Index);continue;
        }
        if(G.Racers[W.Index].CameraBlocked)continue;
        const bool Main=W.Index==(Replay?G.Watch:G.ViewSeat());
        const auto& S=G.Racers[W.Index].S;
        const FVector F=S.Rot.GetForwardVector(),Right=S.Rot.GetRightVector(),Up=S.Rot.GetUpVector();
        const auto Eye=G.CamPos;
        if(FVector::DistSquared(Eye,S.Pos)>330.*330.)continue;
        const float T=FMath::Clamp(W.Age/.73f,0.f,1.f);
        const double Blend=FMath::SmoothStep(.0,.45,double(T));
        const FVector Half=FMath::Lerp(W.From,W.To,Blend);
        const FVector P=S.Pos+Up*(W.To.Z*.82);
        const double Expansion=1.+.09*FMath::Sin(T*UE_PI);
        const bool Inside=Main&&(G.Opt.Camera==1||G.Opt.Camera==2);
        const float Gain=Main?(Inside?.38f:1.f):.67f;
        const float Fade=FMath::Clamp(1.8f-T*1.8f,0.f,1.f)*Gain;
        const float Size=FMath::Clamp(float(FMath::Sqrt(Half.Y)),.85f,2.8f);
        auto Edge=[&](double Angle,double Sweep,double FlareOut) {
            const FVector Span=Right*(FMath::Cos(Angle)*Half.Y)+Up*(FMath::Sin(Angle)*Half.Z);
            return P+F*(Sweep*Half.X)+Span*FlareOut;
        };
        // Two broken rings travel from the front axle out past the tail.
        for(int Band=0;Band<(Main?2:1);++Band) {
            const double U=(W.Age-.068*Band)/.39;
            if(U<=0||U>=1)continue;
            const int Count=Main?36:20;
            const double Sweep=1.06-2.19*U;
            FColor C=Band?W.Color:FColor(241,82,255);
            C.A=uint8(209*Fade*FMath::Min(1.,(1.-U)*4.));
            for(int I=0;I<Count;++I) {
                if(I%(Count/4)==0)continue;
                const double A=UE_DOUBLE_TWO_PI*I/Count+U*(Band?-.38:.54);
                const double B=A+UE_DOUBLE_TWO_PI/Count*1.10;
                const FVector A0=Edge(A,Sweep,Expansion),B0=Edge(B,Sweep,Expansion);
                if((A0-Eye).SizeSquared()<.8)continue;
                Stroke(Flare,A0,B0,.125f*Size,C,Eye);
                if(Main)Stroke(Flare,A0,B0,.039f*Size,FColor(238,251,255,C.A),Eye);
            }
        }
        // Wakes originate at the new silhouette. Most of their length
        // follows actual velocity so side-slips and drops stay readable.
        const int Rays=Main?24:10;
        const double Distance=FMath::Clamp(S.Speed*.092+W.To.X*.75,1.7,22.);
        const auto Path=S.Vel.GetSafeNormal(.01,F);
        for(int I=0;I<Rays;++I) {
            const double Age=FMath::Clamp(T*1.29-(I%6)*.057,0.,1.);
            if(Age<=0||Age>=1)continue;
            const double A=I*2.399963+Age*.25;
            FVector Start=Edge(A,-.22-Age*.88,1.02+Age*(.21+.08*(I%3)));
            Start-=Path*(Age*Age*Distance*.84);
            const auto V=Right*FMath::Cos(A)+Up*FMath::Sin(A);
            const FVector End=Start-Path*((.19+.07*(I%4))*Distance)+V*(Age*Size*.38);
            const int Alpha=FMath::Clamp(int(215.f*Gain*FMath::Sin(Age*UE_PI)),0,255);
            FColor C=I%3?W.Color:FColor(240,80,234);C.A=uint8(Alpha);
            Stroke(Flare,Start,End,Size*(I%2?.037f:.072f),C,Eye);
        }
    }
}
}
