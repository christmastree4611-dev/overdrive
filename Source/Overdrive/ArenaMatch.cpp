#include "Arena.h"
#include "Session.h"
#include "OverdriveGame.h"

namespace OD {
void FArena::Advance(FSession& G,float Dt) {
    Clock=G.Elapsed;
    if(Mode==EMode::Sumo)Ring=FMath::Max(4.5f,66.f-FMath::Max(0.f,Clock-8.f)*.84f);
    if(G.Me().Out&&(!G.Racers.IsValidIndex(G.Watch)||G.Racers[G.Watch].Out)) {
        for(int I=1;I<G.Racers.Num();++I)if(!G.Racers[I].Out){G.Watch=I;G.Cut=true;break;}
    }
    if(G.Online&&!G.Hosting) {
        if(Mode==EMode::Football&&Pause<=0) {
            Ball+=Velocity*Dt;
            Ball.Z=FMath::Max(Ball.Z,Origin.Z+2.25);
        }
        return;
    }
    if(Pause>0) {
        Pause=FMath::Max(0.f,Pause-Dt);
        if(Pause<=0) {
            if(Goals[0]>=3||Goals[1]>=3||Clock>=Duration)Finish(G);
            else Kickoff(G);
        }
        return;
    }
    int Live=0,Candidate=-1;
    double Closest=121.;
    bool End=false;
    FVector Mark=Crown();
    for(int I=0;I<G.Racers.Num();++I) {
        auto& R=G.Racers[I];auto& S=R.S;
        Cooldown[I]=FMath::Max(0.f,Cooldown[I]-Dt);
        if(R.Out||R.Done)continue;
        const FVector D=S.Pos-Origin;
        if((Mode==EMode::Sumo&&(D.SizeSquared2D()>FMath::Square(Ring+.7)||D.Z< -1.8))||
           (Mode==EMode::Derby&&R.Award<=0.f)) {
            R.Out=true;R.Time=Clock;R.Input={};
            if(!G.Headless) {
                G.BurstAt(S.Pos,FVector(0,0,2),R.V.Paint,18,7.f);
                G.Notify(R.Name+TEXT("    /    OUT"));
            }
            continue;
        }
        ++Live;
        if(D.Z< -3||D.Z>25.) {Place(G,R,false);continue;}
        auto Wall=[&](FVector N,double Over) {
            if(Over<=0.)return;
            S.Pos-=N*Over;
            const double Speed=S.Vel|N;
            if(Speed<=0.)return;
            S.Vel-=N*(1.32*Speed);
            if(!I)G.Shake=FMath::Max(G.Shake,FMath::Min(.9f,float(Speed*.025)));
            if(Mode==EMode::Derby&&Speed>11&&Cooldown[I]<=0) {
                R.Award=FMath::Max(0.f,R.Award-float((Speed-11)*.62));
                Cooldown[I]=.55f;
            }
        };
        const double Margin=FMath::Max(1.,R.V.Width*.52);
        if(Mode==EMode::Football) {
            Wall({FMath::Sign(D.X),0,0},FMath::Abs(D.X)+Margin-78.);
            Wall({0,FMath::Sign(D.Y),0},FMath::Abs(D.Y)+Margin-48.);
        } else if(Mode!=EMode::Sumo)Wall(D.GetSafeNormal2D(),D.Size2D()+Margin-Ring);
        if(Mode==EMode::Crown&&FVector::DistSquared2D(S.Pos,Mark)<=121.&&S.Grounded&&R.Grace<.1) {
            const double Distance=FVector::DistSquared2D(S.Pos,Mark);
            // A small margin prevents the beacon flickering between door-to-door rivals.
            const double Adjusted=Distance-(I==FocusDriver?2.:0.);
            if(Adjusted<Closest){Closest=Adjusted;Candidate=I;}
        }
        if(S.Rot.GetUpVector().Z<.05&&S.Speed<2.5)R.Blocked+=Dt;
        else R.Blocked=0;
        if(R.Blocked>2.4)Place(G,R,false);
        R.Distance=Score(R);
    }
    if(Mode==EMode::Football) {
        PlayBall(G,Dt);
    } else if(Mode==EMode::Crown) {
        if(Candidate!=FocusDriver&&Candidate==0)G.Tone(670,.097f);
        FocusDriver=Candidate;
        if(FocusDriver>=0) {
            auto& Holder=G.Racers[FocusDriver];
            Holder.Award+=Dt;
            if(Holder.Award>=25.f) End=true;
        }
    } else End=Live<=1;
    if((Clock>=Duration&&Pause<=0)||End)Finish(G);
}
void FArena::Save(FArenaFrame& F,bool Finished) const {
    FVector P=Ball-Origin;
    F.X=P.X;F.Y=P.Y;F.Z=P.Z;F.VX=Velocity.X;F.VY=Velocity.Y;F.VZ=Velocity.Z;
    F.Pause=Pause;F.Goals[0]=Goals[0];F.Goals[1]=Goals[1];F.End=Finished;
    F.Possession=uint8(FocusDriver);
}
void FArena::Receive(const FArenaFrame& F,FSession& G) {
    if(!(FMath::Abs(F.X)<100&&FMath::Abs(F.Y)<70&&F.Z>=0&&F.Z<40&&
       FMath::Abs(F.VX)<80&&FMath::Abs(F.VY)<80&&FMath::Abs(F.VZ)<80&&F.Pause>=0&&F.Pause<=3))return;
    if(F.Goals[0]>3||F.Goals[1]>3)return;
    Clock=G.Elapsed;
    FVector P=Origin+FVector(F.X,F.Y,F.Z);
    Ball=FVector::DistSquared(P,Ball)>6.25||F.Pause>0?P:FMath::Lerp(Ball,P,.59);
    Velocity={F.VX,F.VY,F.VZ};
    Pause=F.Pause;
    int Slot=G.Me().NetSlot;
    FocusDriver=F.Possession==254?-2:!G.Racers.IsValidIndex(F.Possession)?-1:F.Possession==Slot?0:F.Possession==0?Slot:int(F.Possession);
    for(int Side=0;Side<2;++Side) {
        if(F.Goals[Side]>Goals[Side]) {
            G.Tone(Side==G.Me().Team?970.f:195.f,.4f);
            G.Notify(Side==G.Me().Team?TEXT("GOAL  /  YOUR TEAM"):TEXT("GOAL  /  RIVALS"));
            if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_GOAL sync team=%d score=%d/%d t=%.2f"),Side,F.Goals[0],F.Goals[1],Clock);
        }
        Goals[Side]=F.Goals[Side];
    }
}
}
