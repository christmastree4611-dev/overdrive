#include "Session.h"
#include "IslandSurvey.h"
#include "OverdriveGame.h"
#include "Engine/World.h"

namespace OD {
struct FTraffic {
    struct FCar {
        FRacer R;
        int Road=0,Sign=1,Segment=0;
        double Along=0,Speed=0,Cruise=0,Lane=0,Wreck=0,Age=0;
        bool Hidden=true,AtLights=false;
    };
    struct FSegment {int Road=0,Index=0;FVector A,B;double Length=0;};
    TArray<FCar> Cars;
    TArray<FSegment> Segments;
    TArray<int> Near;
    FRandomStream Rand{12389};
    FVector Scanned=FVector(0,0,-20000);
    bool Visible=false;
    bool Demonstrated=false;
    void FindLanes(const FIsland& Island,const FVector& P) {
        if(Segments.IsEmpty()) {
            for(int I=0;I<Island.Roads.Num();++I) {
                // Use city streets, not the duplicate race splines. Keep the narrow hairpins clear.
                const bool Bay=I==130||I==134||I==136||(I>=139&&I<=178&&I!=141);
                const bool London=I==179||I==180||I==183||(I>=184&&I<=333);
                const bool Mission=I>=334&&I<=557;
                if(I>=29&&I!=32&&I!=41&&!Bay&&!London&&!Mission)continue;
                const auto& Road=Island.Roads[I];
                for(int J=1;J<Road.Num();++J) {
                    auto A=Road[J-1],B=Road[J]; if(FVector::Dist(A,B)<1.)continue;
                    if((I==158&&A.Y< -200.)||(I==148&&A.X>=11600.))continue; // bridge approaches already included
                    if(I==3 && (FMath::Abs(A.X)>820 || FMath::Abs(B.X)>820))continue;
                    Segments.Add({I,J-1,A,B,FVector::Dist(A,B)});
                }
            }
        }
        if(FVector::DistSquared(P,Scanned)<50*50)return;
        Scanned=P;Near.Reset();
        for(int I=0;I<Segments.Num();++I) {
            auto& L=Segments[I];
            if(FMath::PointDistToSegmentSquared(P,L.A,L.B)<485*485)Near.Add(I);
        }
    }
    bool Spawn(FCar& A,const FVector& Player,const FVector& Facing,bool Initial) {
        if(!Near.Num())return false;
        for(int N=0;N<20;N++) {
            auto& Seg=Segments[Near[Rand.RandRange(0,Near.Num()-1)]];
            int Sign=Rand.RandRange(0,1)?1:-1;
            FVector Dir=(Seg.B-Seg.A).GetSafeNormal()*Sign;
            double U=Rand.FRandRange(.01,.99);
            double Lane=Rand.FRandRange(0,1)>.54?6.5:2.35;
            if(Seg.Road>=179&&Seg.Road<=333)Lane=-2.35;
            if(Seg.Road>=334)Lane=2.65;
            auto Pos=FMath::Lerp(Seg.A,Seg.B,U)+(FVector::UpVector^Dir)*Lane;
            double Distance=FVector::Dist(Player,Pos);
            if(Distance>(Initial?350:495)||Distance<(Initial?47:((Pos-Player|Facing)>0?245.:115.)))continue;
            if(Initial&&N<9 && ((Pos-Player)|Facing)<30)continue;
            bool Free=true;
            for(auto& Other:Cars) if(!Other.Hidden && FVector::DistSquared(Other.R.S.Pos,Pos)<24*24) {Free=false;break;}
            if(!Free)continue;
            A.Road=Seg.Road;A.Sign=Sign;A.Segment=Seg.Index;A.Along=U*Seg.Length;A.Lane=Lane;
            A.Speed=A.Cruise=Rand.FRandRange(12.4,18.7)*(Seg.Road==16||Seg.Road==41?1.85:Seg.Road==130||Seg.Road==134?1.48:1.);
            A.R.S=FState();A.R.S.Pos=Pos;A.R.S.Rot=Dir.ToOrientationQuat();A.R.S.Grounded=true;
            A.Wreck=0;A.Hidden=false;A.Age=0;A.AtLights=false;
            A.R.Actor->SetActorHiddenInGame(false);
            return true;
        }
        return false;
    }
};
void FSession::Traffic(float Dt) {
    if(Headless)return;
    int Target=(!Online && Opt.Traffic && (!Race || (!HotLap()&&!Qualifying&&EventTraffic&&Route.Group==EEvent::City)) && (Me().Foot.Active||!Me().V.Sea()) && PlayerPosition().Z<175)?(Opt.Traffic==1?15:28):0;
    if(!Target&&!CityTraffic)return;
    if(!CityTraffic) CityTraffic=MakeShared<FTraffic>();
    auto& T=*CityTraffic;
    if(!Target&&!T.Visible)return;
    T.Visible=Target!=0;
    FVector Player=PlayerPosition();
    if(Target)T.FindLanes(Island,Player);
    if(T.Cars.Num()<Target && T.Near.Num()) {
        auto& A=T.Cars.AddDefaulted_GetRef();
        static const TCHAR* Pool[]={TEXT("dart"),TEXT("mesa"),TEXT("orbit"),TEXT("ridge"),TEXT("nova"),TEXT("volt"),TEXT("hammer"),TEXT("rift"),TEXT("talon"),TEXT("oni")};
        static const FColor Colors[]={FColor(232,224,208),FColor(59,98,137),FColor(58,62,69),FColor(49,101,91),FColor(157,162,162),FColor(221,55,38),FColor(223,165,50)};
        A.R.V=Fleet[Id(Pool[T.Rand.RandRange(0,UE_ARRAY_COUNT(Pool)-1)])];
        A.R.Actor=Anchor();A.R.Actor->SetActorHiddenInGame(true);
        A.R.Art.BuildTraffic(A.R.Actor,A.R.V,Colors[T.Rand.RandRange(0,UE_ARRAY_COUNT(Colors)-1)]);
    }
    for(int I=0;I<T.Cars.Num();++I) {
        auto& A=T.Cars[I];auto& R=A.R;auto& S=R.S;
        if(I>=Target||FVector::DistSquared(Player,S.Pos)>560*560) {
            if(!A.Hidden)R.Actor->SetActorHiddenInGame(true);
            A.Hidden=true;
        }
        if(I>=Target)continue;
        if(A.Hidden && !T.Spawn(A,Player,Me().Foot.Active?FRotator(0,Me().Foot.Heading,0).Vector():Me().S.Rot.GetForwardVector(),Total<1.2f || !A.R.S.Initialized))continue;
        S.Initialized=true;
#if !UE_BUILD_SHIPPING
        if(Bench&&Test==TEXT("signals")&&!I&&!T.Demonstrated) {
            T.Demonstrated=true;
            A.Road=1;A.Segment=6;A.Along=125.;A.Sign=1;A.Lane=2.35;A.Speed=A.Cruise=15.;
            S.Pos=FVector(525,-397.65,4.05);S.Vel=FVector(15,0,0);S.Rot=FQuat::Identity;
        }
#endif
        if(A.Wreck>0) {
            S.Accel=0;
            A.Wreck-=Dt;
            if(A.Wreck<=0){A.Hidden=true;R.Actor->SetActorHiddenInGame(true);continue;}
            S.Pos+=S.Vel*Dt;S.Vel*=FMath::Exp(-1.48*Dt);
            S.Rot=(FQuat(FVector::UpVector,S.Omega.Z*Dt)*S.Rot).GetNormalized();S.Omega*=FMath::Exp(-1.8*Dt);
            Island.Resolve(S.Pos,S.Vel,R.V.Width*.5,R.V.Height);
        } else {
            const auto& Line=Island.Roads[A.Road];
            double Desired=A.Cruise;
            const float StreetClock=Race&&Route.Mode==EMode::Metro?Elapsed:SimTime;
            const double Stop=FIsland::StopDistance(S.Pos,S.Rot.GetForwardVector(),StreetClock);
            const double TargetGap=FMath::Max(.55+R.V.Length*.5,2.8);
            // A driver already committed at amber clears the junction instead
            // of trying to stop inside it. A stopped queue holds until green.
            if(Stop<78.&&(A.AtLights||Stop>A.Speed*A.Speed/17.5+TargetGap||A.Age<.04)) {
                const double Approach=FMath::Max(0.,Stop-TargetGap);
                if(A.Age<.04)A.Speed=FMath::Min(A.Speed,FMath::Sqrt(12.*Approach));
                Desired=FMath::Min(Desired,FMath::Min(1.87*Approach,FMath::Sqrt(12.*Approach)));
                if(Bench&&Test==TEXT("signals")&&!A.AtLights)UE_LOG(LogTemp,Display,TEXT("OD_SIGNAL approach=%f speed=%f"),Stop,A.Speed);
                A.AtLights=true;
            } else {
                if(Bench&&Test==TEXT("signals")&&A.AtLights)UE_LOG(LogTemp,Display,TEXT("OD_SIGNAL released t=%.2f speed=%.2f"),SimTime,A.Speed);
                A.AtLights=false;
            }
            auto Check=[&](const FVector& Q,const FVector& Velocity,bool Priority) {
                FVector D0=Q-S.Pos;
                if(D0.SizeSquared()>40*40)return;
                FVector D=S.Rot.UnrotateVector(D0);
                if(D.X>0 && D.X<30 && FMath::Abs(D.Y)<2.45 && FMath::Abs(D.Z)<2.5) {
                    double V=Velocity|S.Rot.GetForwardVector();
                    Desired=FMath::Min(Desired,FMath::Max(0.,V+(D.X-9)*.83));
                }
                if(Priority && D.X>3 && FMath::Abs(D.Z)<3 && (D0+(Velocity-S.Vel)*.9).SizeSquared()<10*10)
                    Desired=FMath::Min(Desired,FMath::Max(0.,D.X-8));
            };
            for(int K=0;K<T.Cars.Num();++K)if(K!=I && !T.Cars[K].Hidden) Check(T.Cars[K].R.S.Pos,T.Cars[K].R.S.Vel,I>K);
            for(auto& Competitor:Racers) {
                Check(Competitor.S.Pos,Competitor.S.Vel,true);
                if(Competitor.Foot.Active) Check(Competitor.Foot.Pos,Competitor.Foot.Vel,true);
            }
            const double PriorSpeed=A.Speed;
            A.Speed=FMath::FInterpConstantTo(A.Speed,Desired,double(Dt),A.Speed>Desired?9.:3.);
            S.Accel=Dt>.0001f?float((A.Speed-PriorSpeed)/Dt):0.f;
            if(!I&&Bench&&Test==TEXT("signals")&&TestFrame%120==0)UE_LOG(LogTemp,Display,TEXT("OD_STOP clock=%.2f v=%.2f x=%.2f behind=%.2f red=%d"),SimTime,A.Speed,S.Pos.X,Stop,A.AtLights);
            A.Along+=Dt*A.Speed*A.Sign;
            double Length=FVector::Dist(Line[A.Segment],Line[A.Segment+1]);
            if(A.Along<0 || A.Along>Length) {
                A.Segment+=A.Sign;
                if(A.Segment<0||A.Segment+1>=Line.Num()) {
                    if(Line.Last().Equals(Line[0],1.))A.Segment=A.Sign>0?0:Line.Num()-2;
                    else {A.Hidden=true;R.Actor->SetActorHiddenInGame(true);continue;}
                }
                auto NewL=FVector::Dist(Line[A.Segment],Line[A.Segment+1]);
                A.Along=A.Sign>0?A.Along-Length:NewL+A.Along;
                Length=NewL;
            }
            FVector Road=FMath::Lerp(Line[A.Segment],Line[A.Segment+1],A.Along/FMath::Max(.01,Length));
            FVector Tangent=(Line[A.Segment+1]-Line[A.Segment]).GetSafeNormal()*A.Sign;
            S.Rot=FQuat::Slerp(S.Rot,Tangent.ToOrientationQuat(),1-FMath::Exp(-10*Dt));
            S.Pos=Road+S.Rot.GetRightVector()*A.Lane+FVector::UpVector*.025;
            if(A.Road>=336)S.Pos.Z=Aurora::Survey::Level(S.Pos.X,S.Pos.Y)+.025;
            S.Speed=A.Speed;S.Vel=Tangent*A.Speed;
            for(auto& W:S.Wheels)W.Spin+=A.Speed*Dt/R.V.WheelRadius;
        }
        A.Age+=Dt;
        R.Actor->SetActorLocationAndRotation(S.Pos*100,S.Rot);
        if(FVector::DistSquared(S.Pos,Player)<175*175)R.Art.Update(S,Dt);
    }
}
void FSession::VisitTraffic(TFunctionRef<void(const FRacer&)> Visit) const {
    if (!CityTraffic || !CityTraffic->Visible) return;
    for (const auto& A : CityTraffic->Cars)
        if (!A.Hidden && A.Age>=.25) Visit(A.R);
}
void FSession::TrafficContact(float Dt) {
    if(!CityTraffic||!CityTraffic->Visible||(Race&&!Opt.Collide))return;
    for(auto& A:CityTraffic->Cars) {
        if(A.Hidden||A.Age<.25)continue;
        for(auto& R:Racers) {
            auto& S=R.S;auto& O=A.R.S;
            FVector D=O.Pos-S.Pos;
            if(D.SizeSquared()>12*12||FMath::Abs(D.Z)>1.85||R.Done||R.Out)continue;
            FVector X=S.Rot.GetForwardVector()*FMath::Max(.2f,(R.V.Length-R.V.Width)*.5f);
            FVector Y=O.Rot.GetForwardVector()*FMath::Max(.2f,(A.R.V.Length-A.R.V.Width)*.5f);
            FVector U,V;
            FMath::SegmentDistToSegmentSafe(S.Pos-X,S.Pos+X,O.Pos-Y,O.Pos+Y,U,V);
            FVector N=(V-U).GetSafeNormal2D();
            double Pen=(R.V.Width+A.R.V.Width)*.49-FVector::Dist2D(U,V);
            if(Pen<=0)continue;
            if(N.IsNearlyZero())N=S.Rot.GetRightVector();
            S.Pos-=N*(Pen*.33);O.Pos+=N*(Pen*.67);
            double Vn=(S.Vel-O.Vel)|N;
            if(Vn<=0)continue;
            double Share=A.R.V.Mass/(R.V.Mass+A.R.V.Mass);
            S.Vel-=N*(Vn*Share*.86);O.Vel+=N*(Vn*(1.2-Share*.86));
            ReactToImpact(S,R.V,-N*(Vn*Share*.86));
            O.Omega.Z=FMath::Clamp(((V-O.Pos)^N).Z*Vn*.13,-4.,4.);
            A.Wreck=5.5;
            if(&R==&Me())Shake=FMath::Min(1.,Vn*.035);
            if(Opt.Damage) {
                float Prev=S.Damage;
                const auto Point=S.Rot.UnrotateVector(U-S.Pos+N*(R.V.Width*.5)+FVector::UpVector*(R.V.Height*.36));
                S.Impact(R.V,Point,float(Vn*.004));
                if(!Headless)R.Art.Impact(Point,S.Damage-Prev);
            }
        }
    }
}
}
