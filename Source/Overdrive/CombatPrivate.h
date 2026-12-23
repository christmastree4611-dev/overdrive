#pragma once
#include "Combat.h"
#include "Math/RandomStream.h"
#include "UObject/WeakObjectPtr.h"
#include "Session.h"

namespace OD
{
namespace Arsenal
{
constexpr int32 Families=8, Variants=4, Count=Families*Variants;
constexpr float CounterPeriod=7.f;
enum class EStyle : uint8
{
    Shot, Fan, Rail, Ram, Hammer, Grenade, Rocket, Homing, Cannon, Sticky, Mine,
    Barricade, Spin, Bomb, Pulse, Smoke, Confetti, Paint
};
enum class ECue : uint8 { Tap, Burst, Heavy, Launch, Spark, Impact, Blast, Zap, Load, Click, Alert };
struct FWeapon
{
    const TCHAR *Name, *Role;
    EStyle Style;
    int32 Capacity, Reserve;
    float Interval, Reload, Power, Spread, Reach;
    float Speed=0, Radius=0;
    int32 Count=1;
};
extern const FWeapon Rack[Count];
extern const TCHAR* const FamiliesText[Families];
extern const FColor Tints[Families];
enum class EEffect : uint8 { Trace, Impact, Blast, Missile, Device, Remove };
struct FCommands
{
    bool Fire=false, Press=false, Load=false, Defense=false, Detonate=false, Practice=false;
    int32 Select=-1;
};
struct FSupply { int32 Loaded=0, Spare=0; };
struct FDriver
{
    FSupply Ammo[Count];
    int32 Slot=24, Locked=-1, Hits=0, Breaks=0, Shots=0;
    float FireWait=0, Reload=0, Spin=0, Kick=0, Counter=0, Cover=0;
    float Shield=100, Delay=0, Overload=0, Jam=0, Warning=0;
    float Brain=0, Burst=0, Rest=0;
    float LastPenalty=0;
    FVector Direction=FVector::ForwardVector;
    FVector Aim=FVector::ZeroVector;
    bool Trigger=false, Defend=false, Carrying=false;
    int32 RoadSlot=24, HandSlot=5;
    FCombatCommand Received;
    FCommands Remote;
    float Fresh=0;
    bool Synced=false;
    void Start(const FRacer& R);
    void Equip(int32 Id);
};
// A single world-space pose drives the muzzle, the weapon mesh and both
// wrist targets. Positions are in metres from the character's boots.
struct FHandFrame
{
    FVector Grip;
    FQuat Q;
    float Length;
    FVector Local(double X,double Y,double Z) const {return Grip+Q.RotateVector(FVector(X,Y,Z));}
    static bool Twin(int32 Id) {return Id==3 || Id==24;}
    static bool Tool(int32 Id) {return Id/Variants==5 || Id==27 || Id==28 || Id==29;}
    static bool Melee(int32 Id) {return Id==10 || Id==11;}
    static bool Single(int32 Id) {return Id<4 || Twin(Id) || Tool(Id) || Melee(Id);}
};
inline FHandFrame Carry(const FFoot& P,int32 Id,int Side,FVector Dir,bool Firing=false)
{
    const auto& H=P.Hands;
    const float Lift=Firing?1.f:H.Raised;
    const float Reload=Firing?0.f:H.Reload;
    const float Kick=Firing?0.f:H.Kick;
    const bool Single=FHandFrame::Single(Id);
    const bool Twin=FHandFrame::Twin(Id);
    const bool Baton=FHandFrame::Melee(Id);
    const FQuat Body=FRotator(0,P.Yaw,0).Quaternion();
    const FVector F=Body.GetForwardVector(), Y=Body.GetRightVector();
    const FVector Z=FVector::UpVector;
    const FVector Forward=FMath::Lerp(F-Z*.64,Dir,double(Lift)).GetSafeNormal(.0001,F);
    const double Out=Single?.167+.271*Lift:.241+.052*Lift;
    const double Across=(Single?.227:.135)*Side*(Twin?1.06:1.);
    const double Height=(Single?1.06:1.162)+Lift*(Single?.319:.213)
        -.332*P.Crouch-.132*P.Landing-.034*P.Stride-.105*Reload;
    const double Thrust=Baton?.117*Kick:-.058*Kick;
    const FVector Grip=P.Pos+F*(Out+Thrust-.074*Reload)+Y*Across+Z*Height;
    const double Roll=(Baton?1.44*Kick:0.)+Reload*.79;
    const double Pitch=Baton?1.09-1.35*Kick:Reload*.33+Kick*.104;
    const FQuat Q=Forward.ToOrientationQuat()*FQuat(FVector::ForwardVector,Roll)*FQuat(FVector::RightVector,-Pitch);
    const float Length=FHandFrame::Tool(Id)?.16f:Baton?.59f:Single?.23f:Id/Variants==3?.81f:
        Id/Variants==4 || Id==26?.69f:Id==25?.665f:Id==4?.37f:.56f;
    return {Grip,Q,Length};
}
struct FShot
{
    int32 Driver=-1, Slot=0, Seeker=-1, Attached=-1;
    FVector P=FVector::ZeroVector, Velocity=FVector::ZeroVector, Local=FVector::ZeroVector;
    FQuat Q=FQuat::Identity;
    float Time=0, Life=0;
    bool Resting=false;
    uint16 Id=0;
    float Silence=0;
};
struct FStreak
{
    FVector A, B;
    FColor Tint;
    float Time, Life, Width;
    bool Ring=false;
};
struct FSpeaker
{
    ECue Kind;
    float Gain, Pitch, Pan;
    int32 Sample=0;
    float Low=0, Phase=0;
};
struct FDisc { FVector P; bool Cleared=false; };
constexpr float AngleUnit=180.f/32767.f;
FVector Centre(const FRacer& R);
FVector View(const FSession& Game,const FRacer& R);
FVector Mount(const FRacer& R,const FDriver& D,int32 Side);
FVector Muzzle(const FRacer& R,const FDriver& D);
ECue GunCue(const FWeapon& W);
void Spark(FCombatState& S,FSession& Game,FVector At,FColor Tint,float Radius,bool Strong=false);
void Tick(FCombatState& State,FSession& Game,float Dt);
void Preview(FCombatState& State,FSession& Game,float Dt);
void Illustrate(FCombatState& State,FSession& Game,float Dt);
void Silence(FCombatState& State);
}

struct FCombatState
{
    TArray<Arsenal::FDriver> Drivers;
    TArray<Arsenal::FShot> Shots;
    TArray<Arsenal::FStreak> Trails;
    TArray<Arsenal::FSpeaker> Sounds;
    TArray<Arsenal::FDisc> Discs;
    TWeakObjectPtr<UProceduralMeshComponent> Display, Mist;
    TWeakObjectPtr<UAudioComponent> Speaker;
    TWeakObjectPtr<USoundWaveProcedural> Wave;
    FRandomStream Random{74177}, SoundNoise{54124};
    Arsenal::FCommands Input;
    FCombatCommand Outgoing;
    TArray<FCombatEffect> Fresh, Repeat;
    uint32 SentFrame=0, SeenFrame=0;
    uint16 Serial=0, Recent[256]={};
    int32 NextShot=0;
    bool PairReported=false, EffectsReported=false;
    float Gallery=0, Report=0, Confirmation=0, Hurt=0, RenderWait=0;
    int32 Cleared=0, Focus=0, Selection[Arsenal::Families]={0,0,0,1,1,2,0,0};
    float Readout=0, Retaliate=0;
    uint32 PairSlots=0;
    bool Wheel=false, Aim=false, Controller=false, Active=false;
    FVector2D Stick=FVector2D::ZeroVector;

    void Ensure(const FSession& Game);
    void Sound(const FSession& Game,Arsenal::ECue Cue,FVector P,float Volume=1);
    void Trail(FVector A,FVector B,FColor Color,float Width,float Life,bool Ring=false);
};
}
