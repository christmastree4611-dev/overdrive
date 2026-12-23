#include "DriveTow.h"
#include "UObject/WeakObjectPtr.h"
#include "DriveTowInternal.h"
#include "DriveTowDynamics.h"
#include "DriveContact.h"
#include "DriveTether.h"
#include "Session.h"

namespace OD {
namespace Hauling
{
static int32 Mode(const FSession& Game)
{
    return !Game.Race?1:Game.Route.Tag==TEXT("haul")?2:0;
}
static bool Towing(const FRacer& Racer)
{
    return Racer.V.Ability==TEXT("tow") || Racer.V.Ability==TEXT("grapple");
}
static bool Available(const FRacer& Racer)
{
    return !Racer.Done && !Racer.Out && !Racer.Foot.Active;
}
static void Unhook(FState& S)
{
    Winch::Release(S);
    S.CableLength=0;
}
}

void FTowScene::Park(FSession& Game,int32 Slot)
{
    auto& U=Assets[Slot];
    U.Driver=-1;
    U.Type=uint8(Slot+1);
    U.V=U.Trailer()?TrailerSpec(Slot):Game.Fleet[Game.Id(Slot==3?TEXT("nova"):TEXT("rift"))];
    U.S=FState();
    U.S.Pos=FVector(4134.-(U.Trailer()?0.:U.V.Length*.455),2916.+11.*Slot,14.03);
    U.S.Grounded=true;
    U.S.Damage=U.Trailer()?0.f:.42f;
    U.Tension=U.Deployed=U.LostTime=0;
    U.Moved=false;
}

void FTowScene::Couple(FSession& Game,int32 Slot)
{
    auto& U=Assets[Slot];
    if (!Game.Racers.IsValidIndex(Slot)) {U.Type=0;U.Driver=-1;return;}
    const auto& R=Game.Racers[Slot];
    // Every entrant gets the same load, independent of grid position.
    U.Type=1;
    U.V=TrailerSpec();
    U.Driver=Slot;
    U.Moved=false;
    Hauling::Snap(U.S,R.S,R.V);
}

void FTowScene::Prepare(FSession& Game)
{
    const int32 Wanted=Hauling::Mode(Game);
    if (Mode==Wanted) return;
    Mode=Wanted;
    Held.Reset();
    for (int32 I=0;I<HaulCapacity;++I)
    {
        if (Mode==1) Park(Game,I);
        else if (Mode==2) Couple(Game,I);
        else {Assets[I].Type=0;Assets[I].Driver=-1;}
    }
}

void FTowScene::Release(FSession& Game,int32 Driver)
{
    for (auto& U:Assets)
    {
        if (!U.Type || U.Driver!=Driver) continue;
        U.Driver=-1;
        U.Tension=U.Deployed=0;
        U.S.Omega=FVector::ZeroVector;
        if (U.Trailer()) {U.S.Vel=FVector::ZeroVector;U.S.Speed=0;}
    }
    if (Game.Racers.IsValidIndex(Driver) && Hauling::Towing(Game.Racers[Driver]))
        Hauling::Unhook(Game.Racers[Driver].S);
}

void FTowScene::Operate(FSession& Game,int32 Driver,float Dt)
{
    using namespace Hauling;
    FRacer& R=Game.Racers[Driver];
    auto& S=R.S;
    const bool Tap=R.Input.Special && !Held[Driver];
    Held[Driver]=R.Input.Special;
    const bool Tractor=FTowWorld::Tractor(R.V);
    const bool Rear=R.V.Ability==TEXT("tow");
    if (Tractor && R.Foot.Active && !R.Out) return;
    if (!Available(R) || (!Tractor && !Towing(R)))
    {
        for (const auto& U:Assets) if (U.Driver==Driver) {Release(Game,Driver);break;}
        return;
    }
    if (Tractor)
    {
        for (auto& U:Assets) if (U.Driver==Driver)
        {
            if (!U.Trailer() || FVector::DistSquared(Pin(S,R.V),Eye(U.S))>11.*11.)
                Release(Game,Driver);
            else if (Tap)
            {
                if (S.Speed<2.4f && S.Grounded && U.S.Grounded)
                {
                    Release(Game,Driver);
                    if (!Driver) Game.Notify(TEXT("Trailer parked"));
                }
                else if (!Driver) Game.Notify(TEXT("Stop on level ground to uncouple"));
            }
            return;
        }
        if (!Tap) return;
        for (auto& U:Assets)
        {
            if (!U.Trailer() || U.Driver>=0 || !Aligned(S,R.V,U.S)) continue;
            U.Driver=Driver;
            U.S.Vel=S.Vel;
            U.S.Omega=FVector::ZeroVector;
            if (!Driver) Game.Notify(TEXT("Fifth wheel locked"));
            return;
        }
        if (!Driver) Game.Notify(TEXT("Reverse the coupling under a parked trailer"));
        return;
    }
    if (Rear && Tap && S.Engaged)
    {
        Release(Game,Driver);
        if (!Driver) Game.Notify(TEXT("Winch released"));
        return;
    }
    if (!Rear && S.Tether>=0) return; // Existing racer grapple.
    if (Tap && (Rear || S.Tether==-1))
    {
        const FVector Origin=Rear?Fairlead(S):Winch::Fairlead(S);
        const FVector Direction=Rear?-S.Rot.GetForwardVector():Winch::Aim(S,R.Input);
        double Best=1.e6;
        int32 Link=-1;
        FVector Target=FVector::ZeroVector;
        auto Candidate=[&](const FState& Other,const FSpec& V,int32 Index)
        {
            const FVector Point=RecoveryPoint(Other,V);
            const FVector D=Point-Origin;
            const double Length=D.Size();
            if (Length<1.2 || Length>(Rear?38.:82.)) return;
            const double Error=1.-(D|Direction)/Length;
            const double Cost=Length+Error*137.;
            if (Error>(Rear?.21:.078) || Cost>=Best) return;
            Best=Cost; Link=Index; Target=Point;
        };
        for (int32 J=0;J<HaulCapacity;++J)
        {
            const auto& U=Assets[J];
            if (U.Type && !U.Trailer() && U.Driver<0) Candidate(U.S,U.V,FirstYardLink-J);
        }
        if (Rear && Game.Opt.Collide)
            for (int32 J=0;J<Game.Racers.Num();++J)
            {
                const auto& Other=Game.Racers[J];
                if (J==Driver || Other.Grace>0 || Other.V.Air() || Other.V.Sea() || !Available(Other)) continue;
                if (Other.S.Engaged && Towing(Other)) continue;
                Candidate(Other.S,Other.V,J);
            }
        if (Link!=-1)
        {
            Winch::Attach(S,Target,Link);
            S.CableLength=float(FVector::Dist(Target,Origin));
            if (Link<0)
            {
                auto& U=Assets[FirstYardLink-Link];
                U.Driver=Driver;
                U.Moved=true;
            }
            if (!Driver) Game.Notify(TEXT("Recovery line attached"));
        }
        else if (Rear && !Driver) Game.Notify(TEXT("Point the winch at a car within 38 m"));
    }
    if (!S.Engaged || S.Tether==-1)
    {
        // A warp or vehicle swap can replace the driver's state directly.
        for (const auto& U:Assets) if (U.Driver==Driver) {Release(Game,Driver);break;}
        return;
    }
    if (S.Tether>=0)
    {
        if (!Rear || !Game.Opt.Collide || !Game.Racers.IsValidIndex(S.Tether)) {Release(Game,Driver);return;}
        auto& Other=Game.Racers[S.Tether];
        if (!Available(Other) || Other.Grace>0 || !Cable(S,R.V,Other.S,Other.V,Dt)) Release(Game,Driver);
        return;
    }
    const int32 J=FirstYardLink-S.Tether;
    if (J<0 || J>=HaulCapacity || Assets[J].Driver!=Driver) {Release(Game,Driver);return;}
    auto& U=Assets[J];
    if (Rear)
    {
        if (!Cable(S,R.V,U.S,U.V,Dt)) {Release(Game,Driver);return;}
    }
    else
    {
        S.Anchor=RecoveryPoint(U.S,U.V);
        Winch::Reel(S,R.Input,Dt,&U.S,R.V.Mass/U.V.Mass);
        if (!S.Engaged) {Release(Game,Driver);return;}
    }
    U.Tension=S.Trim;
    U.Deployed=S.Deployed;
}

namespace Hauling
{
// The trailer pose is relative to its pin. Contact shells are centred on
// the body. Resting landing legs take the reaction of a parked trailer.
struct FBody
{
    FHaulUnit& Unit;
    FVector Arm,Position;
    float Mass;
    bool Fixed;
    explicit FBody(FHaulUnit& U):Unit(U),
        Arm(U.Trailer()?U.S.Rot.GetForwardVector()*CenterToPin:FVector::ZeroVector),
        Position(U.S.Pos),Mass(U.V.Mass),Fixed(U.Trailer() && U.Driver<0)
    {
        U.S.Pos-=Arm;
        if (Fixed) U.V.Mass=80000;
    }
    ~FBody()
    {
        Unit.V.Mass=Mass;
        Unit.S.Pos+=Arm;
        if (Fixed)
        {
            Unit.S.Pos=Position;
            Unit.S.Vel=Unit.S.Omega=FVector::ZeroVector;
        }
    }
};

static void Loads(FTowScene& World,FSession& Game,float Dt)
{
    auto Active=[&](const FHaulUnit& U)
    {
        return U.Type && (!Game.Race || (Game.Racers.IsValidIndex(U.Driver) &&
            Available(Game.Racers[U.Driver]) && Game.Racers[U.Driver].Grace<=0));
    };
    if (!Game.Race || Game.Opt.Collide)
    {
        for (int32 I=0;I<HaulCapacity;++I)
        {
            auto& A=World.Assets[I];
            if (!Active(A)) continue;
            for (int32 J=I+1;J<HaulCapacity;++J)
            {
                auto& B=World.Assets[J];
                if (!Active(B) || (A.Driver<0 && B.Driver<0 && !A.Moved && !B.Moved)) continue;
                if (FVector::DistSquared(A.S.Pos,B.S.Pos)>19.*19.) continue;
                FBody First(A),Second(B);
                FVehicleContact Hit;
                if (ResolveContact(A.S,A.V,B.S,B.V,Dt,Hit))
                {
                    if (!A.Trailer()) A.Moved=true;
                    if (!B.Trailer()) B.Moved=true;
                }
            }
        }
    }
    // Contacts can move either half of a coupled vehicle. Repair the pin
    // once after all pairs and share any displacement by supported mass.
    for (auto& U:World.Assets)
    {
        if (!U.Trailer() || !Game.Racers.IsValidIndex(U.Driver)) continue;
        auto& R=Game.Racers[U.Driver];
        if (R.Done || R.Out) continue;
        const FVector Error=Eye(U.S)-Pin(R.S,R.V);
        R.S.Pos+=Error.GetClampedToMaxSize(.51)*(U.V.Mass/(U.V.Mass+R.V.Mass));
        U.S.Pos=Pin(R.S,R.V)-U.S.Rot.GetUpVector()*PinHeight;
    }
}
}

void FTowScene::Integrate(FSession& Game,int32 Slot,float Dt)
{
    using namespace Hauling;
    auto& U=Assets[Slot];
    if (!U.Type) return;
    auto& S=U.S;
    if (U.Driver!=-1 && !Game.Racers.IsValidIndex(U.Driver)) Release(Game,U.Driver);
    auto* Truck=U.Driver>=0?&Game.Racers[U.Driver]:nullptr;
    auto Ground=[&](const FVector& P,const FVector& D,float Length){return Game.Probe(P,D,Length);};
    if (U.Trailer())
    {
        if (Truck)
        {
            if (!Available(*Truck) && Game.Race) return;
            Follow(S,U.V,Truck->S,Truck->V,Truck->Input,Game.Rules,Dt,Ground);
            // A rear corner may hit a barrier even after the cab clears it.
            const FVector Tail=S.Pos-S.Rot.GetForwardVector()*6.47;
            FVector Corrected=Tail,Vel=S.Vel;
            if (Game.Island.Resolve(Corrected,Vel,U.V.Width*.46f,U.V.Height))
            {
                const FVector Delta=(Corrected-Tail).GetClampedToMaxSize(.34);
                const FVector Away=Delta.GetSafeNormal2D();
                Truck->S.Pos+=Delta*.36;
                Truck->S.Vel-=Away*(FMath::Min(0.,Truck->S.Vel|Away)*.25);
                S.Omega.Z-=((Delta|S.Rot.GetRightVector())*.58);
                S.Vel=Vel;
            }
        }
        else S.GearDown=FMath::Min(1.f,S.GearDown+Dt*1.61f);
    }
    else if (U.Moved)
    {
        FControls C;
        if (!Truck) {C.Handbrake=true;C.Brake=S.Speed>.35f?.61f:0.f;}
        Simulate(S,U.V,C,Game.Rules,Dt,Ground);
        Game.Island.Resolve(S.Pos,S.Vel,U.V.Width*.48f,U.V.Height);
        if (!Truck && S.Grounded && S.Speed<.1f) U.Moved=false;
    }

    if (Game.Race && (!Game.Opt.Collide || !Truck || Truck->Grace>0)) return;
    const FVector Shift=U.Trailer()?S.Rot.GetForwardVector()*CenterToPin:FVector::ZeroVector;
    for (int32 I=0;I<Game.Racers.Num();++I)
    {
        auto& R=Game.Racers[I];
        if ((I==U.Driver && U.Trailer()) || R.Done || R.Out || R.Grace>0) continue;
        if (FVector::DistSquared(R.S.Pos,S.Pos-Shift)>65.*65.) continue;
        // The fifth wheel passes below the trailer nose while reversing.
        if (U.Trailer() && !Truck && FTowWorld::Tractor(R.V))
        {
            const FVector Offset=S.Rot.UnrotateVector(Pin(R.S,R.V)-Eye(S));
            if (Offset.X> -1.31 && FMath::Abs(Offset.Y)<1.18 && (R.S.Rot.GetForwardVector()|S.Rot.GetForwardVector())>.79) continue;
        }
        FVehicleContact Hit;
        FBody Body(U);
        const bool Impact=ResolveContact(R.S,R.V,S,U.V,Dt,Hit);
        if (Impact && !U.Trailer()) U.Moved=true;
    }
    if (Game.Race) return;
    const bool Lost=S.Pos.Z< -1 || S.Pos.ContainsNaN() || (!Truck && S.Pos.Z<.5);
    U.LostTime=Lost?U.LostTime+Dt:0;
    if (U.LostTime>3)
    {
        if (Truck) Release(Game,U.Driver);
        Park(Game,Slot);
    }
}

void FTowWorld::Build(FSession& Game)
{
    if (!Scene) Scene=MakeShared<FTowScene>();
    Scene->Prepare(Game);
}
bool FTowWorld::Coupled(int32 Driver) const
{
    if (Scene && Driver>=0)
        for (const auto& U:Scene->Assets)
            if (U.Driver==Driver && U.Trailer()) return true;
    return false;
}
void FTowWorld::Respawn(FSession& Game,int32 Index)
{
    if (!Scene || (Game.Online && !Game.Hosting)) return;
    Scene->Prepare(Game);
    if (Scene->Mode==2 && Index>=0 && Index<HaulCapacity) Scene->Couple(Game,Index);
    if (Scene->Mode==1) Scene->Release(Game,Index);
}
void FTowWorld::Step(FSession& Game,float Dt)
{
    if (!Scene || Dt<=0 || (Game.Online && !Game.Hosting)) return;
    Scene->Prepare(Game);
    if (!Scene->Mode) return;
    if (Scene->Mode==1)
    {
        Scene->Held.SetNumZeroed(Game.Racers.Num());
        for (int32 I=0;I<Game.Racers.Num();++I) Scene->Operate(Game,I,Dt);
    }
    for (int32 I=0;I<HaulCapacity;++I) Scene->Integrate(Game,I,Dt);
    Hauling::Loads(*Scene,Game,Dt);
}
}

