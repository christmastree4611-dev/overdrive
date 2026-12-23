#include "Arena.h"
#include "Session.h"
#include "OverdriveGame.h"

namespace OD {
void FArena::Kickoff(FSession& G) {
    Ball=Origin+FVector(0,(Goals[0]+Goals[1])%2?-7.:6.,2.26);
    for(auto& R:G.Racers) if(!R.Out) Place(G,R,true);
    Velocity=FVector::ZeroVector;
    LastTouch=-1;
    G.Tone(815,.18f);
}
void FArena::PlayBall(FSession& G,float Dt) {
    constexpr double Radius=2.25;
    Ball+=Velocity*Dt;
    Velocity.Z-=13.6*G.Rules.Gravity*Dt;
    Velocity*=1.-.062*Dt;
    const double FloorZ=Origin.Z+Radius;
    if(Ball.Z<FloorZ) {
        Ball.Z=FloorZ;
        Velocity.Z=Velocity.Z<-.85?-Velocity.Z*.57:0.;
        Velocity*=1.-.43*Dt;
    } else if(Ball.Z>Origin.Z+24.) {
        Ball.Z=Origin.Z+24.;
        Velocity.Z=-FMath::Abs(Velocity.Z)*.65;
    }
    // Contact a rounded body along its whole length. Flattening the vertical
    // impulse makes a low bonnet capable of passing a four-metre ball.
    for(int I=0;I<G.Racers.Num();++I) {
        auto& R=G.Racers[I];auto& S=R.S;
        if(R.Out||R.Done||R.Grace>.5f||FVector::DistSquared(S.Pos,Ball)>256.)continue;
        const double Reach=FMath::Max(.4,R.V.Width*.53);
        const FVector Axis=S.Rot.GetForwardVector()*FMath::Max(0.,R.V.Length*.5-Reach);
        const FVector C=S.Pos+S.Rot.GetUpVector()*FMath::Max(.78,R.V.Height*.57);
        const FVector Point=FMath::ClosestPointOnSegment(Ball,C-Axis,C+Axis);
        FVector N=Ball-Point;
        const double Pen=Radius+Reach-N.Size();
        if(Pen<=0.) continue;
        if(!N.Normalize())N=S.Rot.GetForwardVector();
        Ball+=N*(Pen+.002);
        const double Rise=FMath::Clamp(N.Z,-.82,.82);
        FVector Flat=N.GetSafeNormal2D();
        if(Flat.IsNearlyZero())Flat=S.Rot.GetForwardVector().GetSafeNormal2D();
        const FVector Kick=(Flat+FVector::UpVector*Rise*.59).GetSafeNormal();
        const FVector SurfaceSpeed=S.Vel+(S.Omega^(Point-C));
        const double Into=(SurfaceSpeed-Velocity)|Kick;
        if(Into<=0.)continue;
        const double J=FMath::Min(51.,Into*1.57+FMath::Min(3.,S.Speed*.15));
        Velocity+=Kick*J;
        Velocity.Z=FMath::Clamp(Velocity.Z,-22.,16.);
        Velocity=Velocity.GetClampedToMaxSize(51.);
        S.Vel-=Kick*(J*FMath::Min(.32,117./R.V.Mass));
        if(Into>1.8) {
            LastTouch=I;
            if((!I||FVector::Dist2D(G.Me().S.Pos,Ball)<22)&&!G.Headless)G.Tone(115.+Into*2.2,.08);
            if(!G.Headless&&Into>5.)G.BurstAt(Point,Velocity*.31,R.V.Paint,6,4);
        }
    }
    const FVector Relative=Ball-Origin;
    auto Rebound=[](double D,double Limit,double& P,double& V) {
        if(FMath::Abs(D)<=Limit)return;
        double Sign=FMath::Sign(D);
        P-=D-Sign*Limit;
        if(V*Sign>0)V*=-.77;
    };
    Rebound(Relative.Y,48.-Radius,Ball.Y,Velocity.Y);
    const bool Mouth=FMath::Abs(Relative.Y)<14.-Radius*.72&&Relative.Z<10.5-Radius*.84;
    if(!Mouth) Rebound(Relative.X,78.-Radius,Ball.X,Velocity.X);
    else if(FMath::Abs(Relative.X)>78.) {
        const int Side=Relative.X>0?0:1;
        ++Goals[Side];
        Pause=2.25f;Velocity=FVector::ZeroVector;
        G.Tone(Side==G.Me().Team?970.f:195.f,.4f);
        if(!G.Headless)for(int I=0;I<6;++I)G.BurstAt(Ball,FVector(0,0,1+I),Side?FColor(255,81,32):FColor(20,241,191),16,10);
        G.Notify(Side==G.Me().Team?TEXT("GOAL  /  YOUR TEAM"):TEXT("GOAL  /  RIVALS"));
        if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_GOAL team=%d score=%d/%d touch=%d t=%.2f"),Side,Goals[0],Goals[1],LastTouch,Clock);
    }
}
}
