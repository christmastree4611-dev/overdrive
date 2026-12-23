#include "Session.h"
#include "DriveContact.h"
#include "Combat.h"
#include "OverdriveGame.h"
#if !defined(OD_SIM_HARNESS)
#include "Arena.h"
#include "DriveTow.h"
#include "Airshow.h"
#include "Island.h"
#include "DriveLaunch.h"
#endif
namespace OD {
float FSession::Score(const FRacer& R) const {
#if !defined(OD_SIM_HARNESS)
    if(HotLap())return R.BestLap;
    if(Arena)return Arena->Score(R);
#endif
    if(PointsMode(Route.Mode))return FMath::Max(0.f,R.Award-50.f*R.Penalty);
    if(Route.Mode==EMode::Speed) {
#if !defined(OD_SIM_HARNESS)
        if(SectorRace()||Online)return R.Award;
#endif
        return R.Pitch*3.6f;
    }
    return R.Time;
}
int32 FSession::CrewPoints(int Side) const {
    auto Team=[&](int I){return Racers[I].Team;};
    int Wins=0;
    for(int I=0;I<Racers.Num();++I)if(Team(I)==Side&&!Racers[I].Out) {
        auto& A=Racers[I];
        for(int J=0;J<Racers.Num();++J)if(Team(J)!=Side) {
            auto& B=Racers[J];
            if(B.Out || (A.Done?(!B.Done || A.Time<B.Time):A.Distance>B.Distance)) ++Wins;
        }
    }
    return Wins;
}
int32 FSession::Rank() const {
#if !defined(OD_SIM_HARNESS)
    if(Count>0&&!Qualifying&&!RaceSlots.IsEmpty())return GridSlot(0)+1;
    if(Hunt.Active)return Finished?(Hunt.Won(0)?1:2):(!Hunt.Target?1:2);
    if(Relay.Active)return Relay.Place(*this,Me().Team);
    if(Arena)return Arena->PlaceOf(*this,Me());
#endif
    int32 N=1;
    for(int I=1;I<Racers.Num();++I) {
        const FRacer& R=Racers[I];
        if(PointsMode(Route.Mode)) {
            if(Me().Out!=R.Out){N+=Me().Out;continue;}
            if(Score(R)!=Score(Me())){N+=Score(R)>Score(Me());continue;}
        }
        if(!R.Out && (R.Done?(!Me().Done||R.Time<Me().Time):R.Distance>Me().Distance)) ++N;
    }
    return N;
}
void FSession::WrapUp() {
    Finished=true;
    Me().Place=Rank();
    float Result=Score(Me());
    bool Larger=PointsMode(Route.Mode)||Route.Mode==EMode::Speed;
    NewBest=!Me().Out && Result>0 && (PB==0 || (Larger?Result>PB:Result<PB));
#if !defined(OD_SIM_HARNESS)
    if(Qualifying){SetRaceOrder();NewBest=false;}
    if(Practice()||Arena||(Hunt.Active&&!Hunt.Won(0))||GapWon())NewBest=false;
#endif
    if(NewBest && !Bench) {
#if defined(OD_SIM_HARNESS)
        Records.Add(Route.Title+TEXT("_")+FString::FromInt(TotalLaps),Result);
#else
        Records.Add(ResultKey(),Result);
#endif
        WriteProfile();
    }
#if !defined(OD_SIM_HARNESS)
    if(!Qualifying&&!HotLap())Career.Finish(*this);
#endif
    RecordEnd();
    if(Route.Mode!=EMode::Survival||!Me().Out)Tone(Me().Out?125:822,.4);
#if !defined(OD_SIM_HARNESS)
    if(!Qualifying&&BeginFinishCamera())return;
#endif
    Menu(EScreen::Results);
}
void FSession::Progress(FRacer& R,const FVector& Before,float Dt) {
    if(R.Done||R.Out) return;
    auto& S=R.S;
    bool User=&R==&Me();
#if !defined(OD_SIM_HARNESS)
    if(BowlRace())return;
    if(QuarryRace()){QuarryStep(Dt);return;}
    if(FieldTask()){FieldStep(Dt);return;}
    if(Relay.Active)User=R.Team==Me().Team;
    if(Hunt.Active && &R!=&Racers[Hunt.Target])return;
#endif
    const auto& Course=CourseFor(R);
    const auto& A=Course.Gates[R.Next-1];
    const auto& G=Course.Gates[R.Next];
    FVector Dir=G.P-A.P;
    double Along=FMath::Clamp(((S.Pos-A.P)|Dir)/FMath::Max(1.,Dir.SizeSquared()),0.,1.);
    double D=(S.Pos-G.P).Size();
    R.Distance=(R.Lap-1)*Route.Length+FMath::Lerp(A.Distance,G.Distance,float(Along))*(Route.Length/Course.Length);
#if !defined(OD_SIM_HARNESS)
    if(DriftRace())R.Drift.Step(*this,R,Dt);
    else
#endif
    if(
#if !defined(OD_SIM_HARNESS)
        !GapRace()&&!Route.Cycling()&&
#endif
        Route.Tag!=TEXT("landing")&&Route.Tag!=TEXT("harvest")&&Route.Tag!=TEXT("pads")&&Route.Mode!=EMode::Speed&&Route.Mode!=EMode::Freestyle&&!G.HasBank()&&S.Grounded && FMath::Abs(S.Slip)>8 && S.Speed>8) {
        R.Slide=FMath::Min(4.f,R.Slide+Dt);
        R.Award+=FMath::Min(1.f,FMath::Abs(S.Slip)/36.f)*S.Speed*(2+R.Slide)*Dt;
    } else R.Slide=FMath::Max(0.f,R.Slide-3*Dt);
#if !defined(OD_SIM_HARNESS)
    if(FuseRace()&&FuseStep(R,Dt))return;
#endif
    if(S.Speed>R.Pitch) R.Pitch=S.Speed;
#if !defined(OD_SIM_HARNESS)
    if(Route.Mode==EMode::Speed&&!SectorRace())R.Award=R.Pitch*3.6f;
#endif
    // Segment/sphere sweep catches thin checkpoints even at supersonic speeds.
#if defined(OD_SIM_HARNESS)
    double Radius=G.Radius;
#else
    double Radius=GateRadius(G);
#endif
    double Sq=FMath::PointDistToSegmentSquared(G.P,Before,S.Pos);
    bool Hit=Sq<Radius*Radius;
    if(!Hit && (G.P-Before|Dir)>=0 && (G.P-S.Pos|Dir)<0 && D<Radius*1.26) Hit=true;
    float Crossing=Elapsed;
#if !defined(OD_SIM_HARNESS)
    // Use the actual finish plane for lap and race timing. Sweeping between
    // physics steps gives sub-frame splits, even for a jet or a drag car.
    if((G.HasBank()||Route.Tag==TEXT("pedals")||(Course.Returns&&R.Next%Course.LegSize()==0)||R.Next==Course.Gates.Num()-1)&&Dir.SizeSquared()>25.) {
        FVector Normal=G.Q.GetForwardVector();
        if((Normal|Dir.GetSafeNormal())<.38)Normal=Dir.GetSafeNormal();
        const double From=(G.P-Before)|Normal,ToLine=(G.P-S.Pos)|Normal;
        const double Step=From-ToLine;
        const double U=FMath::Abs(Step)>1.e-9?From/Step:-1.;
        const double Range=U>=0.&&U<=1.?FVector::Dist(FMath::Lerp(Before,S.Pos,U),G.P)/Radius:2.;
        Hit=(G.HasBank()||Route.Tag==TEXT("pedals"))?(Step>0.&&Range<=1.):Range<1.18;
        if(Hit)Crossing-=Dt*float(1.-U);
        if(Hit&&Route.Tag==TEXT("pedals")&&R.Next<Course.Gates.Num()-1)CycleGate(R,G);
        if(Hit&&G.HasBank()) {
            const float Miss=FMath::Abs(Airshow::Error(S,G));
            const float BankCost=Miss<=Airshow::Tolerance?0.f:Miss<=38.f?1.f:2.f;
            const float Cost=BankCost+(Range>Airshow::Centre?1.f:0.f);
            R.Penalty+=Cost;
            if(Cost==0)R.Award+=1.f;
            if(User) {
                FString Feedback=BankCost?TEXT("BANK ANGLE"):Range>Airshow::Centre?TEXT("OFF CENTRE"):TEXT("PERFECT GATE");
                if(Cost>0)Feedback+=FString::Printf(TEXT("    +%.0f s"),Cost);
                Notify(Feedback,1.32f);
                if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_AIRSHOW gate=%d target=%.0f actual=%.1f range=%.2f cost=%.0f total=%.0f t=%.2f"),R.Next,G.BankTarget,Airshow::Bank(S,G),Range,Cost,R.Penalty,Crossing);
            }
        }
    }
    if(G.Touchdown) {
        Hit=PadArrived(R,Dt);
        Crossing=Elapsed;
    }
    if(Hit&&Course.Tag==TEXT("decks")) {
        // Reject gates through the floor or going the opposite way.
        Hit=FMath::Abs(S.Pos.Z-G.P.Z)<3.15&&(S.Vel|Dir)>0.;
    }
#endif
    if(Hit) {
#if !defined(OD_SIM_HARNESS)
        if(DriftRace())R.Drift.Gate(*this,R,R.Next==Course.Gates.Num()-1&&(R.Lap>=TotalLaps||!Route.Closed));
        if(InStint()&&R.Next==Course.Gates.Num()-1){
            if(R.Lap>=TotalLaps)R.Penalty+=45.f*FMath::Max(0,StopsNeeded()-int(R.Stint.Stops));
            if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_STINT seat=%d lap=%d time=%.2f stops=%d temp=%.1f life=%.2f penalty=%.1f water=%.2f sky=%.2f"),R.Stint.Slot,R.Lap,Crossing-R.LapStart,R.Stint.Stops,S.Tyres.Average(),S.Tyres.Life(),R.Penalty,Rules.Wet,Climate.Hour);
        }
        if(SectorRace()&&R.Next==Course.Gates.Num()-1&&R.Award<=0.f) {
            Respawn(R);
            if(User)Notify(TEXT("No reading    /    Stay on the highway between the boards"));
            return;
        }
        if(LandingRace()&&R.Next==Course.Gates.Num()-1&&R.Award==0.f) {
            R.Penalty+=40.f;
            if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_JUMP missed landing +40.0s"));
        }
#endif
        FString To=G.Change;
        ++R.Next;
        R.LastGate=Elapsed;
        if(User) {
            Split=Crossing+R.Penalty;
            Tone(!To.IsEmpty()?1030:680,.105);
            if(Bench&&Test!=TEXT("gridcheck")) UE_LOG(LogTemp,Display,TEXT("OD_GATE n=%d t=%.2f v=%.2f pos=%s"),R.Next-1,Elapsed,S.Speed,*S.Pos.ToCompactString());
        }
#if !defined(OD_SIM_HARNESS)
        if(Relay.Active&&G.Change==TEXT("baton")) {Relay.Pass(*this,R);return;}
#endif
        if(R.Next>=Course.Gates.Num()) {
            R.PrevLap=Crossing-R.LapStart;
#if !defined(OD_SIM_HARNESS)
            if(User&&Splits)LapPass(R,R.Next-1,Crossing);
            else
#endif
            if(!R.BestLap || R.PrevLap<R.BestLap)R.BestLap=R.PrevLap;
            R.LapStart=Crossing;
            if(R.Lap>=TotalLaps || !Route.Closed) {
                R.Done=true;R.Time=Crossing+R.Penalty;R.Distance=Route.Length*TotalLaps;
#if !defined(OD_SIM_HARNESS)
                if(StyleRace()){if(!FreestyleEnd)FreestyleEnd=Crossing+20.f;return;}
                if(Hunt.Active){Hunt.Finish(*this,false);return;}
                if(Relay.Active){Relay.Finish(*this,R);return;}
                if(User&&FinalTiming()){RecordStep(true);return;}
#endif
                if(User) WrapUp();
                return;
            }
            R.Next=1; ++R.Lap;
            if(User) Notify(FString::Printf(TEXT("LAP %d    /    LAST   %.2f s"),R.Lap,R.PrevLap));
            if(Route.Mode==EMode::Knockout) {
                int32 Remaining=0;FRacer* Last=nullptr;
                for(auto& Other:Racers) if(!Other.Out) {
                    if(Other.Lap>=R.Lap) ++Remaining;
                    if(!Last||Other.Distance<Last->Distance) Last=&Other;
                }
                if(Remaining==1 && Last && Last!=&R) {
                    Last->Out=true;Last->Time=Elapsed;
                    if(Last==&Me()) WrapUp();
                    else Notify(Last->Name+TEXT("   /   ELIMINATED"));
                }
            }
        }
#if !defined(OD_SIM_HARNESS)
        if(Course.TransferAt(R.Next-1)) {
            // Crossing the portal consumes its paired exit marker too.
            const auto& Start=Course.Gates[R.Next++];
            const float Boost=S.Boost;
            if(!To.IsEmpty())Change(R,To);
            const auto& V=R.V;
            const auto Heading=(NextGate(R).P-Start.P).GetSafeNormal();
            const bool Flying=V.Air()&&Start.P.Z>20;
            const float Speed=Flying?FMath::Max(22.f,V.TopSpeed*.60f):FMath::Min(23.f,V.TopSpeed*.42f);
            S=FState();
            S.Rot=Heading.ToOrientationQuat();
            S.Pos=Start.P+S.Rot.GetRightVector()*R.Lane+FVector::UpVector*(V.Sea()?.53:.18);
            S.Vel=Heading*Speed;S.Speed=Speed;S.Boost=FMath::Max(.57f,Boost);
            R.Guide=Start.Distance;R.Distance=Start.Distance;R.Blocked=0;R.Grace=1.6f;R.AI=FPilotState();
            if(User) {
                const int Part=Course.Stage(R.Next);
                Flash=.85f;WrongWay=0;Cut=true;
                Notify(FString::Printf(TEXT("STAGE %d   /   %s"),Part+1,*Course.StageNames[Part].ToUpper()),2.3f);
                if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_STAGE scene=%d t=%.2f car=%s"),Part+1,Elapsed,*V.Id);
            }
            return;
        }
#endif
        const bool Reverse=Course.Tag==TEXT("rebound")&&((NextGate(R).P-G.P).GetSafeNormal()|Dir.GetSafeNormal())<-.93;
        const float EntrySpeed=S.Speed;
        if(!To.IsEmpty()) Change(R,To);
        if(Reverse) {
            // At a turnaround keep the driver's physical side of the road.
            // Reversing all lanes together prevents an instant car swap pile-up.
            const FVector Exit=(NextGate(R).P-G.P).GetSafeNormal();
            const FVector Side=(FVector::UpVector^Exit).GetSafeNormal();
            const float Lane=float(FMath::Clamp((Before-G.P)|Side,-8.,8.));
            const float Momentum=FMath::Clamp(EntrySpeed*.88f,12.f,R.V.TopSpeed*1.03f);
            const float Remaining=S.Boost;
            const FState BeforeRebound=S;
            S=FState();S.Tyres=BeforeRebound.Tyres;
            S.Pos=G.P+Side*Lane+FVector::UpVector*.12;
            S.Rot=Exit.ToOrientationQuat();
            S.Vel=Exit*Momentum;S.Speed=Momentum;
            S.Boost=FMath::Max(.53f,Remaining);S.CopyDamage(BeforeRebound);
            R.Grace=.55f;R.AI=FPilotState();R.Lane=-R.Lane;
#if !defined(OD_SIM_HARNESS)
            if(!Headless)BurstAt(S.Pos+FVector::UpVector,Exit,FColor(246,61,151),38,12);
            if(User) {
                Notify((Course.Returns?FString::Printf(TEXT("LEG %d / %d    |    "),Course.Leg(R.Next),Course.Legs()):FString(TEXT("REBOUND    /    ")))+R.V.Name.ToUpper());
                Tone(1100,.2f);Flash=.94f;Cut=true;WrongWay=0;
                if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_REBOUND gate=%d model=%s before=%.1f after=%.1f t=%.2f"),R.Next-1,*R.V.Id,EntrySpeed,S.Speed,Elapsed);
            }
#endif
        }
        if(!G.Launch.IsNearlyZero())Launch(R,G);
    }
    if(Route.StuntRoad() && R.Grace<=0 && !R.Done) {
        double Off=FMath::PointDistToSegment(S.Pos,A.P,G.P);
        if(S.JumpTime<=0&&Off>FMath::Max(42.f,G.Radius*2.3f) && S.AirTime>.75) Respawn(R);
    }
}

void FSession::Contacts(float Dt) {
#if !defined(OD_SIM_HARNESS)
    if(BowlRace()||(!Opt.Collide&&!Arena&&!Hunt.Active))return;
#else
    if(!Opt.Collide)return;
#endif
    for(int I=0;I<Racers.Num();++I) {
        auto& A=Racers[I];
#if !defined(OD_SIM_HARNESS)
        if(!Relay.Racing(I))continue;
#endif
        if(A.Grace>0 || A.Out||A.Done) continue;
        for(int J=I+1;J<Racers.Num();++J) {
            auto& B=Racers[J];
#if !defined(OD_SIM_HARNESS)
            if(!Relay.Racing(J))continue;
#endif
            if(B.Grace>0||B.Out||B.Done)continue;
            FVehicleContact Contact;
            if(!ResolveContact(A.S,A.V,B.S,B.V,Dt,Contact))continue;
            const double Hit=Contact.Hit,Ratio=Contact.Ratio;
#if !defined(OD_SIM_HARNESS)
            if(Arena)Arena->Bump(*this,A,B,Contact.Normal,Hit,Ratio);
            if(DriftRace()&&Hit>8.5){A.Drift.Bank(A,true);B.Drift.Bank(B,true);}
            if(!Headless&&Hit>7.&&FVector::DistSquared(Contact.PointA,CamPos)<110.*110.&&A.Impact<=0&&B.Impact<=0) {
                const auto Scrape=(Contact.PointA+Contact.PointB)*.5;
                const FVector Throw=FVector::UpVector+((A.S.Vel+B.S.Vel)*.5).GetSafeNormal()*.68;
                BurstAt(Scrape,Throw.GetSafeNormal(),FColor(255,183,62),FMath::Clamp(int(Hit*.6),4,24),FMath::Clamp(float(Hit*.32),2.f,14.f));
                A.Impact=B.Impact=.13f;
            }
#endif
            if(I==0) Shake=FMath::Max(Shake,float(FMath::Min(1.,Hit*.026)));
            if(Opt.Damage) {
                const float DamageA=A.S.Damage,DamageB=B.S.Damage;
                const auto TouchA=A.S.Rot.UnrotateVector(Contact.PointA-A.S.Pos);
                const auto TouchB=B.S.Rot.UnrotateVector(Contact.PointB-B.S.Pos);
                A.S.Impact(A.V,TouchA,float(Hit*Ratio*.008));
                B.S.Impact(B.V,TouchB,float(Hit*(1-Ratio)*.008));
#if !defined(OD_SIM_HARNESS)
                if(!Headless) {
                    A.Art.Impact(TouchA,A.S.Damage-DamageA);
                    B.Art.Impact(TouchB,B.S.Damage-DamageB);
                }
#endif
            }
        }
    }
}
void FSession::SimStep(float Dt) {
    SimTime+=Dt;
#if !defined(OD_SIM_HARNESS)
    // Qualifying is a set of simultaneous solo laps. AI drivers use the
    // same fixed-step solver without drafting, catching up or making contact.
    TGuardValue<bool> SaveContact(Opt.Collide,Opt.Collide&&!Qualifying);
    TGuardValue<bool> SaveDraft(Opt.Draft,Opt.Draft&&!Qualifying);
    TGuardValue<bool> SaveCatchup(Opt.Catchup,Opt.Catchup&&!Qualifying);
    Island.Advance(Dt);
#endif
    if(Count>0) {
        int Old=FMath::CeilToInt(Count);
#if !defined(OD_SIM_HARNESS)
        if(Rolling())RunIn(FMath::Max(0.f,Count-Dt));
        else for(int I=0;I<Racers.Num();++I){
            auto& R=Racers[I];
            if((I>0&&R.NetSlot<0)||R.Remote||!Relay.Racing(I)||R.Done||R.Out)continue;
            GridLaunch::Stage(R.S,R.V,R.Input,Count,Dt);
            if(Count<=Dt&&Bench&&R.S.LaunchTime>0)
                UE_LOG(LogTemp,Display,TEXT("OD_LAUNCH seat=%d slot=%d rpm=%.0f charge=%.3f sweet=%.3f ready=%d"),I,R.NetSlot,R.S.Rpm,R.S.LaunchCharge,GridLaunch::Sweet(R.V),GridLaunch::Ready(R.S,R.V));
        }
#endif
        Count-=Dt;
#if !defined(OD_SIM_HARNESS)
        if(Count<=0&&HotLap())RecordStep(true);
#endif
        if(FMath::CeilToInt(Count)!=Old) { Tone(Count>0?435:875,Count>0?.11:.32); if(Count<=0) Go=.7; }
        return;
    }
    bool Circuit=Race;
#if !defined(OD_SIM_HARNESS)
    if((Arena||Hunt.Active||StyleRace())&&Finished)return;
    if(Arena||BowlRace())Circuit=false;
    Climate.Advance(Dt,SkyCycle(),Forecast(),NightShift()?0:Opt.Weather);
    Rules.Wet=Climate.Water;
#endif
    if(Race) {
#if !defined(OD_SIM_HARNESS)
        if(!Online||Hosting)Elapsed=float(Stopwatch+=double(Dt));
        else Elapsed+=Dt;
#else
        Elapsed+=Dt;
#endif
        Track.Advance(Elapsed,Dt);
    }
    Rules.Time=SimTime;
    Rules.Gravity=Opt.Gravity==0?.61f:Opt.Gravity==2?1.35f:1;
    Rules.Assist=Opt.Assist==0?.25f:Opt.Assist==2?1.4f:1;
    Rules.TC=Opt.TC;Rules.ABS=Opt.ABS;Rules.Damage=Opt.Damage;
    Rules.Boost=Opt.Boost==0?.5f:Opt.Boost==2?1.65f:1;
#if !defined(OD_SIM_HARNESS)
    if(!Online||Hosting)UpdateTethers(*this,Dt);
    if(!BowlRace())DraftStep(Dt);
#endif
    for(int I=0;I<Racers.Num();++I) {
        auto& R=Racers[I]; auto& S=R.S;
#if !defined(OD_SIM_HARNESS)
        if(!Relay.Racing(I)||(Relay.Active&&R.LastGate==Elapsed))continue;
        if(R.Done&&!Arena&&!Hunt.Active&&!R.Remote&&!Headless&&(I||!FinalTiming())&&Elapsed-R.LastGate<1.6f)Coast(R,Dt);
#endif
        if(R.Done||R.Out||R.Remote)continue;
#if !defined(OD_SIM_HARNESS)
        if(Arena) {
            if(Arena->Pause>0)continue;
            if((I&&R.NetSlot<0)||(!I&&(Test==TEXT("auto")||Test==TEXT("gridcheck")||Test==TEXT("pairarena")))) Arena->Drive(*this,I,Dt);
        }
#endif
        bool Automatic=(I&&R.NetSlot<0)||(!I&&(Test==TEXT("auto")||Test==TEXT("practice")));
#if !defined(OD_SIM_HARNESS)
        if(!I&&(InStint()||Route.Cycling()||Rolling())&&Test==TEXT("film"))Automatic=true;
        if(!I&&(((Test==TEXT("pairpace")||Test==TEXT("pairlong")||Test==TEXT("pairpit")||Test==TEXT("pairhunt")||Test==TEXT("pairgap"))&&Hosting)||Test==TEXT("paircup")||Test==TEXT("drift")||Test==TEXT("pairdrift")))Automatic=true;
        if(Relay.Active) {
            if(!Online)Automatic=R.Team!=Me().Team||Test==TEXT("auto");
            else Automatic=R.NetSlot<0;
        }
#endif
        if(Circuit&&Automatic) {
            // The precision descent controller owns touchdown until settled.
            // A slow final flare can legitimately take longer than a flying lap gate.
            if(!NextGate(R).Touchdown)Pilot(R,I,Dt);
            if(I>0&&Route.Mode==EMode::Pursuit&&R.Grace<=0) {
                // One interceptor commits to the bumper while the rest cover
                // the escape lanes. Leave braking and corner entry to Pilot.
                const auto& Runner=Me().S;
                const FVector Lead=Runner.Pos-S.Pos;
                const FVector Road=(NextGate(R).P-Route.Gates[R.Next-1].P).GetSafeNormal2D();
                const FVector Side=FVector::UpVector^Road;
                const double Along=Lead|Road,Line=Lead|Side;
                const double ToBend=(NextGate(R).P-S.Pos)|Road;
                if(Along>0&&Along<77&&FMath::Abs(Line)<9&&FMath::Abs(Lead.Z)<2&&
                    (S.Rot.GetForwardVector()|Road)>.94&&ToBend>FMath::Max(24.,S.Speed*.82)&&R.Input.Brake<.10f) {
                    const double D2=Lead.SizeSquared2D();
                    int Ahead=0;
                    for(int J=1;J<Racers.Num();++J)if(J!=I&&!Racers[J].Out&&!Racers[J].Done) {
                        const FVector Rel=Runner.Pos-Racers[J].S.Pos;
                        if((Rel|Road)>0&&Rel.SizeSquared2D()<D2)++Ahead;
                    }
                    if(Ahead<3) {
                        const double RunnerLane=FMath::Clamp((Runner.Pos-NextGate(R).P)|Side,-3.,3.);
                        const double SideGoal=FMath::Clamp(RunnerLane+(Ahead?(I&1?3.8:-3.8):0.),-5.6,5.6);
                        const double Lane=(S.Pos-NextGate(R).P)|Side;
                        const double Horizon=FMath::Clamp(Along+Runner.Speed*.17,17.,42.);
                        const FVector Aim=S.Rot.UnrotateVector(Road*Horizon+Side*(SideGoal-Lane));
                        R.Input.Turn=FMath::Clamp(float(FMath::Atan2(Aim.Y,Aim.X)*3.9-S.Omega.Z*.22),-.54f,.54f);
                        R.Input.Boost=!Ahead&&Along>20.&&S.Speed<Runner.Speed+9.;
                        if(!Ahead||Along>16)R.Input.Gas=1.f;
                    }
                }
            }
        }
        R.Grace=FMath::Max(0.f,R.Grace-Dt);
        R.Impact=FMath::Max(0.f,R.Impact-Dt);
#if !defined(OD_SIM_HARNESS)
#if !UE_BUILD_SHIPPING
        if(Test==TEXT("towair")&&I==1){R.Input={};R.Input.Gas=1;}
        if(FieldRace()&&(Test==TEXT("field")||Test==TEXT("film")))FieldControls(R);
        if(QuarryRace()&&(Test==TEXT("quarry")||Test==TEXT("film"))) {
            R.Input={};
            const double D=FVector::Dist2D(S.Pos,FQuarry::Start());
            if(QuarryFull()&&Island.QuarryScore()==OreTarget()&&D<4.+S.Speed*S.Speed*.085)
                R.Input.Brake=1;
            else R.Input.Gas=1;
        }
#endif
        if(DriftRace()&&(Automatic||(!I&&Test==TEXT("gridcheck"))))R.Drift.Pilot(*this,R,I,Dt);
        if((!Race||Route.Tag==TEXT("lift"))&&(!Online||Hosting)&&Island.TryBascule(S.Pos,S.Vel)) {
            Notify(TEXT("BRIDGE LIFT   /   HOLD THE STRIPED LANE"),3.2f);
            Tone(845,.21f);
            if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_BASCULE start t=%.2f speed=%.1f"),Elapsed,S.Speed);
        }
#endif
        const FVector Previous=S.Pos;
#if !defined(OD_SIM_HARNESS)
        if(R.Foot.Active) {
            if(TramLine<0)R.Foot.Step(*this,R,Dt);
            if(!I)TramStep(R.Foot,Dt);
            if(Gallery||Meet)GalleryContact(R.Foot.Pos,R.Foot.Vel,.31,1.81);
        }
#endif
        FControls Applied=R.Input;
#if !defined(OD_SIM_HARNESS)
        if(Hunt.Active)Hunt.Drive(*this,I,Applied,Automatic||(!I&&Test==TEXT("gridcheck")),Dt);
        const bool Guided=I?R.NetSlot>0&&R.RemoteGuide:AircraftGuide&&(!Bench||Test==TEXT("controls")||Test==TEXT("bank")||Test==TEXT("pairbank")||Test==TEXT("padassist"));
#else
        const bool Guided=!I&&AircraftGuide&&(!Bench||Test==TEXT("controls"));
#endif
        if(Race&&Guided&&R.V.Air()&&!S.Grounded&&CourseFor(R).Gates.IsValidIndex(R.Next)) {
            const FVector Aim=NextGate(R).P-S.Pos;
#if !defined(OD_SIM_HARNESS)
            if(NextGate(R).HasBank())Airshow::Assist(Applied,S,R.V,CourseFor(R),R.Next);
            else
#endif
            if(R.V.Kind==EKind::Heli && FMath::Abs(Applied.Lift)<.04)Applied.Lift=FMath::Clamp(float(Aim.Z*.025-S.Vel.Z*.06),-.8f,.8f);
            else if(FMath::Abs(Applied.Pitch)<.04&&R.V.Kind!=EKind::Heli) {
                float Err=FMath::Atan2(Aim.Z,FMath::Max(1.,Aim.Size2D()))-FMath::DegreesToRadians(S.Rot.Rotator().Pitch);
                Applied.Pitch=FMath::Clamp(Err*1.24f,-.52f,.52f);
            }
        }
#if !defined(OD_SIM_HARNESS)
        const bool AutoRide=Automatic||(!I&&Test==TEXT("gridcheck"));
        if(BowlRace())BowlControl(R,Applied,I,AutoRide,Dt);
        else if(Race&&Route.Tag==TEXT("pedals")&&AutoRide)RideLine(R,Applied,I);
        if(InStint())PitDrive(R,Applied,Automatic||(!I&&Test==TEXT("gridcheck")),Dt);
        if(PadRace()&&!R.Done&&Route.Gates.IsValidIndex(R.Next))
            PadApproach(R,Applied,Guided,Automatic||(!I&&Test==TEXT("gridcheck")));
        R.AppliedDrive=Applied;
        if(BowlRace()&&AutoRide)Rules.Assist=FMath::Max(Rules.Assist,1.f);
#endif
        Simulate(S,R.V,Applied,Rules,Dt,[this](auto& Origin,auto& Down,float Max){return Probe(Origin,Down,Max);});
        if(S.Pos.ContainsNaN() || S.Rot.ContainsNaN() || S.Vel.ContainsNaN() || S.Pos.Z< -85 || S.Pos.SizeSquared()>FMath::Square(24000.)) {
            if(Race)Respawn(R);else FreeDrive();
            continue;
        }
        double Hit=0;
        const FVector PreImpact=S.Vel;
        if(S.Pos.Z<270) {
            FVector Vel=S.Vel;
            const double Half=FMath::Clamp(R.V.Width*.49,.36,2.75);
            const double End=FMath::Clamp(R.V.Length*.5-Half,0.,2.8);
            for(int Sign : {1,-1}) {
                FVector Tip=R.S.Rot.GetForwardVector()*(End*Sign);
                FVector Point=S.Pos+Tip;
                if(Island.Resolve(Point,S.Vel,Half,R.V.Height)) S.Pos=Point-Tip;
#if !defined(OD_SIM_HARNESS)
                if((Gallery||Meet)&&!Race){GalleryContact(Point,S.Vel,Half,R.V.Height);S.Pos=Point-Tip;}
#endif
            }
            Hit=(Vel-S.Vel).Size();
        }
        Hit=FMath::Max(Hit,double(Track.Constrain(S,R.V.Width*.5f)));
#if !defined(OD_SIM_HARNESS)
        Hit=FMath::Max(Hit,double(FWindFarm::Contact(S,R.V,Rules.Time,Dt)));
#endif
        if(!Track.Obstacles.IsEmpty()) Hit=FMath::Max(Hit,double(Track.Impact(S,R.V)));
        if(S.Pos.X>1040&&S.Pos.X<2410) Hit=FMath::Max(Hit,double(Park.Constrain(S,R.V.Width*.5f)));
        if(Hit>3) {
#if !defined(OD_SIM_HARNESS)
            ReactToImpact(S,R.V,S.Vel-PreImpact);
            if(DriftRace()&&Hit>6.7&&(!Online||Hosting))R.Drift.Bank(R,true);
#endif
            if(!I) Shake=FMath::Max(Shake,float(FMath::Min(1.,Hit*.034)));
            if(Opt.Damage) {
                const float OldDamage=S.Damage;
                const FVector Local=S.Rot.UnrotateVector(PreImpact-S.Vel).GetSafeNormal();
                const FVector Touch(Local.X*R.V.Length*.5,Local.Y*R.V.Width*.5,R.V.Height*(.37+.25*Local.Z));
                S.Impact(R.V,Touch,float(.006*Hit*(1.+.8*FMath::Clamp((double(Hit)-20.)/30.,0.,1.))));
#if !defined(OD_SIM_HARNESS)
                if(!Headless)R.Art.Impact(Touch,S.Damage-OldDamage);
#endif
            }
        }
#if !defined(OD_SIM_HARNESS)
        if(InStint()&&R.Stint.InLane()){
            PitGuide(R,Dt);
            if(!I)WrongWay=0;
            continue;
        }
        if(!Arena&&(R.V.Kind==EKind::Car||R.V.Kind==EKind::Bike||(R.V.Kind==EKind::Amphibian&&!S.InWater))){
            const int Prior=R.Tricks.Score;
            R.Tricks.Step(S,Applied,Hit,Dt,R.V.Pedals());
            if(StyleRace()&&!DriftRace()&&R.Tricks.Score>Prior&&(!Online||Hosting)) {
                const int Gate=(R.Lap-1)*Route.Gates.Num()+R.Next;
                if(BowlRace()||Gate>R.LastJump) {
                    R.LastJump=Gate;R.Award+=R.Tricks.Score-Prior;
                    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_STYLE event=%d seat=%d gate=%d rotations=%d landing=%d points=%.0f"),Event,I,Gate,R.Tricks.Turns(),R.Tricks.Landing,R.Award);
                }
            }
        }
#endif
#if !defined(OD_SIM_HARNESS)
        if(!Race&&!I&&!Online){QuarryStep(Dt);FieldStep(Dt);}
        if(((!Race&&!I)||LandingRace())&&!R.Foot.Active&&!R.Done)JumpStep(R);
        if(((!Race&&!I)||SectorRace())&&!R.Done)SectorStep(R,Dt);
        if(Circuit&&!QuarryRace()&&!FieldTask()&&I==ViewSeat()&&CourseFor(R).Gates.IsValidIndex(R.Next)) {
            const FVector To=NextGate(R).P-S.Pos;
            const bool Wrong=S.Speed>5.5f && R.Grace<=0 && To.SizeSquared()>625. &&
                (To.GetSafeNormal()|S.Vel.GetSafeNormal())<-.58;
            WrongWay=FMath::Clamp(WrongWay+(Wrong?Dt:-Dt*4),0.f,2.f);
        }
#endif
        if(Circuit && (!Online||Hosting)) Progress(R,Previous,Dt);
        if(Finished&&!Online) break;
    }
    if((Race&&!Finished&&!Online)||(Online&&Hosting)) Contacts(Dt);
#if !defined(OD_SIM_HARNESS)
    if(Splits)LapTick();
    if(Tow)Tow->Step(*this,Dt);
    if(GapRace()&&(!Online||Hosting))GapStep(Dt);
    if(StyleRace()&&!Finished)FreestyleTick();
    if((!Online||Hosting)&&FinalTiming())ClassifyTime();
    if(Hunt.Active&&(!Online||Hosting))Hunt.Advance(*this,Dt);
    if(Arena)Arena->Advance(*this,Dt);
    if(!Online)TrafficContact(Dt);
    if(Combat&&Armed()&&(!Finished||Online))Combat->Step(*this,Dt);
#endif
}
}
