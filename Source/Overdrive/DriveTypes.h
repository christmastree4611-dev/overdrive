#pragma once
#include "CoreMinimal.h"
#include "DriveTyres.h"

// Simulation and authoring use metres, seconds, kilograms. +X forward, +Y right, +Z up.
// Position is the midpoint between the axles at road level. World components use cm.
namespace OD {
enum class EKind : uint8 { Car, Bike, Plane, Jet, Heli, Boat, Sub, Hover, Amphibian, Glider };
enum class EDrive : uint8 { Rear, Front, All };
enum class ESteerLayout : uint8 { Front, Rear, All, Hinge };
enum class EEngineProfile : uint8 { Standard, Classic, Turbo, Race, Diesel, Muscle, Rotary };
enum class ESurface : uint8 { Asphalt, Dirt, Grass, Sand, Ice, Water, Stunt, Gravel, Snow };
struct FSpec {
    FString Id, Name, Class, Body, Ability;
    EKind Kind = EKind::Car;
    EDrive Drive = EDrive::Rear;
    FColor Paint = FColor(250,65,23);
    float Length = 4.6f, Width = 1.96f, Height = 1.3f, Wheelbase = 2.72f, WheelRadius = .34f;
    float Mass = 1420, Power = 380, TopSpeed = 82, Grip = 1.27f, Aero = 0.35f, Travel = .19f;
    float Torque = 540, Redline = 7600, Bias = .47f, ComHeight = .49f;
    int32 Gears = 7;
    float Steer = 34, Spring = 1, Brake = 1, Diff = .45f, Drag = 1, Ratio = 1;
    // Shared race division. Class remains the vehicle's specific display label.
    FName RaceClass = NAME_None;
    bool HasGearbox() const { return Gears>1 && (Kind==EKind::Car || Kind==EKind::Bike || Kind==EKind::Amphibian); }
    bool Pedals() const {return Kind==EKind::Bike && (Ability==TEXT("bike") || Body==TEXT("ebike"));}
    bool HasTyres() const
    {
        return (Kind==EKind::Car || Kind==EKind::Bike || Kind==EKind::Amphibian) &&
            Ability!=TEXT("tank") && Ability!=TEXT("dozer") && Ability!=TEXT("snowbike") &&
            Ability!=TEXT("sled") && Ability!=TEXT("icesail");
    }
    ESteerLayout Layout() const
    {
        if (Ability==TEXT("hinge")) return ESteerLayout::Hinge;
        if (Ability==TEXT("combine") || Body==TEXT("forklift")) return ESteerLayout::Rear;
        if (Ability==TEXT("sprayer")) return ESteerLayout::All;
        return ESteerLayout::Front;
    }
    // Degrees at each axle centre. A sprayer countersteers its rear wheels
    // for tight headland turns and straightens them for road travel.
    static float AxleSteer(ESteerLayout Mode,float Angle,float Speed,bool Front)
    {
        if (Mode==ESteerLayout::Rear) return Front?0.f:-Angle;
        if (Front) return Angle;
        if (Mode==ESteerLayout::Hinge) return -Angle;
        if (Mode==ESteerLayout::All) return -.74f*Angle*FMath::Clamp((14.f-Speed)*.105f,0.f,1.f);
        return 0.f;
    }
    bool Air() const { return Kind==EKind::Plane || Kind==EKind::Jet || Kind==EKind::Heli || Kind==EKind::Glider; }
    float FlightAgility() const
    {
        if (Ability==TEXT("aerobatic")) return 1.88f;
        if (Ability==TEXT("cargo")) return .69f;
        if (Ability==TEXT("gyro")) return 1.57f;
        if (Kind==EKind::Jet) return 1.09f;
        if (Ability==TEXT("wingsuit")) return 1.49f;
        if (Kind==EKind::Glider) return .91f;
        return Ability==TEXT("seaplane")?1.04f:1.36f;
    }
    bool Sea() const { return Kind==EKind::Boat || Kind==EKind::Sub; }
    // Design speed under marine propulsion. Amphibians list the road
    // transmission's top speed and have a shorter jet drive ratio.
    float WaterSpeed(bool Diving=false) const
    {
        if (Kind!=EKind::Amphibian) return TopSpeed;
        if (Ability==TEXT("quadboat")) return TopSpeed*.76f;
        if (Ability==TEXT("hydrocar")) return TopSpeed*.673f;
        return TopSpeed*(Diving?.45f:.64f);
    }
    // Garage alignment in degrees per wheel. Negative camber leans the top
    // inwards. Positive toe points the leading edge towards the centre.
    float CamberFront=0, CamberRear=0, ToeFront=0, ToeRear=0;
    // Front axle fractions. Zero selects the original automatic bias.
    float TorqueFront=0, BrakeFront=0;
    // Axle-specific multipliers on the fitted suspension and aerodynamic kit.
    float SpringFront=1, SpringRear=1, DamperFront=1, DamperRear=1, WingFront=1, WingRear=1;
    EEngineProfile Engine=EEngineProfile::Standard;
};
struct FState;
struct FControls {
    // Positive axes steer right, pull the nose up, bank right and ascend.
    float Gas=0, Brake=0, Turn=0, Pitch=0, Roll=0, Lift=0;
    bool Handbrake=false, Boost=false, Special=false, Gear=false;
    bool Manual=false;
    int8 Shift=0; // Up +1, down −1. The gearbox latches each held request.
    float ShiftPulse=0;
    float KeyHold=0;
    bool HoldRoll=false; // Keep a requested bank through an aerial precision gate.
    void SampleTurn(float Keys,float Stick,const FSpec& V,const FState& S,float Assist,float Dt);
    void SampleShift(int32 Direction,float Dt)
    {
        // Keep a quick tap visible through a render frame with no fixed step,
        // and through more than one 60 Hz input sample on a client.
        if (!Manual) {Shift=0;ShiftPulse=0;return;}
        ShiftPulse=FMath::Max(0.f,ShiftPulse-Dt);
        if (Direction && Direction!=Shift)
        {
            Shift=Direction>0?1:-1;
            ShiftPulse=.055f;
        }
        else if (!Direction && ShiftPulse<=0) Shift=0;
    }
};
struct FGround {
    bool Hit=false;
    FVector Point=FVector::ZeroVector, Normal=FVector::UpVector, Tangent=FVector::ForwardVector;
    ESurface Surface=ESurface::Asphalt;
    float Grip=1, Boost=0, Gravity=1, Magnet=0;
    // Guided stunt frames keep a lane through twists. JumpRange is the
    // projected distance from a launch lip to the intended catch tray.
    float Guide=0, JumpRange=0, Offset=0;
    float Bowl=0; // Tern vert transition, normalized climb from flat to lip.
};
struct FWheel {
    // FL, FR, RL, RR. Travel is signed jounce (m). Spin is radians.
    // Load N, Speed tyre circumference m/s, Slip ratio, SlipAngle deg.
    float Compression=0, Slip=0, SlipAngle=0, Spin=0, Load=0, Travel=0;
    bool Contact=false;
    float Speed=0;
    float Deflection=0; // Signed lateral flex of the tyre carcass in metres.
    float Rut=0; // Signed surface displacement (m), positive where the tyre sinks.
};
struct FState {
    // World angular velocity in rad/s. Steering, lean and drift angle in degrees.
    FVector Pos=FVector::ZeroVector, Vel=FVector::ZeroVector, Omega=FVector::ZeroVector;
    FQuat Rot=FQuat::Identity;
    float Rpm=900, Torque=0, Steer=0, Speed=0, Accel=0, Lateral=0, Slip=0, Grip=1;
    float Boost=1, Damage=0, AirTime=0, Lean=0, GearDown=1;
    int32 Gear=1;
    bool Grounded=false, InWater=false, Stalled=false;
    FWheel Wheels[4];
    ESurface Surface=ESurface::Asphalt;
    bool Boosting=false, Engaged=false, GearRetracted=false;
    float Deployed=0, AbilityTime=0, Transition=0;
    // Fixed-step integrator memory. Copy with the pose when resimulating inputs.
    FVector Support=FVector::UpVector;
    float ShiftTime=0, ReverseTime=0, PadTime=0, PadPower=0, BoostWait=0;
    float Drift=0, CrashTime=0, Rotor=0, Trim=0, AirGravity=1;
    bool PrevSpecial=false, PrevGear=false, Initialized=false;
    FVector TrackTangent=FVector::ForwardVector;
    float Guide=0, JumpRange=0, JumpTime=0, JumpGravity=0;
    float TurretYaw=0; // Optional mounted weapon heading in local degrees.
    FVector Anchor=FVector::ZeroVector; // Grapple endpoint in world metres.
    int32 Tether=-1; // Racer index, or -1 for a fixed anchor.
    float CableLength=0;
    bool Pulled=false; // The line applied an impulse in this physics step.
    int8 TrickAxis=0; // Signed local axis, latched until the gesture is released.
    float TrickLeft=0, TrickRate=0, TrickCatch=0;
    bool Manual=false;
    int8 ShiftHeld=0, ShiftQueue=0;
    float Clutch=1, ShiftDenied=0;
    float PullUp=0; // Local terrain warning, 0–1, including an intentional dive.
    float RiderTurn=0; // Filtered handlebar intent for countersteering.
    FWheel Tandem[2]; // Second steering axle or rearmost bogie pair.
    float RiderJolt=0; // Remaining lateral impulse to catch, m/s.
    float RiderGrace=0;
    float HopCharge=0, Sprint=0; // Bicycle preload and timed pedal effort, 0..1.
    float PedalTime=1, ManualTime=0; // Seconds from last sprint stroke, balanced coast duration.
    bool PrevBoost=false;
    float BowlWall=0, BowlReturn=0; // Climb fraction and signed assisted turn duration (s).
    float HillHold=0; // Seconds of assisted brake hold after a hill stop.
    float Wake=0; // Fractional slipstream exposure behind another vehicle.
    float LaunchCharge=0, LaunchTime=0; // Grid staging level and remaining launch window (s).
    float Roughness=0; // Suspension vibration from loose surfaces, 0..1.
    FTyreSet Tyres;
    float CornerDamage[4]={}; // FL, FR, RL, RR. Paired axles share a corner.
    float MotorLoad=0, Pressure=0; // Combustion throttle and turbo spool, 0..1.
    float GearHold=0; // Remaining automatic ratio hold after throttle lift (s).
    float BrakeRelease=0, TorqueCut=0; // Smoothed fraction of requested force removed by ABS and TC.
    float Disc[4]={20,20,20,20}; // Brake rotor temperatures in degrees Celsius, FL FR RL RR.
    float Bend(int32 Corner) const
    {
        return Damage>.0001f?FMath::Clamp((CornerDamage[Corner]-.08f)/.92f,0.f,1.f):0.f;
    }
    // Derive the broken bead and driveline loads from the replicated
    // suspension damage. A replay has exactly the same failure thresholds
    // as a live contact even when it has no individual impact samples.
    float Puncture(int32 Corner) const
    {
        const float Leak=FMath::Clamp((Bend(Corner)-.575f)*3.08f,0.f,1.f);
        return Leak*Leak*(3.f-2.f*Leak);
    }
    float DriveHealth(const FSpec& V) const
    {
        if (Damage<=.0001f) return 1.f;
        if (V.Kind!=EKind::Car && V.Kind!=EKind::Amphibian) return 1.f-.58f*Damage;
        // A glancing blow mostly costs alignment. A strike spanning both
        // front rails loads the radiator support. A bent driven corner
        // also costs torque through its CV joint and differential.
        const float FL=Bend(0),FR=Bend(1),RL=Bend(2),RR=Bend(3);
        const float Front=.7f*FMath::Max(FL,FR)+.3f*FMath::Min(FL,FR);
        const float Rear=.7f*FMath::Max(RL,RR)+.3f*FMath::Min(RL,RR);
        const float Bias=V.Drive==EDrive::Rear?0.f:V.Drive==EDrive::Front?1.f:V.TorqueFront>0?V.TorqueFront:.48f;
        const float Drive=FMath::Lerp(Rear,Front,Bias);
        return FMath::Clamp(1.f-.27f*Damage-.28f*Front-.16f*Drive,.30f,1.f);
    }
    float RadiusScale(int32 Corner,bool Pneumatic=false) const
    {
        return 1.f-.05f*Bend(Corner)-(Pneumatic?.103f*Puncture(Corner):0.f);
    }
    float BentToe(int32 Corner) const {return -1.5f*Bend(Corner);}
    float BentCamber(int32 Corner) const {return -3.5f*Bend(Corner);}
    void Repair()
    {
        Damage=0;
        for (float& D:CornerDamage) D=0;
    }
    void CopyDamage(const FState& From,float Fraction=1.f)
    {
        const float Retain=FMath::Clamp(Fraction,0.f,1.f);
        Damage=From.Damage*Retain;
        for (int32 I=0;I<4;++I) CornerDamage[I]=Damage>.0001f?From.CornerDamage[I]*Retain:0.f;
    }
    // Contact in local vehicle metres. Use the existing total wear increment
    // once, then distribute the impulse across the nearest suspension mounts.
    void Impact(const FSpec& V,const FVector& Local,float Amount)
    {
        if (!(Amount>0) || !FMath::IsFinite(Amount)) return;
        if (Damage<=.0001f) Repair();
        Damage=FMath::Min(1.f,Damage+Amount);
        if (Local.ContainsNaN()) return;
        const float Front=FMath::Clamp(.5f+float(Local.X)/FMath::Max(V.Wheelbase,.25f),0.f,1.f);
        const bool Bike=V.Kind==EKind::Bike && V.Ability!=TEXT("sidecar");
        const float Right=Bike?.5f:FMath::Clamp(.5f+float(Local.Y)/FMath::Max(V.Width*.8f,.25f),0.f,1.f);
        const float Force=Amount*2.8f;
        for (int32 I=0;I<4;++I)
        {
            const float Axle=I<2?Front:1.f-Front;
            const float Side=(I&1)?Right:1.f-Right;
            CornerDamage[I]=FMath::Min(1.f,CornerDamage[I]+Force*Axle*Side);
        }
    }
};
struct FRules {
    float Gravity=1, Wet=0, Assist=1, Boost=1, Time=0, Water=0;
    bool Damage=false, TC=true, ABS=true;
    float TyreRate=0; // Endurance wear rate. Zero disables all tyre effects.
};
using FProbe = TFunctionRef<FGround(const FVector& Origin,const FVector& Down,float Range)>;
float Wave(const FVector& Point,float Time,float Wet=0);
void ReactToImpact(FState& S,const FSpec& V,const FVector& DeltaVelocity);
void Simulate(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,float Dt,FProbe Probe);
struct FSession;
void UpdateTethers(FSession& Game,float Dt);
void LoadFleet(TArray<FSpec>& Out);
FSpec TrailerSpec(int32 Style=0); // Unpowered semitrailer, 0 box, 1 flatbed, 2 tank.
bool SameClass(const FSpec& A,const FSpec& B);
}
