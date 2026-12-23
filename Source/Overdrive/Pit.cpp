#include "Pit.h"
#include "Session.h"
#include "IslandBelvedere.h"

namespace OD {
namespace {
using Circuit=FStarling;
FVector Branch(const FCourse& C){return C.Downs()?FBelvedere::Shift():FVector::ZeroVector;}
float Consumption(const FCourse& C){return FMath::Clamp(C.Length/float(Circuit::Length),.82f,1.7f);}
double Ease(double A,double B,double X) {
    const double U=FMath::Clamp((X-A)/(B-A),0.,1.);
    return U*U*(3.-2.*U);
}
// Follow the exact branch of the GP, peel out of the fast lane 42 m
// before the assigned service bay, then merge back over the next 39 m.
double Lane(double X,double Bay) {
    return Circuit::MainY+46.*(Ease(Circuit::EntryX,4158.,X)-Ease(4452.,Circuit::ExitX,X))
        +8.*(Ease(Bay-42.,Bay-4.,X)-Ease(Bay+4.,Bay+43.,X));
}
float NextLapWater(const FSession& G,const FRacer& R,bool Start) {
    if(!G.Forecast())return G.Climate.Water;
    const float Lap=R.BestLap>0?R.BestLap:Consumption(G.Route)*FMath::Clamp(9250.f/FMath::Max(R.V.TopSpeed,1.f),98.f,155.f);
    // Include travel to the pit exit and the drying lag. A brief shower
    // near the entry can be over before a fresh set reaches the first bend.
    const float Approach=Start?0.f:36.f+FMath::Clamp((R.Lap*G.Route.Length-R.Distance-900.f)/36.f,0.f,19.f);
    const float Step=(Approach+Lap)/24.f;
    float Total=0,W=G.Climate.Water;
    int Count=0;
    for(int I=1;I<=24;++I){
        const float At=Step*I;
        const float Rain=FClimate::RainAt(G.Forecast(),G.NightShift()?0:G.Opt.Weather,G.Climate.Age+At);
        const float Target=FClimate::Saturation(Rain);
        W+=(Target-W)*(1.f-FMath::Exp(-Step*(Target>W?.155f:.018f)));
        if(At>=Approach){Total+=W;++Count;}
    }
    return Total/FMath::Max(1,Count);
}
float Pace(const FStint& Plan,double X) {
    if(Plan.Phase==FStint::Working)return 0;
    if(X<4010.)return float(FMath::Sqrt(28.*28.+17.*(4010.-X)));
    if(X<4158.)return float(FMath::Min(28.,FMath::Sqrt(21.3*21.3+10.*(4158.-X))));
    if(X>4452.)return float(21.3+5.7*Ease(4452.,4486.,X)+21.*Ease(4550.,4630.,X));
    const double Bay=Circuit::Box(Plan.Slot).X;
    if(Plan.Phase==FStint::Entering) {
        const double Gap=FMath::Max(0.,Bay-X);
        return float(FMath::Min(21.3,FMath::Min(1.4+Gap*1.43,FMath::Sqrt(11.7*Gap))));
    }
    return float(FMath::Min(21.3,FMath::Sqrt(10.*FMath::Max(.1,X-Bay)+4.)));
}
}
void FStintFrame::Capture(const FRacer& R) {
    const FTyreSet& T=R.S.Tyres;
    for(int I=0;I<4;++I){
        Temp[I]=uint8(FMath::Clamp(FMath::RoundToInt(T.Heat[I]),0,255));
        Loss[I]=uint8(FMath::Clamp(FMath::RoundToInt(T.Wear[I]*255),0,255));
    }
    const auto& P=R.Stint;
    State=T.Compound|(P.Phase<<2)|(P.Request?16:0);
    Stops=P.Stops;
    Plan=P.Choice|(P.Set<<3);
    Service=uint8(FMath::Clamp(FMath::RoundToInt(P.Service*255),0,255));
}
void FStintFrame::Apply(FRacer& R,int Seat,bool Local) const {
    auto& T=R.S.Tyres;auto& P=R.Stint;
    for(int I=0;I<4;++I){T.Heat[I]=Temp[I];T.Wear[I]=Loss[I]/255.f;}
    T.Compound=State&3;
    P.Slot=FMath::Clamp(Seat,0,15);P.Phase=(State>>2)&3;P.Stops=Stops;
    P.Service=Service/255.f;P.Set=FMath::Min(int(Plan>>3),4);
    if(!Local)P.Choice=Plan&7;
    if(!Local||P.InLane())P.Request=(State&16)?R.Lap:0;
}
uint8 FSession::SelectSet(const FRacer& R,int Remaining,bool Start) const {
    if(Remaining<=0)return FStint::Soft;
    // Evaluate the condition of the surface during the next stint. Rain
    // intensity changes before the rubbered-in line has absorbed or shed it.
    const float Damp=NextLapWater(*this,R,Start);
    if(Damp>.57f)return FStint::Wet;
    const int Mandatory=FMath::Max(0,StopsNeeded()-int(R.Stint.Stops)-(Start?0:1));
    const float Run=Remaining*Rules.TyreRate*Consumption(Route)/float(Mandatory+1);
    return Run<=2.32f?FStint::Soft:Run<=4.15f?FStint::Medium:FStint::Hard;
}
void FSession::PitInitialize(FRacer& R,int Index) {
    auto& P=R.Stint;
    P=FStint();P.Slot=Index;
    if(!InStint())return;
    const bool Human=Index==0||(Online&&Index<NetSize());
    int Set=Human?(Index==0?StartingSet:Lobby.Assigned?int(Lobby.Seats[Index].Tyre):int(FStint::Auto)):int(FStint::Auto);
    if(Set==FStint::Auto) {
        Set=SelectSet(R,TotalLaps,true);
        if(!Human&&Set!=FStint::Wet&&TotalLaps>2){
            if(Index%4==1)Set=FStint::Soft;
            if(Index%4==2&&TotalLaps>4)Set=FStint::Hard;
        }
    }
    R.S.Tyres.Fit(Set);
}
void FSession::PitCall(bool Change,int Direction) {
    if(!InStint()||Me().Done||Me().Out)return;
    auto& R=Me();auto& P=R.Stint;
    if(P.Phase==FStint::Working||P.Phase==FStint::Leaving){Notify(TEXT("Tyre change locked"));return;}
    if(Change) {
        P.Choice=uint8((P.Choice+5+Direction)%5);
        if(P.Phase==FStint::Entering)P.Set=P.Choice==FStint::Auto?SelectSet(R,TotalLaps-R.Lap):P.Choice;
        Notify(FString(TEXT("NEXT SET    /    "))+FStint::Name(P.Choice),1.45f);
    } else if(!P.InLane()){
        const bool Passed=R.Distance-(R.Lap-1)*Route.Length>Route.Length-840.;
        if(!P.Request&&Passed&&R.Lap==TotalLaps){Notify(TEXT("Pit entry closed    /    Final lap"));return;}
        P.Request=P.Request?0:R.Lap+int(Passed);
        Notify(P.Request?(Passed?TEXT("Box next lap"):TEXT("Box this lap    /    Assisted entry")):TEXT("Stay out"));
        Tone(P.Request?780:475,.13f);
    }
}
void FSession::PitDrive(FRacer& R,FControls& Drive,bool Bot,float Dt) {
    auto& P=R.Stint;auto& S=R.S;
    const FVector Local=S.Pos-Branch(Route);
    const double X=Local.X;
    const float Distance=R.Distance-(R.Lap-1)*Route.Length;
    const int Left=TotalLaps-R.Lap;
    if((!Online||Hosting)&&!P.InLane()&&Distance>Route.Length-1500&&Distance<Route.Length-840&&P.DecisionLap!=R.Lap&&Bot) {
        P.DecisionLap=R.Lap;
        const int Due=StopsNeeded()-int(P.Stops);
        const auto& Set=S.Tyres;
        const float ForecastWater=NextLapWater(*this,R,false);
        const bool Wet=Set.Compound==FStint::Wet;
        const float Risk=float(P.Slot%4)*.032f;
        const bool Drying=Wet&&ForecastWater<.42f-Risk;
        const bool Soaking=!Wet&&ForecastWater>.66f+Risk;
        // An unscheduled stop costs about 24 seconds here. With just a lap
        // left on usable tyres it usually pays to cope with a passing shower.
        const bool RainChange=(Drying||Soaking)&&(Due>0||(Drying&&Left>1)||(Soaking&&Left>2&&ForecastWater>.88f));
        const float Predicted=Set.Worn()+Rules.TyreRate*Consumption(Route)*(Set.Compound==1?.27f:Set.Compound==2?.12f:.18f);
        const int Interval=FMath::CeilToInt(float((P.Stops+1)*TotalLaps)/(StopsNeeded()+1));
        const int Planned=FMath::Clamp(Interval+int(P.Slot%3)-1,1,FMath::Max(1,TotalLaps-1));
        if(Due>Left||(Left>0&&(S.Damage>.44f||RainChange||(Predicted>.89f&&(Left>=2||Due>0))||
            (Due>0&&(R.Lap>=Planned||Left<=Due)))))P.Request=R.Lap;
    }
    if((!Online||Hosting)&&!P.InLane()&&P.Request&&P.Request<=R.Lap&&Distance>Route.Length-965.f&&Distance<Route.Length-805.f&&
        X>=3880.&&X<3960.&&FMath::Abs(Local.Y-Circuit::MainY)<22.&&S.Vel.X>1.&&S.Grounded) {
        P.Phase=FStint::Entering;P.Request=0;P.EntryTime=Elapsed;P.Service=P.LimitPeak=P.Work=0;
        P.Set=P.Choice==FStint::Auto?SelectSet(R,Left):P.Choice;
        R.Grace=.5f;
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_PIT enter seat=%d lap=%d t=%.2f x=%.2f speed=%.1f set=%d life=%.2f road=%.2f next=%d"),P.Slot,R.Lap,Elapsed,X,S.Speed,S.Tyres.Compound,S.Tyres.Life(),Rules.Wet,P.Set);
    }
    if(!P.InLane())return;
    R.Grace=.6f;R.Blocked=0;R.LastGate=Elapsed;
    Drive=FControls();
    const double Bay=Circuit::Box(P.Slot).X;
    const double Aim=X+FMath::Clamp(S.Speed*.44,4.,14.);
    const FVector Forward=S.Rot.UnrotateVector(FVector(Aim-X,Lane(Aim,Bay)-Local.Y,0));
    const float Target=Pace(P,X);
    Drive.Turn=FMath::Clamp(float(FMath::Atan2(Forward.Y,Forward.X)*3.45-S.Omega.Z*.24),-.70f,.70f);
    Drive.Gas=FMath::Clamp((Target-S.Speed)*.48f,0.f,1.f);
    Drive.Brake=FMath::Clamp((S.Speed-Target)*.54f,0.f,1.f);
    if(P.Phase==FStint::Working) {
        Drive.Brake=1;Drive.Handbrake=true;
        P.Work+=Dt;
        P.Service=FMath::Clamp(P.Work/FMath::Max(.01f,P.Duration),.001f,.998f);
        if(P.Work>=P.Duration&&(!Online||Hosting)) {
            P.Service=1;P.Phase=FStint::Leaving;P.Release=Elapsed;++P.Stops;
            S.Tyres.Fit(P.Set);S.Repair();S.Boost=1;S.Gear=1;S.ReverseTime=0;
            if(&R==&Me()){Tone(1220,.17f);Notify(TEXT("CLEAR    /    REJOINING"),1.4f);}
            if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_PIT service seat=%d lap=%d number=%d t=%.2f work=%.2f set=%d temp=%.1f life=%.2f"),P.Slot,R.Lap,P.Stops,Elapsed,P.Work,S.Tyres.Compound,S.Tyres.Average(),S.Tyres.Life());
        }
    }
    R.Input=Drive;
}
void FSession::PitGuide(FRacer& R,float Dt) {
    auto& P=R.Stint;
    auto& S=R.S;
    const FVector Offset=Branch(Route);
    const FVector Bay=Circuit::Box(P.Slot)+Offset;
    const bool Arrive=P.Phase==FStint::Entering&&S.Pos.X>=Bay.X-.072;
    const bool Authority=!Online||Hosting;
    if(Arrive&&Authority) {
        P.Phase=FStint::Working;P.Work=0;P.Service=.001f;
        P.Duration=3.15f+4.1f*S.Damage;
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_PIT box seat=%d t=%.2f error=%.3f speed=%.2f"),P.Slot,Elapsed,FVector::Dist2D(S.Pos,Bay),S.Speed);
    }
    if(P.Phase==FStint::Working||Arrive) {
        S.Pos.X=Bay.X;S.Pos.Y=Bay.Y;
        S.Vel.X=S.Vel.Y=0;S.Omega=FVector::ZeroVector;
        S.Rot=FQuat::Identity;S.Speed=S.Steer=S.Slip=0;S.ReverseTime=0;
        for(auto& Wheel:S.Wheels)Wheel.Speed=0;
    } else {
        // Use the simulated suspension and engine, with bounded heading and
        // pace corrections on the same path for low-grip and wet compounds.
        const double X=S.Pos.X-Offset.X;
        const double Station=Bay.X-Offset.X;
        const double Goal=Lane(X,Station)+Offset.Y;
        const double Slope=(Lane(X+.7,Station)-Lane(X-.7,Station))/1.4;
        const double Correction=FMath::Clamp((Goal-S.Pos.Y)*.09,-.14,.14);
        const FQuat Aim=FVector(1.,Slope+Correction,0).ToOrientationQuat();
        const float Target=Pace(P,X);
        const float Error=Target-S.Speed;
        const float Change=FMath::Clamp(Error,-Dt*11.f,Dt*2.65f);
        float Speed=FMath::Max(0.f,S.Speed+Change);
        if(X>=4158.&&X<4452.) {
            Speed=FMath::Min(Speed,float(Circuit::SpeedLimit));
            P.LimitPeak=FMath::Max(P.LimitPeak,Speed);
        }
        S.Rot=FQuat::Slerp(S.Rot,Aim,FMath::Min(1.f,Dt*8.f));
        const FVector V=FMath::Lerp(S.Vel.GetSafeNormal2D(.0001,S.Rot.GetForwardVector()),Aim.GetForwardVector(),FMath::Min(1.f,Dt*12.f)).GetSafeNormal2D()*Speed;
        S.Vel.X=V.X;S.Vel.Y=V.Y;
        S.Pos.Y+=FMath::Clamp((Goal-S.Pos.Y)*Dt*4.,-3.*Dt,3.*Dt);
        S.Speed=Speed;
        if(P.Phase==FStint::Leaving&&Elapsed-P.Release>1.5f)P.Service=0;
    }
    if(!Authority)return;
    float Travelled=Route.Length-float(Circuit::StripeX+Offset.X-S.Pos.X);
    R.Distance=(R.Lap-1)*Route.Length+Travelled;
    while(R.Next<Route.Gates.Num()-1&&Route.Gates[R.Next].Distance<=Travelled)++R.Next;
    R.Guide=Travelled;
    if(S.Pos.X>=Circuit::ExitX+Offset.X+14.) {
        P.Phase=FStint::Track;P.Service=0;P.Request=0;P.Set=FStint::Auto;
        R.AI=FPilotState();R.Input={};R.Grace=1.4f;
        if(&R==&Me()){Tone(890,.16f);Notify(TEXT("EXIT    /    YOUR CONTROL"),1.85f);}
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_PIT exit seat=%d elapsed=%.2f laneMax=%.2f next=%d"),P.Slot,Elapsed-P.EntryTime,P.LimitPeak*3.6f,R.Next);
    }
}
void FSession::PitCrew(){
    if(!InStint()||Racers.IsEmpty()){Island.ShowPits(-1,0,0);return;}
    const auto& R=Racers[ViewSeat()];
    const auto& P=R.Stint;
    const float Approach=P.InLane()?1.f:P.Request?FMath::Clamp((R.Distance-R.Lap*Route.Length+1670.f)/650.f,0.f,1.f):0.f;
    Island.ShowPits(Approach>0?P.Slot:-1,Approach,P.Service,&R.V,&R.S);
}
}
