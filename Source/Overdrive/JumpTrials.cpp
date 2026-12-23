#include "DashShared.h"

namespace OD {
namespace {
FString JumpRecord(int Lane){return FString::Printf(TEXT("Vector%d_Accuracy"),Lane);}
float LandingPenalty(float Off,bool Ring){
    const float Target=Off<=6.f?0.f:Off<=12.f?1.f:Off<=22.f?3.f:5.f+FMath::Min(25.f,(Off-22.f)*.18f);
    return Target+(Ring?0.f:7.f);
}
const TCHAR* Zone(float Off) {
    return Off<=6.f?TEXT("BULLSEYE"):Off<=12.f?TEXT("INNER"):Off<=22.f?TEXT("OUTER"):TEXT("WIDE");
}
}
int32 FSession::JumpLane(const FRacer& R) const {
    if(LandingRace())return FJumpPark::Lane(Route.Gates[2].P);
    const auto& S=R.S;auto TestPoint=S.Pos;
    if(TestPoint.X<1050||TestPoint.Z>130||TestPoint.Y<200||TestPoint.Y>472)return INDEX_NONE;
    TestPoint.X=FMath::Max(1440.,TestPoint.X);
    const int Lane=FJumpPark::Lane(TestPoint);
    return Lane<0||(!R.Meter.State.Active&&Total>R.LandingAt+6.f&&
         (TestPoint.X>FJumpPark::Launch(Lane).X||S.Rot.GetForwardVector().X<.45))?INDEX_NONE:Lane;
}
void FSession::JumpStep(FRacer& R) {
    auto& State=R.Meter.State;
    const bool User=&R==&Me();
    const bool Ring=State.ThroughRing;
    const int Prev=State.Serial;
    R.Meter.Measure(R.S.Pos,R.S.Grounded);
    if(User) {
        Island.MeasureJump(R.S.Pos,R.S.Grounded);
        if(!Ring&&State.ThroughRing)Tone(1190,.19f);
    }
    if(State.Serial==Prev)return;
    R.LandingAt=Total;
    const float Cost=LandingPenalty(State.Miss,State.ThroughRing);
    if(LandingRace()) {
        if(State.Lane!=JumpLane(R)||R.Next+1!=Route.Gates.Num()||R.Award!=0.f)return;
        if(!Online||Hosting) {
            // The existing replicated objective field carries the host's result.
            // Zero is reserved for a skipped jump, the sign records the ring.
            R.Award=(State.Miss+1.f)*(State.ThroughRing?1.f:-1.f);
            R.Penalty+=Cost;
        }
    } else if(User&&State.ThroughRing&&!Bench&&!Online) {
        const auto Key=JumpRecord(State.Lane);
        auto& Best=Records.FindOrAdd(Key);
        if(!Best||Best>State.Miss+.001f){Best=State.Miss+.001f;WriteProfile();}
    }
    if(User)Tone(Cost==0.f?1380:Cost>5.f?220:610,.28f);
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_JUMP lane=%d ring=%d distance=%.2f miss=%.2f cost=%.2f penalty=%.2f"),
        State.Lane,State.ThroughRing,State.Distance,State.Miss,Cost,R.Penalty);
}
void FSession::JumpHUD(AODHUD& H,UCanvas* Canvas,const FRacer& R) const {
    using namespace Dash;
    const int Lane=JumpLane(R);
    if(Lane<0||R.V.Air()||R.V.Sea())return;
    FPage D(H,Canvas);
    const auto& S=R.S;const auto& State=R.Meter.State;
    const float X=45,Y=Opt.Telemetry?418.f:Race?142.f:115.f;
    const auto Lip=FJumpPark::Launch(Lane);
    const float Span=FJumpPark::Target(Lane).X-Lip.X;
    const float Target=FJumpPark::Speed(Lane);
    const float Error=S.Speed*3.6f-Target;
    const bool Flight=State.Active;
    const bool Result=Race?R.Award!=0.f:State.Serial&&Total<R.LandingAt+6.f&&!Flight&&State.Lane==Lane;
    if(Result) {
        const bool Ring=Race?R.Award>0.f:State.ThroughRing;
        const float Off=Race?FMath::Abs(R.Award)-1.f:State.Miss;
        const float Cost=LandingPenalty(Off,Ring);
        const auto Colour=Cost<=0?Mint:Cost<=3?Lemon:Hot;
        D.Box(X,Y,338,96,Panel);D.Box(X,Y,5,96,Colour);
        D.Text(Zone(Off),X+17,Y+9,25,Colour,0,164);
        D.Text(FString::Printf(TEXT("%.1f m off"),Off),X+320,Y+9,24,White,1);
        D.Text(Ring?TEXT("Ring cleared"):TEXT("Ring missed"),X+17,Y+42,19,White);
        D.Text(FString::Printf(TEXT("%.1f m jump"),State.Distance),X+321,Y+42,19,White,1);
        const float Best=Records.FindRef(JumpRecord(Lane));
        D.Text(Race?FString::Printf(TEXT("Landing penalty     +%.1f s"),Cost):
            Best>0.f?FString::Printf(TEXT("Best with ring     %.1f m off"),Best-.001f):FString(TEXT("Clear the ring to record a best")),X+17,Y+67,17,Ash);
        return;
    }
    const bool Launching=S.Pos.X>=1636.;
    const bool Clear=State.ThroughRing;
    const bool TooFar=!Flight&&S.Pos.X>Lip.X+30;
    const bool Match=FMath::Abs(Error)<3.f;
    const auto Colour=TooFar?Hot:Flight?(Clear?Mint:Lemon):Match?Mint:Error>0?Hot:Lemon;
    D.Box(X,Y,338,99,Panel);D.Box(X,Y,5,99,Colour);
    D.Text(TooFar?TEXT("MISSED JUMP"):Flight?Clear?TEXT("RING CLEARED"):TEXT("IN FLIGHT"):
        Match||Launching?TEXT("COAST"):Error>0?TEXT("BRAKE"):TEXT("ACCELERATE"),X+18,Y+10,23,Colour,0,171);
    D.Text(Flight?FString::Printf(TEXT("%.0f m"),State.Distance):FString::Printf(TEXT("%.0f %s"),Target*(Opt.Units?.621371f:1.f),Opt.Units?TEXT("mph"):TEXT("km/h")),X+321,Y+8,27,White,1);
    D.Text(TooFar?TEXT("Recover for another approach"):Flight?
        FString::Printf(TEXT("Landing target    %.0f m"),Span):
        FString::Printf(TEXT("Ramp in %.0f m    /    Land at %.0f m"),FMath::Max(0.,Lip.X-S.Pos.X),Span),
        X+18,Y+46,18,Ash,0,310);
    const float Aim=Flight?.79f:.66f;
    const float Ratio=Flight?State.Distance/Span:S.Speed*3.6f/Target;
    D.Bar(X+18,Y+78,302,5,FMath::Clamp(Ratio*Aim,0.f,1.f),Colour);
    D.Box(X+16+302*Aim,Y+72,4,17,White);
}
}
