#include "DashShared.h"

namespace OD {
namespace {
constexpr float Settle=.85f;
FVector FlatForward(const FState& S) {
    return S.Rot.GetForwardVector().GetSafeNormal2D(.0001,FVector::ForwardVector);
}
}
void FSession::PadApproach(FRacer& R,FControls& C,bool Guide,bool Computer) {
    const auto& S=R.S;
    const auto& G=NextGate(R);
    const auto& From=CourseFor(R).Gates[R.Next-1];
    const auto D=G.P-S.Pos;
    const double Radius=D.Size2D();
    if(!G.Touchdown) {
        // Rise out of the confined space over a pad before picking up speed.
        if(From.Touchdown&&G.P.Z>S.Pos.Z+6&&Radius<75&&(Computer||(Guide&&R.Input.Handbrake))) {
            C={};C.Lift=1;
        }
        return;
    }
    if(!S.Grounded) {
        R.PadSink=FMath::Max(0.f,-float(S.Vel.Z));
        R.PadSpeed=float(S.Vel.Size2D());
        R.PadClock=0;
    }
    if(!Computer&&(!Guide||!R.Input.Handbrake)) {
        // A neutral collective must hold the hover when the next marker is
        // below the helicopter. Descend only on the player's command.
        C.Lift=R.Input.Lift;
        return;
    }
    // The pad stabiliser targets ground-relative velocity in the yaw frame.
    // No position or velocity is written directly. A heavy aircraft takes
    // more room to slow down and the pilot still commands descent.
    const FVector Forward=FlatForward(S),Right=FVector::UpVector^Forward;
    const FVector Target=D.GetSafeNormal2D()*FMath::Min(39.,FMath::Min(.93*Radius,FMath::Sqrt(22.*Radius)));
    const double Top=FMath::Max(12.,double(R.V.TopSpeed));
    const double Longitudinal=(Target|Forward),Transverse=(Target|Right);
    const double Throttle=FMath::Clamp((Longitudinal+.96*(Longitudinal-(S.Vel|Forward)))/Top,-1.,1.);
    const double Slide=FMath::Clamp((Transverse+.34*(Transverse-(S.Vel|Right)))/(.43*Top),-1.,1.);
    const float Lift=R.Input.Lift;
    C={};
    C.Gas=float(FMath::Max(0.,Throttle));C.Brake=float(FMath::Max(0.,-Throttle));
    C.Roll=float(Slide);
    const bool Aligned=Radius<FMath::Max(3.1,G.Radius*.49)&&S.Vel.Size2D()<5.4;
    if(!Computer) {
        C.Lift=Lift;
        if(!Aligned&&Lift<0&&S.Pos.Z<G.P.Z+52.)C.Lift=0;
        if(Lift<0&&D.Z> -8)C.Lift=FMath::Max(C.Lift,-.136f);
    }else if(Aligned) {
        // Blend from a full collective descent into a two-metre per second flare.
        C.Lift=-FMath::Clamp(float((-D.Z-6.)*.041),.109f,1.f);
    }else {
        C.Lift=FMath::Clamp(float((FMath::Max(From.P.Z,G.P.Z+68.)-S.Pos.Z)*.05-S.Vel.Z*.07),-.42f,1.f);
    }
}
bool FSession::PadArrived(FRacer& R,float Dt) {
    const auto& G=NextGate(R);
    const FVector D=R.S.Pos-G.P;
    const double Miss=D.Size2D();
    const bool Landed=R.S.Grounded&&FMath::Abs(D.Z)<.60&&Miss<=G.Radius&&R.S.Vel.Size2D()<=2.3;
    R.PadClock=Landed?R.PadClock+Dt:0.f;
    if(R.PadClock<Settle)return false;
    const float Cost=(Miss>G.Radius*.5?2.f:0.f)+(R.PadSink>4.f?3.f:0.f)+(R.PadSpeed>6.f?2.f:0.f);
    R.Penalty+=Cost;
    if(Cost==0)R.Award+=1;
    if(&R==&Me()) {
        Notify(Cost>0?FString::Printf(TEXT("TOUCHDOWN   /   +%.0f s"),Cost):FString(TEXT("SOFT LANDING")));
        Tone(Cost>0?260:1220,.23f);
    }
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_PAD gate=%d centre=%.3f sink=%.3f lateral=%.3f height=%.3f time=%.2f penalty=%.0f"),
        R.Next,Miss,R.PadSink,R.PadSpeed,D.Z,Elapsed,Cost);
    R.PadClock=R.PadSink=R.PadSpeed=0;
    return true;
}
void FSession::PadHUD(AODHUD& H,UCanvas* Canvas,const FRacer& R) const {
    using namespace Dash;
    const auto& Course=CourseFor(R);
    if(!Course.Gates.IsValidIndex(R.Next))return;
    const auto& Gate=Course.Gates[R.Next];
    if(!Gate.Touchdown&&!Course.Gates[R.Next-1].Touchdown&&
        !(Course.Gates.IsValidIndex(R.Next+1)&&Course.Gates[R.Next+1].Touchdown))return;
    FPage D(H,Canvas);
    const float X=45,Y=Opt.Telemetry?418.f:151.f;
    if(!Gate.Touchdown) {
        const bool Lift=Course.Gates[R.Next-1].Touchdown;
        D.Box(X,Y,346,79,Panel);
        D.Text(Lift?TEXT("CLIMB STRAIGHT UP"):TEXT("APPROACH"),X+16,Y+9,23,Lemon);
        D.Text(Lift?TEXT("E / RB   Climb to the gate"):TEXT("Brake over the pad, then descend"),X+16,Y+44,18,White);
        return;
    }
    const auto& S=R.S;
    const FVector Aim=Gate.P-S.Pos,Fwd=FlatForward(S),Side=FVector::UpVector^Fwd;
    const float Offset=Aim.Size2D(),Height=FMath::Max(0.,-Aim.Z);
    const float Sink=FMath::Max(0.,-S.Vel.Z);
    const bool Centred=Offset<Gate.Radius*.5&&S.Vel.Size2D()<4.;
    const auto Accent=R.PadClock>0?Mint:Sink>4.f&&Height<7?Hot:Centred?Mint:Lemon;
    const float CX=X+77,CY=Y+81;
    D.Box(X,Y,397,192,Panel);D.Box(X,Y,5,192,Accent);
    D.Box(CX-54,CY-1,108,2,Dim(White,.32));D.Box(CX-1,CY-54,2,108,Dim(White,.32));
    auto Ring=[&](float Radius,FLinearColor Tint){
        for(int I=0;I<44;++I) {
            const float A=2*UE_PI*I/44;
            D.Box(CX+Radius*FMath::Cos(A)-1,CY+Radius*FMath::Sin(A)-1,3,3,Tint);
        }
    };
    Ring(42,Dim(White,.65));Ring(21,Mint);
    const double Scale=42./FMath::Max(double(Gate.Radius),Aim.Size2D()*.8);
    D.Box(CX+(Aim|Side)*Scale-5,CY-(Aim|Fwd)*Scale-5,10,10,Accent);
    D.Text(R.PadClock>0?TEXT("SETTLING"):Centred?TEXT("DESCEND"):TEXT("LINE UP"),X+153,Y+12,24,Accent);
    D.Text(FString::Printf(TEXT("%.1f m   to centre"),Offset),X+153,Y+49,19,White);
    D.Text(FString::Printf(TEXT("%.1f m   above pad"),Height),X+153,Y+77,19,White);
    D.Text(FString::Printf(TEXT("%.1f m/s   down"),Sink),X+153,Y+105,19,Sink>4.f&&Height<8?Hot:White);
    D.Bar(X+17,Y+142,362,5,R.PadClock/Settle,Mint);
    D.Text(AircraftGuide?TEXT("Hold Space / A to align     Q / LB to land"):TEXT("Land inside the ring and stay still"),X+17,Y+158,17,White,0,362);
}
}
