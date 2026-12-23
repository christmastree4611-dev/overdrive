#include "Pursuit.h"
#include "Arena.h"
#include "DashShared.h"

namespace OD {
int FPursuit::Opponent(const FSession& G,int Seat) const {
    if(G.Route.Tag==TEXT("marine"))return G.Id(Seat==Target?TEXT("barranca"):TEXT("orca"));
    if(G.Route.Tag==TEXT("rural"))return G.Id(Seat==Target?TEXT("nomad"):TEXT("tempest"));
    if(Seat==Target)return G.Id(TEXT("hanko"));
    return G.Id(Seat%3==1?TEXT("sentry"):Seat%3==2?TEXT("saber"):TEXT("marshal"));
}
void FPursuit::Begin(FSession& G) {
    if(!G.Racers.IsValidIndex(Target))return;
    Active=true;
    PlayerPatrol=Target!=0||G.Online&&G.NetSize()>1;
    const auto& Gate=G.Route.Gates[0];
    const bool Water=G.Route.Tag==TEXT("marine");
    int Row=0;
    const FVector X=Gate.X(),Y=Gate.Y();
    for(int I=0;I<G.Racers.Num();++I) {
        auto& R=G.Racers[I];auto& S=R.S;
        R.Team=I==Target?0:1;
        S.Rot=Gate.Q;
        S.Pos=Gate.P+FVector::UpVector*(Water?.6:.16);
        if(I==Target) {
            S.Pos+=X*(Water?51.:34.);
            S.Vel=X*(Water?16.:14.);
            S.Boost=.79;
        } else {
            R.Lane=(Row%2?1:-1)*(Water?4.25:2.32);
            S.Pos+=Y*R.Lane-X*((Row/2)*(Water?14.:8.3));
            S.Vel=X*10.;
            ++Row;
        }
        S.Speed=S.Vel.Size();
        R.Grace=1.15f;
    }
    if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_HUNT start runner=%d model=%s pursuers=%d"),Target,*G.Racers[Target].V.Id,G.Racers.Num()-1);
}
FVector FPursuit::Aim(const FSession& G) const {
    if(G.Racers.IsValidIndex(Target)&&Target!=0)return G.Racers[Target].S.Pos;
    return G.NextGate(G.Me()).P;
}
void FPursuit::Drive(FSession& G,int Seat,FControls& C,bool AI,float Dt) {
    if(!Active||!G.Racers.IsValidIndex(Target))return;
    auto& R=G.Racers[Seat];
    const auto& Mark=G.Racers[Target];
    auto& S=R.S;
    const auto& Lead=Mark.S;
    const bool Host=!G.Online||G.Hosting;
    if(Seat==Target) {
        const bool Evade=AI?(Stun>.12f||Heat>.46f):C.Special;
        if(Host&&G.Elapsed>2.f&&Evade&&Escape<=0) {
            Escape=18.f;Jammer=2.95f;Stun=0;Heat=FMath::Max(0.f,Heat-.19f);
            S.Boost=FMath::Min(1.f,S.Boost+.28f);
            if(!G.Headless)G.BurstAt(S.Pos+FVector::UpVector,FVector::UpVector,FColor(255,204,52),27,8);
            G.Tone(1210,.14f);
            if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_JAM seat=%d t=%.1f"),Seat,G.Elapsed);
        }
        if(AI&&Jammer>1.2f&&C.Gas>.86f&&FMath::Abs(C.Turn)<.18f)C.Boost=true;
        if(Stun>0) {
            C.Gas*=.22f;C.Boost=false;
            S.Vel.X*=FMath::Exp(-.37*Dt);
            S.Vel.Y*=FMath::Exp(-.37*Dt);
        }
    } else {
        const FVector Delta=Lead.Pos-S.Pos;
        const double Gap=Delta.Size();
        const double Alignment=Delta.GetSafeNormal()|S.Rot.GetForwardVector();
        const bool Player=!Seat||R.NetSlot>=0;
        const bool Armed=AI?Gap<34&&G.Elapsed>7.f&&(Player||(!PlayerPatrol&&Seat==Nearest)):C.Special;
        if(Host&&Pulse<=0&&Jammer<=0&&Armed&&G.Elapsed>1.5f&&Gap<=42&&Alignment>.36&&FMath::Abs(Delta.Z)<7.) {
            if(Player)Channel=5.f;
            Pulse=11.f;Stun=1.55f;Heat=FMath::Min(1.f,Heat+.13f);
            if(!G.Headless)G.BurstAt(Lead.Pos+FVector::UpVector,FVector::UpVector,FColor(72,227,255),34,9);
            G.Tone(187,.24f);
            if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_PULSE seat=%d t=%.1f range=%.1f"),Seat,G.Elapsed,Gap);
        }
        if(AI) {
            // Use the racing line at range. Close to the runner, lead its
            // position and match its speed instead of driving through it.
            if(Gap<(R.V.Sea()?98.:57.)&&FMath::Abs(Delta.Z)<6.) {
                const double AimAhead=FMath::Clamp(Gap*.009,.07,.41);
                const FVector V=Lead.Vel.GetSafeNormal();
                const FVector Goal=Lead.Pos+Lead.Vel*AimAhead-V*(Seat%2?5.:2.3)+
                    Lead.Rot.GetRightVector()*(Seat==Nearest?0.:R.Lane*1.52);
                const FVector Local=S.Rot.UnrotateVector(Goal-S.Pos);
                const double Error=FMath::Atan2(Local.Y,Local.X);
                const double Blend=FMath::Clamp((57.-Gap)*.046,0.,1.);
                const double Steering=FMath::Clamp(Error*1.88-S.Omega.Z*.15,-1.,1.);
                if(Alignment>.28||Gap<24.)C.Turn=FMath::Lerp(C.Turn,float(Steering),float(Blend));
                if(Alignment>.52) {
                    float Desired=Lead.Speed+float(FMath::Clamp((Gap-7.5)*.64,-6.,18.));
                    C.Gas=FMath::Clamp(.23f+(Desired-S.Speed)*.31f,0.f,1.f);
                    C.Brake=FMath::Clamp((S.Speed-Desired-1.f)*.15f,0.f,1.f);
                    C.Boost=G.Opt.Skill>0&&Gap>24.&&S.Speed<Desired-5.f;
                } else if(Gap<23.&&Alignment<.1) {
                    C.Boost=false;C.Handbrake=S.Speed>12;C.Brake=S.Speed>14?.65f:0.f;C.Gas=S.Speed<15?.84f:0.f;
                }
            }
        }
    }
    C.Special=false;
}
void FPursuit::Advance(FSession& G,float Dt) {
    if(!Active||G.Finished||!G.Racers.IsValidIndex(Target))return;
    auto& Mark=G.Racers[Target];
    if(Mark.Out){Finish(G,true);return;}
    if(Mark.Done){Finish(G,false);return;}
    Pulse=FMath::Max(0.f,Pulse-Dt);Escape=FMath::Max(0.f,Escape-Dt);
    Jammer=FMath::Max(0.f,Jammer-Dt);Stun=FMath::Max(0.f,Stun-Dt);
    Nearest=-1;NearestGap=1.e5f;
    int InRange=0,Field=0;
    Channel=FMath::Max(0.f,Channel-Dt);
    PlayerPatrol=false;
    for(int I=0;I<G.Racers.Num();++I) {
        auto& R=G.Racers[I];if(I==Target||R.Out)continue;
        ++Field;
        const bool Player=!I||R.NetSlot>=0;
        PlayerPatrol|=Player;
        const float Gap=FVector::Distance(Mark.S.Pos,R.S.Pos);
        const bool Level=FMath::Abs(Mark.S.Pos.Z-R.S.Pos.Z)<5.5;
        if(Level&&R.Grace<=0) {
            if(Gap<NearestGap){Nearest=I;NearestGap=Gap;}
            if(Gap<19){++InRange;if(Player)Channel=4.f;}
        }
        // Keep an officer's own approach to a turn until they actually reach it.
        // They can skip gates to intercept, but can't recover ahead of the runner.
        const auto& Gate=G.NextGate(R);
        const auto& Last=G.Route.Gates[R.Next-1];
        const bool AtTurn=FVector::Dist(Gate.P,R.S.Pos)<Gate.Radius ||
            ((R.S.Pos-Gate.P)|(Gate.P-Last.P))>0.;
        if(R.Next<Mark.Next&&(AtTurn||Gap<24||R.Next+3<Mark.Next)) {
            R.Next=Gap<24?Mark.Next:FMath::Max(R.Next+1,Mark.Next-3);
            R.LastGate=G.Elapsed;
        }
        R.Distance=FMath::Max(0.f,Mark.Distance-Gap);
    }
    if(!Field){Finish(G,false);return;}
    if(G.Elapsed>3&&Mark.Grace<=0&&Jammer<=0&&InRange) {
        const float Speed=Mark.S.Speed;
        const float SpeedFactor=FMath::Clamp(1.25f-Speed*.018f,.28f,1.f);
        const float Rate=(NearestGap<9?.085f:.042f)+FMath::Min(2,InRange-1)*.012f;
        const float Stopped=FMath::Clamp((13-Speed)*.021f,0.f,.25f);
        const float Gain=(PlayerPatrol&&Channel<=0)?.22f:1.f;
        const float Limit=(PlayerPatrol&&Channel<=0)?FMath::Max(Heat,.75f):1.f;
        Heat=FMath::Min(Limit,Heat+Dt*Gain*(Rate*SpeedFactor+Stopped));
        Cool=3.f;
    } else {
        Cool-=Dt;
        if(Cool<=0||Jammer>0)Heat=FMath::Max(0.f,Heat-Dt*(Jammer>0?.035f:.031f));
    }
    Peak=FMath::Max(Peak,Heat);
    if(Heat>=1)Finish(G,true);
}
void FPursuit::Finish(FSession& G,bool Stop) {
    if(G.Finished)return;
    Caught=Stop;
    for(int I=0;I<G.Racers.Num();++I) {
        auto& R=G.Racers[I];if(R.Out)continue;
        if(!R.Done)R.Time=G.Elapsed+R.Penalty;
        R.Done=true;R.Place=Won(I)?1:2;R.LastGate=G.Elapsed;
    }
    if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_HUNT finish caught=%d role=%s won=%d peak=%.3f t=%.3f gate=%d"),Stop,
        !Target?TEXT("runner"):TEXT("interceptor"),Won(0),Peak,G.Elapsed,G.Racers[Target].Next);
    G.WrapUp();
}
FString FPursuit::Outcome(int Seat) const {
    if(Seat==Target)return Caught?TEXT("CAUGHT"):TEXT("ESCAPED");
    return Caught?TEXT("INTERCEPTED"):TEXT("GOT AWAY");
}
void FPursuit::Save(FArenaFrame& F) const {
    F.X=Heat;F.Y=Pulse;F.Z=Escape;F.VX=Stun;F.VY=Jammer;F.VZ=Peak;F.Pause=NearestGap;
    F.End=uint8(Caught);F.Possession=uint8(Target);
}
void FPursuit::Receive(FSession& G,const FArenaFrame& F,int Seat) {
    int I=F.Possession==Seat?0:F.Possession==0?Seat:F.Possession;
    if(!G.Racers.IsValidIndex(I)||!FMath::IsFinite(F.X+F.Y+F.Z+F.VX+F.VY+F.VZ+F.Pause))return;
    Target=I;Pulse=F.Y;Escape=F.Z;Stun=F.VX;Jammer=F.VY;
    Caught=F.End!=0;Heat=FMath::Clamp(F.X,0.f,1.f);Peak=F.VZ;NearestGap=F.Pause;
}
void FPursuit::HUD(FSession& G,AODHUD& H,UCanvas* Canvas) const {
    using namespace Dash;
    if(!G.Racers.IsValidIndex(Target))return;
    FPage D(H,Canvas);
    const auto& Mark=G.Racers[Target];
    const bool Lead=Target==0;
    const double Gap=Lead?NearestGap:FVector::Dist(G.Me().S.Pos,Mark.S.Pos);
    const float Charge=Lead?Escape:Pulse;
    const auto Tint=Lead?Lemon:Mint;
    const float Y=G.Opt.Telemetry?420.f:142.f;
    D.Box(45,Y,337,124,Panel);D.Box(45,Y,5,124,Tint);
    D.Text(Lead?TEXT("LOSE THE PATROL"):Gap<=19?TEXT("STAY CLOSE"):TEXT("CLOSE THE GAP"),62,Y+10,20,Tint);
    D.Text(Gap>5000?TEXT("--"):FString::Printf(TEXT("%.0f m"),Gap),367,Y+10,20,White,1);
    D.Text(FString::Printf(TEXT("Capture   %d%%"),FMath::RoundToInt(Heat*100.f)),62,Y+42,19,White);
    D.Text(Jammer>0?TEXT("JAMMED"):Stun>0?TEXT("PULSE"):Gap<=19?TEXT("IN RANGE"):TEXT("19 m"),367,Y+42,19,Heat>.65f?Hot:Ash,1);
    D.Bar(62,Y+72,304,6,Heat,Heat>.65f?Hot:Mint);
    const FString Equipment=Lead?TEXT("Jammer"):TEXT("Pulse");
    const FString Label=Charge>0?Equipment+FString::Printf(TEXT("    %.1f s"),Charge):TEXT("F / Pad B    ")+Equipment+(Lead?TEXT(""):TEXT("     42 m ahead"));
    D.Text(Label,62,Y+91,19,Charge>0?Ash:Lemon,0,305);
    if(!Lead&&G.Count<=0) {
        const FVector U=G.CamRot.UnrotateVector(Mark.S.Pos+FVector(0,0,Mark.V.Height+1.4)-G.CamPos);
        const float Scale=.5f*D.W/FMath::Tan(FMath::DegreesToRadians(G.CamFov*.5f));
        if(U.X>1.) {
            const float X=D.W*.5f+float(U.Y/U.X)*Scale,YY=D.Ht*.5f-float(U.Z/U.X)*Scale;
            if(X>30&&X<D.W-30&&YY>86&&YY<D.Ht-20) {
                D.Line(X-16,YY-15,X,YY,Lemon,4);D.Line(X+16,YY-15,X,YY,Lemon,4);
                D.Box(X-67,YY-53,134,31,Panel);D.Text(TEXT("RUNNER"),X,YY-49,19,Lemon,.5);
            }
        }
    }
}
}
