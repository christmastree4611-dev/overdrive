#include "DriveTow.h"
#include "UObject/WeakObjectPtr.h"
#include "DriveTowInternal.h"
#include "DriveTowDynamics.h"
#include "DashShared.h"
#include "Geo.h"

namespace OD
{
static AActor* YardMarkings(FSession& Game)
{
    AActor* Actor=Game.Anchor();
    Actor->SetActorLocation(FVector(4134,2916,14.055)*100.);
    FGeo Paint;
    for (int I=0;I<HaulCapacity;++I)
    {
        const FVector P(0,11.*I,0);
        const FColor Stripe=I<3?FColor(245,181,54):FColor(75,204,181);
        for (int Sign:{-1,1})
        {
            Paint.Box(P+FVector(-1.2,Sign*2.18,0),FQuat::Identity,FVector(8.9,.068,.005),Stripe);
            Paint.Box(P+FVector(0,Sign*1.8,0),FQuat::Identity,FVector(.12,.34,.006),Stripe);
            for (int J=0;J<3;++J)
            {
                const FVector At=P+FVector(4.5+J*2.48,0,0);
                Paint.Beam(At,At+FVector(.68,.83*Sign,0),.055f,Stripe);
            }
        }
        Paint.Box(P+FVector(-10.07,0,0),FQuat::Identity,FVector(.06,2.18,.006),Stripe);
        for (int J=0;J<=I;++J)
            Paint.Box(P+FVector(-9.62,.32*(J-I*.5),0),FQuat::Identity,FVector(.22,.078,.006),Stripe);
    }
    Paint.Upload(Surface(Actor,false),0,EMat::Matte);
    return Actor;
}

void FTowWorld::Clear(FSession&)
{
    if (!Scene) return;
    for (auto& U:Scene->Assets)
    {
        U.Art.Clear();
        if (IsValid(U.Actor)) U.Actor->Destroy();
    }
    if (IsValid(Scene->Markings)) Scene->Markings->Destroy();
    Scene.Reset();
}

void FTowWorld::Render(FSession& Game,float Dt)
{
    if (!Scene || Game.Headless || Game.Racers.IsEmpty()) return;
    const bool Replay=Game.Screen==EScreen::Replay;
    if (!Replay && (!Game.Online || Game.Hosting)) Scene->Prepare(Game);
    const bool Race=Game.Race && Game.Route.Tag==TEXT("haul");
    const bool YardNear=!Game.Race && FVector::DistSquared(Game.PlayerPosition(),Yard())<920.*920.;
    if (YardNear && !Scene->Markings) Scene->Markings=YardMarkings(Game);
    if (Scene->Markings) Scene->Markings->SetActorHiddenInGame(!YardNear);
    for (auto& U:Scene->Assets)
    {
        const bool Visible=U.Type && (Race || (!Game.Race &&
            FVector::DistSquared(Game.PlayerPosition(),U.S.Pos)<730.*730.));
        if (!Visible)
        {
            if (U.Actor) U.Actor->SetActorHiddenInGame(true);
            continue;
        }
        const bool Changed=!U.Actor || U.ArtType!=U.Type;
        if (Changed)
        {
            if (!U.Actor) U.Actor=Game.Anchor();
            else U.Art.Clear();
            U.V=U.Trailer()?TrailerSpec(U.Type-1):Game.Fleet[Game.Id(U.Type==4?TEXT("nova"):TEXT("rift"))];
            U.Art.Build(U.Actor,U.V,U.V.Paint);
            U.Art.Occupied(false);
            U.ArtType=U.Type;
        }
        U.Actor->SetActorHiddenInGame(false);
        FVector Target=U.S.Pos;
        if (U.Trailer() && Game.Racers.IsValidIndex(U.Driver))
        {
            const auto& R=Game.Racers[U.Driver];
            Target=Hauling::Pin(R.S,R.V)-U.S.Rot.GetUpVector()*Hauling::PinHeight;
        }
        const double Weight=Changed || !Game.Online || Game.Hosting || U.Trailer() ||
            FVector::DistSquared(Target,U.Display)>12.*12.?1.:1.-FMath::Exp(-22.*Dt);
        U.Display+=(Target-U.Display)*Weight;
        U.Orientation=FQuat::Slerp(U.Orientation,U.S.Rot,Weight);
        U.Actor->SetActorLocationAndRotation(U.Display*100,U.Orientation);
        U.Art.Update(U.S,Dt);
    }
}

void FTowWorld::Draw(FSession& Game,AODHUD& HUD,UCanvas* Canvas) const
{
    using namespace Dash;
    if (!Scene || !Canvas || Game.Screen!=EScreen::Drive || Game.Racers.IsEmpty() || Game.Me().Foot.Active ||
        Game.Count>0 || (Game.Combat && Game.Combat->WheelOpen())) return;
    const auto& R=Game.Me();
    const bool IsTractor=Tractor(R.V);
    const bool Rear=R.V.Ability==TEXT("tow");
    if (!IsTractor && !Rear && R.V.Ability!=TEXT("grapple")) return;
    if (Game.Race && Game.Route.Tag!=TEXT("haul")) return;
    const FVector Start=IsTractor?Hauling::Pin(R.S,R.V):Hauling::Fairlead(R.S);
    const FHaulUnit* Target=nullptr;
    double Best=42.;
    for (const auto& U:Scene->Assets)
    {
        if (!U.Type || U.Driver>0 || U.Trailer()!=IsTractor) continue;
        const double Dist=FVector::Dist(Start,U.Trailer()?Hauling::Eye(U.S):Hauling::RecoveryPoint(U.S,U.V));
        if (U.Driver==0 || Dist<Best) {Target=&U;Best=Dist;}
        if (!U.Driver) break;
    }
    const bool On=IsTractor?Target && !Target->Driver:R.S.Engaged;
    if (!Target && !(Rear && On)) return;
    const FString Key=Game.Bound(EKeys::F).GetDisplayName(true).ToString().ToUpper()+TEXT(" / B");
    FString Title,Hint;
    float Gauge=0;
    FLinearColor Accent=Mint;
    if (IsTractor && On)
    {
        const float Angle=float(FMath::FindDeltaAngleDegrees(R.S.Rot.Rotator().Yaw,Target->S.Rot.Rotator().Yaw));
        Title=FString::Printf(TEXT("COUPLED     %+.0f deg"),Angle);
        Gauge=FMath::Abs(Angle)/66.5f;
        if (Gauge>.8f) {Accent=Hot;Hint=TEXT("Pull forward to straighten");}
        else Hint=Game.Race?TEXT("Leave room for the rear axle"):Key+TEXT("    Park when stopped");
    }
    else if (IsTractor)
    {
        const bool Ready=Hauling::Aligned(R.S,R.V,Target->S);
        const FVector Offset=R.S.Rot.UnrotateVector(Hauling::Eye(Target->S)-Start);
        Title=Ready?TEXT("KINGPIN ALIGNED"):FString::Printf(TEXT("HITCH     %.1f m"),Best);
        Gauge=Ready?1.f:float(1.-Best/42.);
        Hint=Ready?Key+TEXT("    Couple trailer"):FString::Printf(TEXT("Reverse slowly    %.1f m %s"),FMath::Abs(Offset.Y),Offset.Y>0?TEXT("right"):TEXT("left"));
        if (!Ready) Accent=Lemon;
    }
    else
    {
        Title=On?FString::Printf(TEXT("TENSION     %.0f%%"),R.S.Trim*100.f):TEXT("RECOVERY LINE");
        Gauge=On?R.S.Trim:0;
        if (Gauge>.8f) Accent=Hot;
        Hint=Rear?Key+(On?TEXT("    Release winch"):TEXT("    Winch car behind")):TEXT("Hold ")+Key+TEXT("    Pull car ahead");
    }
    FPage D(HUD,Canvas);
    const float X=D.W*.5f-144,Y=D.Ht-169;
    D.Box(X,Y,288,70,Panel);
    D.Box(X,Y,288,3,Dim(Ash,.4f));
    D.Box(X,Y,FMath::Clamp(Gauge,0.f,1.f)*288,3,Accent);
    D.Text(Title,X+144,Y+10,22,Accent,.5f,266);
    D.Text(Hint,X+144,Y+38,17,White,.5f,266);
}
}

