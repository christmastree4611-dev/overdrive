#include "CombatNet.h"
#include "CombatPrivate.h"

namespace OD
{
namespace CombatWire
{
using namespace Arsenal;
static int16 Angle(double Degrees)
{
    return int16(FMath::Clamp(FMath::RoundToInt(FMath::UnwindDegrees(Degrees)/AngleUnit),-32767,32767));
}
static uint8 Pack(float A,float Max=1.f)
{
    return uint8(FMath::Clamp(FMath::RoundToInt(A*255.f/Max),0,255));
}
static float Unpack(uint8 A,float Max=1.f)
{
    return float(A)*Max/255.f;
}
static int32 LocalId(const FSession& G,int32 Index)
{
    if (!G.Racers.IsValidIndex(Index)) return -1;
    const int32 Seat=G.Me().NetSlot;
    const int32 Local=Index==Seat?0:Index==0?Seat:Index;
    return G.Racers.IsValidIndex(Local)?Local:-1;
}
static int16 Speed(double V)
{
    return int16(FMath::Clamp(FMath::RoundToInt(V*32.),-32767,32767));
}
static FCombatEffect Describe(const FShot& Q)
{
    FCombatEffect E;
    E.Id=Q.Id;
    E.X=float(Q.P.X); E.Y=float(Q.P.Y); E.Z=float(Q.P.Z);
    E.Driver=uint8(Q.Driver); E.Slot=uint8(Q.Slot);
    E.Value=Pack(Q.Time,16.f);
    if (Q.Resting)
    {
        E.Kind=uint8(EEffect::Device);
        const auto Rotation=Q.Q.Rotator();
        E.A=Angle(Rotation.Pitch); E.B=Angle(Rotation.Yaw); E.C=Angle(Rotation.Roll);
    }
    else
    {
        E.Kind=uint8(EEffect::Missile);
        E.A=Speed(Q.Velocity.X); E.B=Speed(Q.Velocity.Y); E.C=Speed(Q.Velocity.Z);
    }
    return E;
}
static void Apply(FSession& G,FCombatState& S,const FCombatEffect& E)
{
    if (!E.Id || E.Slot>=Count || !(FMath::Abs(E.X)<25000 && FMath::Abs(E.Y)<25000 && FMath::Abs(E.Z)<25000)) return;
    const EEffect Kind=EEffect(E.Kind);
    const FVector P(E.X,E.Y,E.Z);
    const FVector Delta(E.A/32.,E.B/32.,E.C/32.);
    if (Kind==EEffect::Missile || Kind==EEffect::Device || Kind==EEffect::Remove)
    {
        const int32 I=S.Shots.IndexOfByPredicate([&](const FShot& Q){return Q.Id==E.Id;});
        if (Kind==EEffect::Remove)
        {
            if (I>=0) S.Shots.RemoveAtSwap(I,1,EAllowShrinking::No);
            return;
        }
        const int32 Driver=LocalId(G,E.Driver);
        if (Driver<0 || (I<0 && S.Shots.Num()>=160)) return;
        auto& Q=I<0?S.Shots.AddDefaulted_GetRef():S.Shots[I];
        Q.Id=E.Id; Q.Slot=E.Slot; Q.Driver=Driver;
        Q.Resting=Kind==EEffect::Device;
        Q.Time=Unpack(E.Value,16.f);
        Q.Silence=0;
        Q.Life=Rack[E.Slot].Style==EStyle::Smoke?4.4f-Q.Time:15.f;
        Q.P=P;
        if (Q.Resting) Q.Q=FRotator(E.A*AngleUnit,E.B*AngleUnit,E.C*AngleUnit).Quaternion();
        else Q.Velocity=Delta;
        return;
    }
    // Transient effects are sent twice. A beam or explosion must appear once.
    auto& Seen=S.Recent[E.Id%UE_ARRAY_COUNT(S.Recent)];
    if (Seen==E.Id) return;
    Seen=E.Id;
    if (Kind==EEffect::Trace)
    {
        const bool Beam=Rack[E.Slot].Style==EStyle::Rail;
        S.Trail(P,P+Delta,Tints[E.Slot/Variants],Beam?.081f:.023f,Beam?.22f:.067f);
    }
    else if (Kind==EEffect::Impact || Kind==EEffect::Blast)
    {
        const FColor Tint(uint8(E.A),uint8(E.B),uint8(E.C));
        Spark(S,G,P,Tint,E.Value*.125f,Kind==EEffect::Blast);
    }
}
}

FCombatCommand FCombat::Command(const FSession& Game) const
{
    FCombatCommand C=State?State->Outgoing:FCombatCommand();
    if (!Game.Online || Game.Hosting || Game.Racers.IsEmpty() || Game.Screen!=EScreen::Drive || Game.Finished)
    {
        C.Buttons=0;
        C.Slot=255;
        return C;
    }
    if (C.Slot==255 && State && !State->Drivers.IsEmpty()) C.Slot=uint8(State->Drivers[0].Slot);
    const auto Axis=Arsenal::View(Game,Game.Me()).Rotation();
    C.Yaw=CombatWire::Angle(Axis.Yaw);
    C.Pitch=CombatWire::Angle(Axis.Pitch);
#if !UE_BUILD_SHIPPING
    if (Game.Test==TEXT("pairarmed"))
    {
        C.Slot=!Game.Race||Game.Elapsed<1.8f?13:Game.Elapsed<3.6f?17:22;
        C.Buttons=Game.Count<=0&&(!Game.Race||(Game.Elapsed>.28f && Game.Elapsed<5.8f))?1:0;
    }
#endif
    return C;
}

void FCombat::ReceiveCommand(FSession& Game,int32 Driver,const FCombatCommand& C)
{
    if (!Game.Online || !Game.Hosting || !Game.Armed() || Driver<=0 ||
        !Game.Racers.IsValidIndex(Driver) || Game.Racers[Driver].NetSlot<0) return;
    if (!State) State=MakeShared<FCombatState>();
    State->Ensure(Game);
    auto& D=State->Drivers[Driver];
    if (C.Slot>=Arsenal::Count || C.Buttons>3 || C.Pitch< -16384 || C.Pitch>16384)
    {
        D.Remote=Arsenal::FCommands();
        D.Fresh=0;
        return;
    }
    auto& Pending=D.Remote;
    Pending.Select=C.Slot;
    Pending.Fire=(C.Buttons&1)!=0;
    Pending.Press|=D.Received.Fire!=C.Fire;
    Pending.Load|=D.Received.Reload!=C.Reload;
    Pending.Defense|=D.Received.Flares!=C.Flares;
    Pending.Detonate|=D.Received.Detonate!=C.Detonate;
    D.Received=C;
    D.Fresh=.24f;
}

FCombatPose FCombat::Pose(const FSession& Game,int32 Driver) const
{
    using namespace CombatWire;
    FCombatPose P;
    if (!State || !State->Drivers.IsValidIndex(Driver) || !Game.Racers.IsValidIndex(Driver)) return P;
    const auto& D=State->Drivers[Driver];
    const auto Aim=D.Direction.Rotation();
    P.Yaw=Angle(Aim.Yaw); P.Pitch=Angle(Aim.Pitch);
    P.Turret=Angle(Game.Racers[Driver].S.TurretYaw);
    P.Slot=uint8(D.Slot); P.Equip=D.Received.Equip;
    P.Shots=uint16(D.Shots); P.Hits=uint16(D.Hits); P.Breaks=uint16(D.Breaks);
    P.Loaded=uint8(D.Ammo[D.Slot].Loaded); P.Spare=uint16(D.Ammo[D.Slot].Spare);
    P.Locked=D.Locked>=0?uint8(D.Locked):255;
    P.Shield=Pack(D.Shield,100.f);
    P.Wait=Pack(D.FireWait,3.f); P.Reload=Pack(D.Reload,3.f);
    P.Counter=Pack(D.Counter,Arsenal::CounterPeriod); P.Cover=Pack(D.Cover,2.5f);
    P.Jam=Pack(D.Jam,2.f); P.Overload=Pack(D.Overload,2.f); P.Warning=Pack(D.Warning,.4f);
    P.Spin=Pack(D.Spin); P.Kick=Pack(D.Kick);
    return P;
}

void FCombat::ReceivePose(FSession& Game,int32 Local,const FCombatPose& P)
{
    using namespace CombatWire;
    using namespace Arsenal;
    if (!Game.Online || Game.Hosting || !Game.Armed() || !Game.Racers.IsValidIndex(Local) || P.Slot>=Count) return;
    if (!State) State=MakeShared<FCombatState>();
    auto& S=*State;
    S.Ensure(Game);
    auto& D=S.Drivers[Local];
    auto& R=Game.Racers[Local];
    const auto& W=Rack[P.Slot];
    const bool Equipped=Local || P.Equip==S.Outgoing.Equip;
    const bool Shot=D.Synced && D.Shots!=P.Shots;
    if (D.Synced)
    {
        const FVector Position=Centre(R);
        if (P.Reload && D.Reload<=0 && W.Capacity && D.Slot==P.Slot) S.Sound(Game,ECue::Load,Position,.81f);
        if (P.Cover && D.Cover<=0) S.Sound(Game,ECue::Zap,Position,.7f);
        if (!Local)
        {
            if (P.Warning && D.Warning<=0) S.Sound(Game,ECue::Alert,Position);
            if (D.Hits!=P.Hits) S.Confirmation=.17f;
            if (D.Shield>Unpack(P.Shield,100.f)+.25f)
            {
                S.Hurt=.24f;
                Game.Shake=FMath::Max(Game.Shake,.14f);
            }
            if (P.Breaks!=D.Breaks && !Game.Headless) Game.Notify(TEXT("SHIELD BREAK"),1.3f);
        }
    }
    D.Synced=true;
    D.Ammo[P.Slot]={FMath::Min(int32(P.Loaded),W.Capacity),FMath::Min(int32(P.Spare),W.Reserve)};
    if (Equipped)
    {
        D.Slot=P.Slot;
        D.Reload=W.Capacity?Unpack(P.Reload,3.f):0.f;
        D.FireWait=Unpack(P.Wait,3.f);
        D.Kick=Unpack(P.Kick);
        D.Spin=Unpack(P.Spin);
        if (!Local && !S.Wheel) S.Selection[D.Slot/Variants]=D.Slot%Variants;
    }
    D.Shots=P.Shots; D.Hits=P.Hits; D.Breaks=P.Breaks;
    D.Shield=Unpack(P.Shield,100.f);
    D.Counter=Unpack(P.Counter,CounterPeriod); D.Cover=Unpack(P.Cover,2.5f);
    D.Jam=Unpack(P.Jam,2.f); D.Overload=Unpack(P.Overload,2.f); D.Warning=Unpack(P.Warning,.4f);
    D.Locked=LocalId(Game,P.Locked);
    D.Direction=FRotator(P.Pitch*AngleUnit,P.Yaw*AngleUnit,0).Vector();
    D.Aim=D.Locked>=0?Centre(Game.Racers[D.Locked]):Centre(R)+D.Direction*115.;
    R.S.TurretYaw=P.Turret*AngleUnit;
    if (Shot && Equipped && !Game.Headless)
    {
        const FVector At=Muzzle(R,D);
        S.Sound(Game,GunCue(W),At);
        if (!Local) Game.Shake=FMath::Max(Game.Shake,W.Power>30?.115f:.036f);
        if (W.Style==EStyle::Ram || W.Style==EStyle::Hammer)
            S.Trail(Centre(R),R.S.Rot.GetUpVector(),Tints[D.Slot/Variants],W.Reach,.29f,true);
        else if (W.Style!=EStyle::Smoke && W.Style!=EStyle::Mine && W.Style!=EStyle::Barricade)
            Game.BurstAt(At,R.S.Vel+D.Direction*4,Tints[D.Slot/Variants],W.Power>30?8:3,1.82f);
    }
#if !UE_BUILD_SHIPPING
    if(Game.Test==TEXT("pairarmed")&&!Local&&Shot&&!(S.PairSlots&(1u<<P.Slot))) {
        UE_LOG(LogTemp,Display,TEXT("OD_WEAPON role=client race=%d seat=%d slot=%d shots=%d"),Game.Race,Game.Me().NetSlot,P.Slot,P.Shots);
        S.PairSlots|=1u<<P.Slot;
    }
    if (Game.Test==TEXT("pairarmed") && !S.PairReported && !Local && P.Shots)
    {
        UE_LOG(LogTemp,Display,TEXT("OD_COMBAT_PAIR role=client seat=%d slot=%d shots=%d ammo=%d"),
            Game.Me().NetSlot,D.Slot,D.Shots,D.Ammo[D.Slot].Loaded);
        S.PairReported=true;
    }
#endif
}

bool FCombat::Effects(FCombatEffects& Out)
{
    if (!State || (State->Shots.IsEmpty() && State->Fresh.IsEmpty() && State->Repeat.IsEmpty())) return false;
    auto& S=*State;
    Out=FCombatEffects();
    Out.Sequence=++S.SentFrame;
    // Share each bounded frame between transient events and live shots.
    // Cycle through long-lived mines even during a large simultaneous burst.
    constexpr int32 Limit=UE_ARRAY_COUNT(Out.Items);
    const int32 Budget=Limit-FMath::Min(16,S.Shots.Num());
    const int32 Repeat=FMath::Min(S.Repeat.Num(),FMath::Max(Budget/3,Budget-S.Fresh.Num()));
    const int32 First=FMath::Min(Budget-Repeat,S.Fresh.Num());
    for (int32 I=0;I<Repeat;++I) Out.Items[Out.Count++]=S.Repeat[I];
    S.Repeat.Reset();
    for (int32 I=0;I<First;++I)
    {
        Out.Items[Out.Count++]=S.Fresh[I];
        S.Repeat.Add(S.Fresh[I]);
    }
    if (First) S.Fresh.RemoveAt(0,First,EAllowShrinking::No);
    const int32 Live=FMath::Min(S.Shots.Num(),Limit-int32(Out.Count));
    for (int32 I=0;I<Live;++I)
    {
        if (S.NextShot>=S.Shots.Num()) S.NextShot=0;
        Out.Items[Out.Count++]=CombatWire::Describe(S.Shots[S.NextShot++]);
    }
    return Out.Count>0;
}

void FCombat::ReceiveEffects(FSession& Game,const FCombatEffects& In)
{
    if (!Game.Online || Game.Hosting || !Game.Armed() || Game.Racers.IsEmpty() ||
        !In.Count || In.Count>UE_ARRAY_COUNT(In.Items)) return;
    if (!State) State=MakeShared<FCombatState>();
    auto& S=*State;
    if (In.Sequence<=S.SeenFrame) return;
    S.SeenFrame=In.Sequence;
    S.Ensure(Game);
    for (uint32 I=0;I<In.Count;++I) CombatWire::Apply(Game,S,In.Items[I]);
#if !UE_BUILD_SHIPPING
    if (Game.Test==TEXT("pairarmed") && !S.EffectsReported)
    {
        UE_LOG(LogTemp,Display,TEXT("OD_COMBAT_FX sequence=%u count=%u"),In.Sequence,In.Count);
        S.EffectsReported=true;
    }
#endif
}
}

