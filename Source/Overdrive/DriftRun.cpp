#include "DriftRun.h"
#include "Session.h"
#include "OverdriveGame.h"
namespace OD {
void FDriftRun::Bank(FRacer& R,bool LostChain) {
    if(Chain>0) {
        if(LostChain)R.Award=FMath::Max(0.f,R.Award-Chain);
        else Best=FMath::Max(Best,Chain);
        if(Chain>=12.f){LastHit=Chain;Banner=LostChain?4:3;BannerTime=1.f;}
    }
    Chain=Metres=SideMetres=Window=SlideTime=Lost=0;Level=1;Direction=0;
}
void FDriftRun::Step(FSession& Game,FRacer& R,float Dt) {
    BannerTime=FMath::Max(0.f,BannerTime-Dt);
    const auto& S=R.S;
    const FVector Local=S.Rot.UnrotateVector(S.Vel);
    Angle=float(FMath::RadiansToDegrees(FMath::Atan2(Local.Y,FMath::Max(.001,Local.X))));
    const float AbsAngle=FMath::Abs(Angle);
    const float Advance=FMath::Clamp(R.Distance-HighWater,0.f,S.Speed*Dt*1.16f);
    HighWater=FMath::Max(HighWater,R.Distance);
    const auto& C=Game.CourseFor(R);
    const auto& A=C.Gates[R.Next-1];
    const auto& B=C.Gates[R.Next];
    const double Radius=FMath::Clamp(B.Radius*1.35f,9.f,32.f);
    const double Lateral=FMath::PointDistToSegmentSquared(S.Pos,A.P,B.P);
    const bool Spin=(AbsAngle>63.f||Local.X<-.5)&&S.Speed>6.f&&S.Grounded;
    Lost=Spin?Lost+Dt:FMath::Max(0.f,Lost-2.f*Dt);
    if(Lost>.16f||S.CrashTime>0){Bank(R,true);return;}
    if(Advance<.001f||!S.Grounded||Local.X<4.||S.Speed<7.2f||AbsAngle<8.5f||AbsAngle>59.f||Lateral>Radius*Radius) {
        if(Window>0){Window-=Dt;if(Window<=0)Bank(R);}
        if(Window<LinkSeconds-.24f)SlideTime=0;
        return;
    }
    const int Sign=Angle>0?1:-1;
    float Extra=0;
    if(Direction!=Sign&&AbsAngle>12.f) {
        // Pay once for a meaningful transition. Small wheel corrections
        // cannot retrigger this while the car is straightening.
        if(Direction&&SideMetres>4.f&&Window>0){
            Extra=24.f*Level;++Switches;Banner=2;BannerTime=.65f;LastHit=Extra;
        }
        Direction=Sign;SlideTime=SideMetres=0;
    }
    Window=LinkSeconds;SlideTime+=Dt;Metres+=Advance;SideMetres+=Advance;
    Level=1+(Metres>9.f)+(Metres>22.f)+(Metres>43.f)+(Metres>80.f);
    const float SpeedFactor=FMath::Clamp(S.Speed/22.f,.45f,1.6f);
    const float AngleFactor=FMath::Clamp((AbsAngle-6.f)/26.f,.13f,1.f);
    const float Award=Advance*(.95f+AngleFactor*3.8f)*SpeedFactor*Level+Extra;
    Chain+=Award;R.Award+=Award;
}
void FDriftRun::Gate(FSession& Game,FRacer& R,bool Finish) {
    if(Window>LinkSeconds-.11f&&FMath::Abs(Angle)>=13.f&&R.S.Grounded&&SlideTime>.09f) {
        const float Award=22.f*Level;
        ++Clips;LastHit=Award;R.Award+=Award;Chain+=Award;
        Banner=1;BannerTime=.75f;
        if(Game.Bench&&Game.Test==TEXT("drift"))
            UE_LOG(LogTemp,Display,TEXT("OD_CLIP gate=%d speed=%.2f angle=%.1f level=%d total=%.0f"),R.Next,R.S.Speed,Angle,Level,R.Award);
    }
    if(Finish)Bank(R);
}
void FDriftRun::Pilot(FSession& Game,FRacer& R,int Index,float Dt) {
    const auto& S=R.S;
    auto& C=R.Input;
    if(!S.Grounded||S.Speed<8.f||S.Gear<0||S.CrashTime>0||R.Grace>0||R.AI.Lost>.08f) {
        BrakeTime=0;return;
    }
    const auto& Road=Game.CourseFor(R).Gates;
    const int K=R.Next;
    if(!Road.IsValidIndex(K)||K<1)return;
    const auto& Gate0=Road[K];
    const auto A=(Gate0.P-Road[K-1].P).GetSafeNormal2D();
    const auto B=K+1<Road.Num()?(Road[K+1].P-Gate0.P).GetSafeNormal2D():A;
    const float Distance=FVector::Dist2D(S.Pos,Gate0.P);
    const float Bend=FMath::Atan2(float((A^B).Z),float(A|B));
    const float Aim=float(S.Vel.GetSafeNormal2D()|A);
    const bool Controlled=R.V.Ability==TEXT("drift")||R.V.Body==TEXT("drifttruck");
    const bool Ice=S.Surface==ESurface::Ice;
    const float Pace=FMath::Clamp(.89f+.065f*Game.Opt.Skill+float(Index%4)*.032f,.85f,1.12f);
    Cooldown=FMath::Max(0.f,Cooldown-Dt);
    if(BrakeTime<=0&&Cooldown<=0&&Aim>.78f&&FMath::Abs(Bend)>.134f&&FMath::Abs(Bend)<1.93f&&
       Distance<Gate0.Radius+FMath::Clamp(S.Speed*.54f,6.f,17.f)&&S.Speed<40.f&&C.Brake<.68f&&FMath::Abs(S.Slip)<9.f) {
        Turn=FMath::Sign(Bend)*FMath::Clamp(.62f+.24f*FMath::Abs(Bend),.62f,.90f)*Pace;
        if(Ice)Turn*=.54f;
        BrakeTime=(Ice?.18f:Controlled?.54f:.31f)*Pace;
        Cooldown=(Ice?1.45f:.84f)+.08f*(Index%3);
    }
    if(BrakeTime>0) {
        if(FMath::Abs(S.Slip)>(Ice?13.f:26.f)||Aim<.69f||C.Brake>.89f){BrakeTime=0;return;}
        C.Turn=Turn;C.Gas=FMath::Max(C.Gas,Ice?.32f:.63f);C.Brake=0;C.Boost=false;
        if(Controlled)C.Special=true;else C.Handbrake=true;
        BrakeTime-=Dt;
    }
}
FDriftReadout FDriftRun::Read()const {
    FDriftReadout Cue;
    Cue.Chain=uint16(FMath::Clamp(int(Chain),0,65535));
    Cue.Best=uint16(FMath::Clamp(int(Best),0,65535));
    Cue.Level=Level;Cue.Window=uint8(FMath::Clamp(Window/LinkSeconds*255.f,0.f,255.f));
    Cue.Clips=uint8(FMath::Min(255,Clips));Cue.Degrees=int8(FMath::Clamp(int(Angle),-90,90));
    return Cue;
}
void FDriftRun::Restore(const FDriftReadout& Cue) {
    Chain=Cue.Chain;Best=Cue.Best;Level=FMath::Clamp(int(Cue.Level),1,5);
    Window=Cue.Window*LinkSeconds/255.f;Clips=Cue.Clips;Angle=Cue.Degrees;
}
}
