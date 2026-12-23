#include "Session.h"
#include "OverdriveGame.h"
#include "DashShared.h"

namespace OD {
// With the bucket facing east, aim at the closest part of the wide grate.
// The last two metres at the edges are left clear to catch rolling stones.
static FVector Intake(const FVector& P) {
    FVector Aim=FQuarry::Goal();
    Aim.Y+=FMath::Clamp(P.Y-Aim.Y,-18.,18.);
    return Aim;
}

int32 FSession::BestRock() const {
    const auto& S=Me().S;
    const FVector Front=S.Rot.GetForwardVector().GetSafeNormal2D();
    int32 Pick=-1;
    double Price=DBL_MAX;
    for(int I=0;I<FQuarry::Count;++I)if(!Island.QuarryDelivered(I)) {
        const FVector P=Island.QuarryRock(I),To=P-S.Pos;
        const FVector Aim=(Intake(P)-P).GetSafeNormal2D();
        const double Cost=To.Size2D()+FMath::Max(0.,-(Aim|To))*.65-
            (Front|To.GetSafeNormal2D())*5.-2.*(Aim|To.GetSafeNormal2D());
        if(Cost<Price){Price=Cost;Pick=I;}
    }
    return Pick;
}
void FSession::QuarryReset(FState& S) const {
    int I=BestRock();
    if(I<0) {
        S.Pos=FQuarry::Goal();
        S.Rot=FQuat(FVector::UpVector,PI);
    } else {
        const auto P=Island.QuarryRock(I);
        const auto Dir=(Intake(P)-P).GetSafeNormal2D();
        S.Rot=Dir.ToOrientationQuat();
        S.Pos=P-Dir*9.;
        S.Pos.Z=FQuarry::Level;
    }
}

void FSession::QuarryStep(float Dt) {
    auto& R=Me();
    auto& S=R.S;
    if(!Race) {
        // Let any vehicle play with the load in single-player free drive.
        const double D=FVector::DistSquared(S.Pos,FQuarry::Center());
        if(!Island.QuarryActive()) {
            if(D>100.*100.||FMath::Abs(S.Pos.Z-FQuarry::Level)>8.)return;
            Island.ResetQuarry(1371,true);
        } else if(D>145.*145.) {
            Island.ResetQuarry(0,false);return;
        }
    }
    const int Was=Island.QuarryScore();
    Island.PushQuarry(R.V,S,Dt);
    const int Now=Island.QuarryScore(),Target=OreTarget();
    if(Was!=Now) {
        if(Race)Split=Elapsed;
#if !UE_BUILD_SHIPPING
        if(Race&&(Test==TEXT("quarry")||Test==TEXT("film"))&&(Now<Target||QuarryFull()))Respawn(R);
#endif
        Tone(Now<Target?635.f+Now*36.f:990.f,.18f);
        Notify(Now<Target?FString::Printf(TEXT("ORE DELIVERED    %d / %d"),Now,Target):
            QuarryFull()?TEXT("YARD CLEAR    /    PARK IN THE START BAY"):TEXT("YARD CLEAR"),1.45f);
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_QUARRY vehicle=%s count=%d/%d time=%.2f"),*R.V.Id,Now,Target,Elapsed);
    }
    if(!Race)return;
    R.Award=Now;
    R.Distance=Route.Length*FMath::Min(1.f,float(Now)/(Target+int(QuarryFull())));
    if(Now<Target)return;
    if(QuarryFull()&&(FVector::DistSquared(S.Pos,FQuarry::Start())>7.5*7.5||
       !S.Grounded||S.Speed>1.15f||S.Rot.GetUpVector().Z<.75))return;
    R.Distance=Route.Length;R.Next=Route.Gates.Num();R.Done=true;
    R.Time=Elapsed+R.Penalty;R.LastGate=Elapsed;
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_QUARRY finish time=%.2f parked=%d"),R.Time,QuarryFull());
    WrapUp();
}

void FSession::QuarryHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    const auto& R=Me();
    const FVector P=R.S.Pos;
    const int NumOre=Island.QuarryScore(),Target=OreTarget();
    const bool ReturnToBay=QuarryFull()&&NumOre>=Target;
    const int I=BestRock();
    const FVector Near=I>=0?Island.QuarryRock(I):FQuarry::Start();
    const FVector Goal=ReturnToBay?FQuarry::Start():Intake(Near);
    const float W=D.W,B=D.Ht,Mid=W*.5f;
    const bool AtBucket=I>=0&&FVector::Dist2D(Near,P)<R.V.Length*.52f+2.6f;
    const auto Colour=ReturnToBay?Mint:Lemon;
    auto Mark=[&](FVector At,float Height,FLinearColor Color,float Width) {
        At.Z+=Height;
        FVector V=CamRot.UnrotateVector(At-CamPos);
        if(V.X<3.)return;
        const float Lens=.5f*W/FMath::Tan(FMath::DegreesToRadians(CamFov*.5f));
        const float X=Mid+V.Y*Lens/V.X,Y=B*.5f-V.Z*Lens/V.X;
        if(X<42||X>W-42||Y<146||Y>B-138||(X<276&&Y>B-210))return;
        for(int K:{-1,1}){
            D.Line(X+K*Width,Y-Width*.68,X,Y,Ink,7);
            D.Line(X+K*Width,Y-Width*.68,X,Y,Color,4);
        }
    };
    if(!Race&&I<0)return;
    // Fixed north-up yard inset. The small crossbar is the working face.
    const float X=140,Y=B-119;
    const FVector2D Center(X,Y);
    auto Map=[&](const FVector& Pos){
        const auto A=Pos-FQuarry::Center();
        return Center+FVector2D(FMath::Clamp(A.X,-64.,64.),FMath::Clamp(A.Y,-43.,43.))*1.3;
    };
    D.Box(24,B-191,232,164,Ink);
    D.Box(32,Y-64,216,128,Dim(Ash,.13));
    auto Z=Map(FQuarry::Goal()),Start=Map(FQuarry::Start());
    D.Box(Z.X-9,Z.Y-29,18,58,Dim(Lemon,.68));
    D.Box(Start.X-11,Start.Y-11,22,22,Dim(Mint,ReturnToBay?.9:.28));
    if(I>=0) {
        auto A=Map(Near),Last=Map(Goal);
        D.Line(A.X,A.Y,Last.X,Last.Y,Dim(Lemon,.43),2);
    }
    for(int K=0;K<FQuarry::Count;++K)if(!Island.QuarryDelivered(K)) {
        auto A=Map(Island.QuarryRock(K));
        const int R0=I==K?5:3;
        D.Box(A.X-R0,A.Y-R0,2*R0,2*R0,K==I?Lemon:White);
    }
    const auto F=R.S.Rot.GetForwardVector().GetSafeNormal2D();
    const FVector2D DriverPos=Map(P),Forward(F.X,F.Y),Right(-F.Y,F.X);
    const auto Face=DriverPos+Forward*6.;
    const auto Back=DriverPos-Forward*7.;
    D.Line(Back.X,Back.Y,Face.X,Face.Y,Ink,10);D.Line(Back.X,Back.Y,Face.X,Face.Y,Mint,5);
    D.Line(Face.X-7*Right.X,Face.Y-7*Right.Y,Face.X+7*Right.X,Face.Y+7*Right.Y,Mint,4);
    D.Text(TEXT("BASALT   /   ")+Num(NumOre)+TEXT(" OF ")+Num(Target)+TEXT("  ORE"),36,B-50,17,White,0,208);
    if(Race){
        D.Box(45,39,337,89,Panel);D.Box(45,39,6,89,Colour);
        D.Text(Num(NumOre)+TEXT(" / ")+Num(Target),64,45,48,Colour,0,133);
        D.Text(ReturnToBay?TEXT("RETURN"):TEXT("DELIVERED"),206,57,20,White);
        D.Text(TEXT("GOLD  ")+Time(OreGold()),64,100,16,Ash);
    }
    if(Count>0||Go>0)return;
    if(I>=0&&!AtBucket)Mark(Near,1.4,White,10.f);
    Mark(Goal,1.1,Colour,15.f);
    const auto Aim=ReturnToBay||AtBucket?Goal:Near;
    const FVector Local=CamRot.UnrotateVector(Aim-P);
    const float Angle=FMath::Atan2(float(Local.Y),float(Local.X));
    D.Box(Mid-190,49,380,68,Panel);
    D.Text(ReturnToBay?TEXT("PARK IN THE START BAY"):AtBucket?TEXT("PUSH TO THE YELLOW GRATE"):TEXT("LINE UP BEHIND A ROCK"),Mid,58,19,Colour,.5);
    D.Text(FString::Printf(TEXT("%d m     /     %s"),FMath::RoundToInt(Local.Size2D()),ReturnToBay?TEXT("Come to a stop"):TEXT("Deliver any rock")),Mid,87,17,White,.5);
    const FVector2D Arrow(Mid+FMath::Clamp(Angle*125.f,-290.f,290.f),142);
    const FVector2D Dir(FMath::Sin(Angle),-FMath::Cos(Angle)),Side(-Dir.Y,Dir.X);
    auto Tip=Arrow+Dir*10.;
    for(int K:{-1,1}){auto End=Arrow-Dir*7.+Side*(10*K);D.Line(Tip.X,Tip.Y,End.X,End.Y,Colour,4);}
}
}
