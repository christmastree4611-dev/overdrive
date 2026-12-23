// Overdrive | fixed-step vehicle dynamics, SI units throughout.
// Integrator state lives with each vehicle so prediction and rewinds need no
// hidden world history. The only environment dependency is the supplied probe.
#include "DriveTypes.h"
#include "DriveGrip.h"
#include "DriveLaunch.h"
#include "DrivePower.h"
#include "DriveTether.h"
#include <cmath>

namespace OD
{
float Wave(const FVector& Point, float Time, float Wet)
{
    const float X = float(Point.X), Y = float(Point.Y);
    return (1.f + 2.f*Wet) *
        (.126f*std::sin(.164f*X+.112f*Y-1.34f*Time) +
         .069f*std::sin(.269f*Y-.073f*X-1.82f*Time) +
         .038f*std::sin(.358f*X-.292f*Y-2.37f*Time));
}

namespace Dynamics
{
constexpr float G = 9.81f, Rad = .01745329252f, Deg = 57.29577951f;
static float Bound(float X, float A, float B) { return X<A ? A : (X>B ? B : X); }
static float Sat(float X) { return Bound(X,0,1); }
static float Sign(float X) { return X<0 ? -1.f : 1.f; }
static float Mix(float A,float B,float T) { return A+(B-A)*Sat(T); }
static float Blend(float Rate,float Dt) { return 1.f-std::exp(-Rate*Dt); }
static float Toward(float A,float B,float Delta) { return A+Bound(B-A,-Delta,Delta); }
static float Dot(const FVector& A,const FVector& B) { return float(FVector::DotProduct(A,B)); }
static FVector Cross(const FVector& A,const FVector& B) { return FVector::CrossProduct(A,B); }
static FVector InPlane(const FVector& X,const FVector& N) { return X-N*Dot(X,N); }
static FVector Unit(const FVector& X,const FVector& Fallback)
{
    return X.SizeSquared()>.000001 ? X.GetSafeNormal() : Fallback;
}
static FVector Horizontal(const FState& S)
{
    return Unit(InPlane(S.Rot.GetForwardVector(),FVector::UpVector),FVector::ForwardVector);
}
static void Rotate(FState& S,float Dt)
{
    const double W = S.Omega.Size();
    if (W>1.e-6) S.Rot = FQuat(S.Omega/W,W*Dt)*S.Rot;
    S.Rot.Normalize();
}
// Positive pitch raises the nose; positive bank lowers the right wing.
static void SetAttitude(FState& S,FVector Forward,float Pitch,float Bank)
{
    const FVector Side = Cross(FVector::UpVector,Forward);
    const float Heading = std::atan2(float(Forward.Y),float(Forward.X));
    S.Rot = FQuat(Side,-Pitch)*FQuat(Forward,-Bank)*FQuat(FVector::UpVector,Heading);
    S.Rot.Normalize();
}
static float BankOf(const FState& S)
{
    return std::atan2(-float(S.Rot.GetRightVector().Z),float(S.Rot.GetUpVector().Z));
}
static float PitchOf(const FState& S)
{
    return std::asin(Bound(float(S.Rot.GetForwardVector().Z),-1,1));
}
static float Rolling(ESurface Mat,bool Rally)
{
    switch(Mat)
    {
        case ESurface::Grass: return Rally?.52f:.89f;
        case ESurface::Gravel: return Rally?.27f:.54f;
        case ESurface::Dirt: return Rally?.27f:.61f;
        case ESurface::Sand: return Rally?.79f:1.46f;
        case ESurface::Snow: return Rally?.69f:1.16f;
        default: return .15f;
    }
}
static void HitDamage(FState& S,const FRules& Rules,float Hardness)
{
    if (Rules.Damage) S.Damage = Sat(S.Damage+Sat((Hardness-8.f)*.022f));
}
static bool Reverse(FState& S,const FControls& C,float U,float Dt,float Threshold=.55f)
{
    if (C.Gas>.05f || U>1.4f) S.ReverseTime=0;
    else if (C.Brake>.05f && U<Threshold) S.ReverseTime+=Dt;
    else if (U>-.35f) S.ReverseTime=0;
    return S.ReverseTime>.16f;
}
static void Pad(FState& S,const FGround& H)
{
    if (H.Boost!=0) { S.PadPower=H.Boost; S.PadTime=.78f; }
    S.AirGravity=H.Gravity;
}
static float Extra(const FState& S,const FRules& Rules,float Brake,float Motor=1.f)
{
    // Successive boost tiles extend the run. They must not keep adding the
    // same acceleration to a vehicle already travelling at aircraft speeds.
    // Firm service braking feathers the accelerator strip. Slowing strips
    // keep helping even at full pedal.
    const float PadScale=S.PadPower>0?Sat((74.f-S.Speed)/23.f)*Sat((1.f-Brake)/.67f):
        Sat(Dot(S.Vel,S.Rot.GetForwardVector())*.115f);
    return Rules.Boost*((S.Boosting?13.5f*Motor:0.f)+31.f*S.PadPower*PadScale*Sat(S.PadTime*2.3f));
}

// A button stroke stands in for a rider pushing out of the saddle. Holding
// the button still gives ordinary boost. A steady cadence extends each push
// into the next stroke and makes better use of the same energy reserve.
static bool PedalStroke(FState& S,const FControls& C,float Dt)
{
    const bool Pedalling=C.Gas>.34f && C.Brake<.18f && !C.Handbrake &&
        S.Gear>0 && S.Grounded && S.CrashTime<=0 && S.Boost>.035f;
    S.PedalTime=FMath::Min(S.PedalTime+Dt,1.f);
    if (C.Boost && !S.PrevBoost)
    {
        if (Pedalling && S.PedalTime>=.32f && S.PedalTime<=.75f)
        {
            const float Accuracy=Sat(1.f-std::abs(S.PedalTime-.50f)*3.7f);
            S.Sprint=Sat(S.Sprint+.22f+.25f*Accuracy);
        }
        else S.Sprint*=.42f;
        S.PedalTime=0;
    }
    S.PrevBoost=C.Boost;
    S.Sprint=Toward(S.Sprint,0,Dt*(!Pedalling?3.1f:S.PedalTime>.75f?2.4f:.15f));
    return C.Boost || (Pedalling && S.Sprint>.12f && S.PedalTime<.54f);
}

static void Grapple(FState& S,const FControls& C,bool Action,float Dt,FProbe Probe)
{
    if (S.Tether!=-1) return; // Racer or recovery yard anchor.
    if (Action && S.AbilityTime<=0)
    {
        const FVector Fairlead=Winch::Fairlead(S), Aim=Winch::Aim(S,C);
        // Try nearer points over gaps. Only solid terrain or a track surface
        // can take the load. A clear miss never attaches to empty space.
        for (float Range:{78.f,56.f,36.f})
        {
            const FVector Tip=Fairlead+Aim*Range;
            const FGround H=Probe(Tip+FVector::UpVector*11.,FVector::DownVector,32.f);
            if (!H.Hit || H.Surface==ESurface::Water) continue;
            Winch::Attach(S,H.Point+H.Normal*.12);
            break;
        }
    }
    Winch::Reel(S,C,Dt);
}

struct FEngine
{
    float Drive;       // total tractive demand divided by mass
    float Brake;       // service brake pedal
    float RollDrag;    // coast torque opposing movement
    bool Burnout;
};
static float GearStep(const FSpec& V)
{
    if (V.Gears<=1) return 1.f;
    float Range=Bound(1.65f+.56f*V.Gears,2.1f,6.8f);
    if (V.Ability==TEXT("bike"))
    {
        // A loaded cargo bike needs a larger climbing sprocket. Widen
        // the cassette without changing top gear or peak rider power.
        const float Push=.917f*.10472f*V.Redline*V.Ratio*Range*V.Torque/(V.TopSpeed*V.Mass);
        Range*=Bound(3.95f/FMath::Max(.1f,Push),1.f,2.f);
    }
    return std::pow(Range,1.f/(V.Gears-1));
}

static void ManualShift(FState& S,const FSpec& V,const FControls& C,float Dt,bool Road)
{
    S.Manual=Road && C.Manual && V.HasGearbox();
    if (!S.Manual)
    {
        S.ShiftHeld=S.ShiftQueue=0;
        S.ShiftDenied=0;
        S.Clutch=1;
        return;
    }
    S.ShiftDenied=Toward(S.ShiftDenied,0,Dt);
    S.ShiftTime=Toward(S.ShiftTime,0,Dt);
    // Accept one follow-up press during the clutch cycle. This runs every
    // fixed step, even if a wheel just left the road during the change.
    if (C.Shift && C.Shift!=S.ShiftHeld) S.ShiftQueue=C.Shift>0?1:-1;
    S.ShiftHeld=C.Shift;
    if (!S.ShiftQueue || S.ShiftTime>0) return;
    const int32 Next=S.Gear+S.ShiftQueue;
    S.ShiftQueue=0;
    if (S.Gear<1 || Next<1 || Next>V.Gears) return;
    const float Axial=std::abs(Dot(S.Vel,S.Rot.GetForwardVector()));
    const float Speed=S.Grounded?Axial:float(S.Vel.Size2D());
    const float Match=Speed*V.Ratio/V.TopSpeed*std::pow(GearStep(V),float(V.Gears-Next));
    const bool Down=Next<S.Gear;
    // Use road speed for protection. A locked rear axle under braking
    // should not allow a gear that would over-rev when the tyres grip.
    if (Down && Match>.992f)
    {
        S.ShiftDenied=.53f;
        return;
    }
    S.ShiftDenied=0;
    S.ShiftTime=Down?.145f:.118f;
    S.Clutch=0;
    S.Gear=Next;
    const float Blip=Down?.034f:0.f;
    S.Rpm=Mix(S.Rpm,V.Redline*Bound(Match+Blip,.13f,1.f),Down?.65f:.37f);
}

// The final drive is folded into the engine radians per metre. Choosing the
// highest ratio from top speed and redline keeps tyre swaps and tuning coherent.
static FEngine Transmission(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,
                            float U,float Grade,bool Rally,float Dt)
{
    const bool EV=GridLaunch::Electric(V);
    const bool Bicycle=V.Ability==TEXT("bike");
    const bool Pedals=Bicycle || V.Body==TEXT("ebike");
    const auto Profile=EV || Pedals?EEngineProfile::Standard:V.Engine;
    const auto& Band=Powertrain::Band(Profile);
    const bool Park=C.Handbrake && S.Gear>0 && std::abs(U)<2.f;
    if (Park) S.ReverseTime=0;
    const bool Back=!Park && Reverse(S,C,U,Dt,.55f+.47f*Sat(-Grade*5.f));
    const bool Burnout=C.Gas>.62f && C.Brake>.56f && U>-.35f && U<8 && !Pedals;
    // A forward request while reversing applies the service brake first.
    // Engaging first gear against a moving axle would spin away the grip.
    // On an incline the tyre model can settle into a slow rollback under
    // braking. Allow clutch take-up in that range so the engine can pull
    // the vehicle through zero. A normal direction change still brakes first.
    const bool StopReverse=U<-.3f-.72f*Sat(Grade*5.f) && C.Gas>.03f && !Burnout;
    const float Brake=Back?0.f:(StopReverse?C.Gas:C.Brake);
    const float Throttle=Back?C.Brake:StopReverse?0.f:C.Gas;
    const float Top=V.TopSpeed, Red=V.Redline;
    const int32 Count=V.Gears;
    const float Step=GearStep(V);
    const float Final=.10472f*Red*V.Ratio/Top;
    int32 Gear=Back?-1:int32(Bound(float(S.Gear),1,float(Count)));
    float Ratio=Back?Red*.10472f/Bound(Top*.185f,4.6f,13.9f):Final*std::pow(Step,float(Count-Gear));
    const float Front=.5f*(S.Wheels[0].Speed+S.Wheels[1].Speed);
    const float Rear=V.Ability==TEXT("sidecar")?S.Wheels[2].Speed:.5f*(S.Wheels[2].Speed+S.Wheels[3].Speed);
    // The clutch disengages when the car rolls against the selected gear.
    // A hill rollback must not raise RPM, trigger the limiter or shift up.
    const float Driven=V.Drive==EDrive::Front?Front:V.Drive==EDrive::Rear?Rear:.5f*(Front+Rear);
    const float RoadSpeed=FMath::Max(0.f,Back?-U:U);
    const float Axle=Mix(RoadSpeed,FMath::Max(0.f,Back?-Driven:Driven),Burnout?1.f:.67f);
    // Belt variator on the sled. Under load, hold the engine near its broad
    // torque peak until the pulleys run out of travel.
    if (!Back && V.Ability==TEXT("sled"))
    {
        const float Aim=Mix(.29f,.76f,Throttle)*Red*.10472f;
        Ratio=Bound(Aim/FMath::Max(Axle,1.f),Final,Final*3.65f);
    }
    if (!S.Manual) S.ShiftTime=Toward(S.ShiftTime,0,Dt);
    const bool Automatic=!S.Manual && !Back && !StopReverse && Count>1 && !Pedals;
    if (!Automatic) S.GearHold=0;
    else if (Throttle>.68f || Brake>.2f || C.Handbrake)
        S.GearHold=Profile==EEngineProfile::Race?.46f:Profile==EEngineProfile::Diesel?.26f:.34f;
    else S.GearHold=Toward(S.GearHold,0,Dt);
    if (!S.Manual && !Back && !StopReverse && S.ShiftTime<=0 && S.Grounded)
    {
        // Road speed and shaft speed can diverge under wheelspin. Limit
        // how far a spinning tyre can lead the shift, so a tyre regaining
        // grip won't immediately request the previous gear.
        const float Scale=Ratio*9.5493f/Red;
        const float Road=RoadSpeed*Scale;
        const float RevUp=FMath::Min(Axle*Scale,Road*1.084f);
        // Stay in a shorter ratio on a descent with the throttle lifted.
        // Leave room between both shift thresholds as the slope changes.
        const float Hold=EV || Pedals?0.f:Sat((-Grade-.04f)*8.3f)*Sat((.38f-Throttle)*3.7f);
        // A short lift at turn-in is not a request for a cruising gear.
        // Keep the engine coupled on the approach, then relax the hold as
        // the car straightens. A full throttle upshift is always available.
        const float Corner=Automatic?Sat((std::abs(S.Lateral)-2.8f)*.28f):0.f;
        const float Delay=FMath::Max(Sat(S.GearHold*12.f),Corner)*Sat((.82f-Throttle)*5.f);
        const float Threshold=Mix(Mix(.68f,.972f,Throttle),.96f,Hold);
        const float ShiftAt=FMath::Max(Threshold,Mix(.68f,.945f,Delay));
        const float KickDown=Mix(Mix(.48f,Bicycle?.64f:Band.Kick,Throttle),.641f,Hold);
        bool Next=Gear<Count && !Burnout && RevUp>ShiftAt && (Brake<.06f || Road>1.035f);
        if (Next && Grade>.025f && Throttle>.05f && Road<1.035f)
        {
            // A taller ratio must still be able to sustain the climb.
            const float Resistance=G*Grade*Rules.Gravity+Rolling(S.Surface,Rally);
            const float Available=Powertrain::TorqueAt(V,Red*RevUp/Step,EV)*Ratio/Step*.917f*Throttle/V.Mass;
            if (Available<Resistance*1.025f) Next=false;
        }
        if (Next)
        {
            ++Gear;
            Ratio/=Step;
            S.ShiftTime=Bicycle?.07f:.127f*Band.Shift;
        }
        else if (Gear>1 && FMath::Max(Road,Axle*Scale)*Step<KickDown)
        {
            --Gear;
            Ratio*=Step;
            S.ShiftTime=Bicycle?.065f:.095f*Band.Shift;
        }
    }
    S.Gear=Gear;
    const float Idle=EV || Bicycle?0.f:Bound(.12f*Red,290,1450);
    const bool Loader=V.Ability==TEXT("dozer");
    const float Pivot=(Loader || V.Ability==TEXT("tank"))?.73f*std::abs(C.Turn):0.f;
    const float Pump=Loader && S.Deployed>0 && S.Deployed<1?(S.Engaged?.84f:.37f):0.f;
    // When the clutch closes, the unloaded motor falls towards shaft
    // speed. A matched launch transfers more of the flywheel energy. High
    // revs still have to come down through the power-limited region.
    const float Stage=Gear==1 && !Burnout && Brake<.04f && !Park?
        S.LaunchTime*Sat(Throttle*2.f)*Sat(1.3f-RoadSpeed*.105f):0.f;
    const float Match=Stage>0?GridLaunch::Match(S,V):0.f;
    const float Takeup=EV?0.f:Mix(Idle,Band.Takeup*Red,Bound(Throttle,FMath::Max(Pivot,Pump),1.f));
    const float Clutch=!EV && Stage>0?Mix(Takeup,Red*S.LaunchCharge,Sat((Stage-.35f)*1.54f)):Takeup;
    const float Target=Bound(Axle*Ratio*9.5493f,Clutch,Red*1.015f);
    // A freewheel lets the pedals stop while the rear tyre keeps rolling.
    // On the next stroke the crank must catch the sprocket before applying
    // power. Evaluate the torque curve at that speed, even mid-stroke.
    const bool Stroke=Pedals && !Back && Throttle>.015f;
    const float Cadence=Stroke?Target*Sat(Axle*1.25f):0.f;
    if (Pedals)
    {
        S.Rpm=Mix(FMath::Min(S.Rpm,Red),Cadence,Blend(Stroke?12.f:15.f,Dt));
        if (!Stroke && S.Rpm<.002f*Red) S.Rpm=0;
    }
    else S.Rpm=Mix(S.Rpm,Target,Blend(S.ShiftTime>0?FMath::Max(26.f,Band.Spin):Band.Spin,Dt));
    const float Shaft=Pedals?Target:S.Rpm;
    const float X=Sat(Shaft/Red);
    const float Reserve=Stage*Sat((S.LaunchCharge-.15f)*3.1f)*(.065f+.225f*Match);
    float Torque=Powertrain::TorqueAt(V,Shaft,EV);
    if (Stage>0)
    {
        // A slipping clutch supports the low-speed wheel demand while the
        // flywheel spins down. This matters on a tall kart or utility ratio.
        const float Coupled=FMath::Max(Takeup,Axle*Ratio*9.5493f);
        Torque=FMath::Max(Torque,Powertrain::TorqueAt(V,Coupled,EV))+V.Torque*Reserve;
    }
    // A very short first gear can cross the limiter before the filtered RPM
    // display catches up. Cut drive on coupled axle speed in that case.
    const float Rev=S.Manual?FMath::Max(X,RoadSpeed*Ratio*9.5493f/Red):X;
    const float Limiter=1.f-Sat((Rev-.984f)*62.5f);
    float ClutchGrip=Mix(1,.28f,Sat(S.ShiftTime*13));
    if (S.Manual)
    {
        // The assisted clutch bites progressively from rest and locks at
        // running speed. A high-gear launch is possible with less wheel torque.
        const float Sync=Sat((Axle*Ratio*9.5493f/Red-.08f)*3.45f);
        const float Bite=Back || EV?1.f:Sat(Throttle*2.4f)*(.46f+.4f/Gear+.14f*Match*Stage);
        const float TargetGrip=Mix(Bite,1.f,Sync)*Sat(1.f-S.ShiftTime/.092f);
        S.Clutch=Toward(S.Clutch,TargetGrip,Dt*(S.Clutch<TargetGrip?11.f+12.f*Match*Stage:17.f));
        ClutchGrip=S.Clutch;
    }
    const float LoadRequest=Powertrain::Request(S,Profile,X,Throttle,Dt);
    S.Torque=Pedals && Back?0.f:LoadRequest*Torque*Limiter*ClutchGrip*(Rules.Damage?S.DriveHealth(V):1.f);
    if (Pedals && S.Boosting && !Back) S.Torque*=1.f+.32f*S.Sprint;
    const float Demand=S.Torque*Ratio*.917f/V.Mass;
    float Coast=EV?Mix(.35f,2.15f,X):Mix(.35f,2.35f,X*X);
    if (Pedals) Coast=U<0?1.68f:0.f;
    else if (!Back && U>0 && Throttle<.4f && Brake<.95f)
    {
        // Blend into the existing brake pedal response. Electric motors
        // have a finite regenerative power limit. A combustion engine
        // resists the wheels more strongly through a reduction gear.
        const float Load=Sat((U-1.f)*.16f)*(1.f-Sat(Brake*1.11f))*Sat((.4f-Throttle)*3.25f);
        if (EV)
        {
            const float Limit=V.Power*287.f/(V.Mass*FMath::Max(8.f,U));
            const float Recovery=FMath::Min(1.17f*V.Brake,Limit);
            Coast=Mix(Coast,.38f+Recovery,Load);
        }
        else if (V.HasGearbox())
        {
            const float Reduction=Bound(Ratio/Final,1.f,6.f);
            const float Compression=Bound(.021f*V.Torque*Ratio/V.Mass+.085f*(Reduction-1.f),.1f,.82f);
            Coast+=Compression*Load*Sat((X-.24f)*3.f);
        }
    }
    if (!Back) Coast*=Band.Overrun;
    if (S.Manual) Coast*=S.Clutch;
    // A rider backs a bicycle up with their feet. Cadence and the selected
    // sprocket have no bearing on walking speed, including on cargo bikes.
    const float ReverseDrive=Pedals?Throttle*Bound((1.81f+U)*2.1f,0,2.6f):
        Bound(.56f*Demand,0,6.4f*Throttle);
    return {Back?-ReverseDrive:Demand,Brake,Coast*(1.f-Throttle),Burnout};
}

struct FPatch
{
    FGround Hit;
    FVector Base=FVector::ZeroVector;
    float X=0, Y=0, Gap=0, NormalLoad=0, Drive=0, Mu=0, SurfaceGrip=0;
    float Bend=0, Flat=0, Camber=0, Toe=0, RadiusScale=1, Pressure=0;
    bool Touch=false;
};

// Keep the main wheel indices stable for telemetry. Each extra tyre has
// independent suspension and angular speed, sharing load on the paired axle.
struct FAxles
{
    bool Tandem, Bogie;
    explicit FAxles(const FSpec& V):Tandem(V.Ability==TEXT("tandem")),Bogie(V.Ability==TEXT("bogie")) {}
    int32 Count() const {return Tandem || Bogie?6:4;}
    bool Front(int32 I) const {return I<2 || (I>=4 && Tandem);}
    int32 Corner(int32 I) const {return I<4?I:Tandem?I-4:I-2;}
    bool Paired(int32 I) const {return Front(I)?Tandem:Bogie;}
};
static FWheel& Tyre(FState& S,int32 I) { return I<4?S.Wheels[I]:S.Tandem[I-4]; }
constexpr float TandemRadius=.212f;
constexpr float TandemOffset=.309f;

// Irregular surface displacement under a loaded wheel. Use coordinates
// fixed to the ground so the rear axle crosses the same ridges as the front.
static float RutHeight(const FGround& H,const FTyreProfile& Tyres,float Speed,float Wet,
                       float Pressure,float Spin,float Travel)
{
    float Sink, Ridge, Grain;
    switch (H.Surface)
    {
        case ESurface::Gravel: Sink=.006f;Ridge=.013f;Grain=1.37f;break;
        case ESurface::Dirt:   Sink=.005f;Ridge=.009f;Grain=1.11f;break;
        case ESurface::Grass:  Sink=.004f;Ridge=.008f;Grain=.97f;break;
        case ESurface::Sand:   Sink=.014f;Ridge=.010f;Grain=.84f;break;
        case ESurface::Snow:   Sink=.012f;Ridge=.008f;Grain=.75f;break;
        default: return 0.f;
    }
    const float X=float(H.Point.X),Y=float(H.Point.Y),Z=float(H.Point.Z);
    const float A=Grain*(1.83f*X+.71f*Y+.31f*Z);
    const float B=Grain*(1.27f*Y-.92f*X+.67f*Z);
    const float Wash=.52f*std::sin(A)+.32f*std::sin(B)+.16f*std::sin(A*2.37f-B);
    const float Spread=Tyres.Skis || Tyres.Tracks?.67f:Tyres.Rally?.87f:1.f;
    const float Pack=Bound(.88f+.12f*Pressure+.16f*Spin+.1f*Wet,.82f,1.32f);
    // A short-travel racing strut cannot afford the same excursion as
    // a long-travel damper. At speed the footprint bridges narrow ridges.
    const float Ripple=Ridge*Wash/(1.f+.008f*Speed);
    const float Stop=FMath::Min(.023f,Travel*.113f);
    return Bound((Sink*Pack+Ripple)*Spread,-Stop,Stop);
}

static float Abrasion(ESurface Material)
{
    switch (Material)
    {
        case ESurface::Ice: return .18f;
        case ESurface::Snow:
        case ESurface::Grass: return .41f;
        case ESurface::Sand: return .62f;
        case ESurface::Dirt: return .74f;
        case ESurface::Gravel: return 1.08f;
        default: return 1.f;
    }
}

// The two contact patches share a differential. Anticipate a loaded outer
// wheel and bias the clutch towards the side with remaining traction if the
// light or slippery tyre starts to saturate. Keep the two reactions equal
// and opposite. Only traction control is allowed to cut the combined drive.
static void DriveAxle(FPatch& Left,FPatch& Right,float Demand,float Lock,float DeltaSpeed,
                      float Coupling,float Yaw,bool Traction)
{
    const float CapL=Left.NormalLoad*Left.Mu, CapR=Right.NormalLoad*Right.Mu;
    const float Least=FMath::Min(CapL,CapR);
    const float Nominal=(Left.NormalLoad-Right.NormalLoad)/(.0001f+Left.NormalLoad+Right.NormalLoad);
    const float Capacity=(CapL-CapR)/(.0001f+CapL+CapR);
    const float Half=.5f*Demand;
    const float Feed=Half*Mix(Nominal,Capacity,Sat((std::abs(Half)-Least)*1.5f));
    // Subtract the speed difference due to turning before reacting to
    // wheelspin. A tightly set pack resists some of the natural difference.
    const float Excess=DeltaSpeed+Yaw*(Right.Y-Left.Y)*(1.f-.14f*Lock);
    const float Pressure=Lock*std::abs(Half);
    const float Clutch=Bound((Feed+Excess*Coupling*.76f)*Lock,-Pressure,Pressure);
    Left.Drive=Half+Clutch;
    Right.Drive=Half-Clutch;
    if (Traction)
    {
        // An open diff can only send its stronger side the torque that
        // the weaker side can sustain. Locking raises that limit.
        const float Limit=Least*.97f+2.f*Pressure;
        Left.Drive=Bound(Left.Drive,-Limit,Limit);
        Right.Drive=Bound(Right.Drive,-Limit,Limit);
    }
}

static void RollCrash(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,
                      const FGround& Hit,float Dt)
{
    const FVector H=Horizontal(S);
    const float Ease=Blend(3,Dt);
    S.Vel-=S.Vel*Ease;
    S.Vel.Z-=Rules.Gravity*G*Dt;
    if (Hit.Hit && Hit.Surface!=ESurface::Water)
    {
        const double Roof=V.Height*.4f*(1.f-float(S.Rot.GetUpVector().Z));
        const double Axle=V.Kind==EKind::Bike?V.Wheelbase*.45*std::abs(S.Rot.GetForwardVector().Z):0.;
        const double Floor=Hit.Point.Z+FMath::Max(Roof,Axle);
        if (S.Pos.Z<Floor)
        {
            S.Pos.Z=Floor;
            if (S.Vel.Z<0) S.Vel.Z*=-.13;
        }
    }
    S.Pos+=S.Vel*Dt;
    S.Omega*=1.f-Blend(1.2f,Dt);
    if (S.CrashTime>.61f) Rotate(S,Dt);
    else
    {
        const float Recover=Sat(Dt/(S.CrashTime+.0001f)*(1.f+std::abs(C.Turn)));
        S.Rot=FQuat::Slerp(S.Rot,FQuat(FVector::UpVector,std::atan2(H.Y,H.X)),Recover);
        S.Omega=FVector::ZeroVector;
    }
    S.CrashTime=Toward(S.CrashTime,0,Dt);
    S.AirTime=0;
    S.Grounded=false;
    S.Lean=0;
    S.RiderJolt=0;
}
static float HangTime(const FState& S,const FRules& Rules,FProbe Probe)
{
    if (S.JumpTime>0) return S.JumpTime-.28f;
    const FVector Up=FVector::UpVector;
    const FVector Ahead=S.Pos+InPlane(S.Vel,Up)*.46+Up*2.7;
    const FGround H=Probe(Ahead,-Up,88.f);
    if (!H.Hit) return 2.f;
    const float Height=FMath::Max(0.f,float(S.Pos.Z-H.Point.Z));
    const float Gravity=FMath::Max(G*Rules.Gravity*S.AirGravity,.1f);
    const float VZ=float(S.Vel.Z);
    return (VZ+std::sqrt(VZ*VZ+2*Gravity*Height))/Gravity;
}

// Airborne handbrake + direction requests one revolution about the dominant
// local axis. Limit angular acceleration, then brake over the remaining arc.
// A second input can start a different trick on a long jump.
static bool AirTrick(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,float Dt,FProbe Probe)
{
    const float Axes[]={C.Roll,C.Pitch,C.Turn};
    int8 Request=0;
    if (C.Handbrake)
    {
        float Magnitude=.46f;
        for (int8 I=0;I<3;++I)
            if (std::abs(Axes[I])>Magnitude)
            {
                Request=Axes[I]>0?I+1:-I-1;
                Magnitude=std::abs(Axes[I]);
            }
    }
    if (S.TrickLeft<=0 && !Request) S.TrickAxis=0;
    if (S.TrickLeft<=0 && Request && Request!=S.TrickAxis && S.AirTime>.018f)
    {
        S.TrickAxis=Request;
        S.TrickRate=0;
        const float Time=HangTime(S,Rules,Probe);
        if (Time>.55f)
        {
            const float Inertia=V.Kind==EKind::Bike?.78f:V.Mass>4300?1.12f:.94f;
            const float PitchTime=std::abs(Request)==2?.655f+.096f*V.Wheelbase:0.f;
            const float Duration=Bound(Time-.19f,.45f,FMath::Max(Inertia,PitchTime));
            S.TrickLeft=UE_TWO_PI;
            S.TrickRate=UE_TWO_PI/(Duration*.82f);
        }
    }
    if (S.TrickLeft<=0)
    {
        if (Request && S.TrickRate>0) S.TrickCatch=.22f;
        return false;
    }
    const int AxisId=std::abs(S.TrickAxis);
    const FVector Body=AxisId==1?-S.Rot.GetForwardVector():AxisId==2?-S.Rot.GetRightVector():S.Rot.GetUpVector();
    const FVector Axis=S.TrickAxis>0?Body:-Body;
    const float Accel=.725f*S.TrickRate*S.TrickRate;
    const float Target=FMath::Min(S.TrickRate,std::sqrt(2*Accel*S.TrickLeft));
    const float Rate=Toward(FMath::Max(0.f,Dot(S.Omega,Axis)),Target,Accel*Dt);
    const float Turn=FMath::Min(S.TrickLeft,Rate*Dt);
    S.TrickLeft-=Turn;
    S.Omega=Axis*(Turn/Dt);
    S.TrickCatch=.22f;
    return true;
}

// A rider leaving the marked vert wall can release the pedals to carve
// back in. The final push redirects horizontal speed into the air. Curve
// back towards the lip under a small inward acceleration, keeping gravity
// and the actual touchdown entirely under the normal contact solver.
static void LeaveBowl(FState& S,const FControls& C,const FRules& Rules)
{
    S.BowlReturn=0;
    if (S.BowlWall<.86f || Rules.Assist<.58f || S.Vel.Z<3.6 ||
        (C.Gas>.31f && C.Brake<.15f) || C.Boost || C.Handbrake) return;
    const FVector In=S.Support.GetSafeNormal2D();
    const FVector Side=Cross(In,FVector::UpVector);
    const float Across=Dot(S.Vel,Side);
    if (std::abs(Across)>S.Vel.Z*.65f || Dot(S.Vel,In)>0) return;
    const float Rise=float(S.Vel.Size())*.975f;
    const float Duration=2.f*Rise/FMath::Max(2.5f,G*Rules.Gravity*S.AirGravity);
    // The coping curves away from a straight lateral path. Steer enough of
    // that momentum back up the wall to stay over the lip on long flights.
    const float Limit=2.4f/Duration;
    S.Vel=FVector::UpVector*Rise-In*(.20f*Rise)+Side*Bound(.28f*Across,-Limit,Limit);
    S.BowlReturn=Sign(std::abs(C.Turn)>.14f?C.Turn:Across)*Duration;
}

static void TurnInBowl(FState& S,const FControls& C,float Falling,float Dt,bool Automatic)
{
    const float Duration=std::abs(S.BowlReturn);
    const FVector In=S.Support.GetSafeNormal2D();
    const float Inward=.20f*Falling+.90f/(Duration*Duration);
    const float Fraction=Sat(S.AirTime/Duration);
    if (Automatic)
    {
        // At the apex, level the frame through a half turn. Point the
        // front tyre down the wall before the suspension takes the load.
        const float X=Sat((Fraction-.045f)*1.12f);
        const float Progress=X*X*(3.f-2.f*X);
        const float Direction=Sign(S.BowlReturn);
        const float Heading=std::atan2(float(-In.Y),float(-In.X))+Direction*UE_PI*Progress;
        // First contact is below the coping, where the transition is less
        // steep. Faster launches carry the rider closer to the top.
        const float CatchPitch=Bound(.98f+.035f*Duration,1.f,1.145f);
        const float Pitch=Mix(1.315f,-CatchPitch,.5f-.5f*std::cos(UE_PI*Progress));
        const FQuat Aim=FQuat(FVector::UpVector,Heading)*FQuat(FVector::RightVector,-Pitch);
        const FQuat Delta=Aim*S.Rot.Inverse();
        const FVector Desired=FVector(Delta.X,Delta.Y,Delta.Z)*(34.f*Sign(float(Delta.W)));
        S.Omega+=(Desired-S.Omega)*Blend(28.f,Dt);
        S.Lean=Mix(S.Lean,(Direction*13.f+C.Turn*8.f)*std::sin(UE_PI*Progress),Blend(8.f,Dt));
    }
    S.Vel+=In*(Inward*Dt);
}

static void FreeFall(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,
                     float Dt,float ExtraForce,FProbe Probe)
{
    const FVector U=S.Rot.GetUpVector(), F=S.Rot.GetForwardVector(), R=S.Rot.GetRightVector();
    const bool Rider=V.Kind==EKind::Bike && V.Ability!=TEXT("sidecar") &&
        V.Ability!=TEXT("snowbike") && V.Ability!=TEXT("monowheel");
    if (Rider && S.Grounded) LeaveBowl(S,C,Rules);
    if (S.Grounded && S.JumpRange>0 && Dot(S.Vel,S.TrackTangent)>10 && S.Vel.Z>1)
    {
        // Solve a ballistic arc from the true takeoff velocity, aiming for the
        // downslope of the receiving tray. Slow cars get extra hang time;
        // fast ones use downward thrust so the next gate remains reachable.
        const float Along=Dot(S.Vel,Unit(InPlane(S.TrackTangent,FVector::UpVector),F));
        const float FlightTime=S.JumpRange/Bound(Along,12.f,220.f);
        const float Drop=.061f*S.JumpRange;
        const float Needed=2.f*(float(S.Vel.Z)*FlightTime+Drop)/(FlightTime*FlightTime);
        S.JumpTime=FlightTime+.28f;
        S.JumpGravity=Mix(G*Rules.Gravity,Bound(Needed,2.5f,195),Rules.Assist);
        S.PadTime=0;
    }
    S.JumpRange=0;
    S.Guide=0;
    S.Grounded=false;
    S.AirTime+=Dt;
    const float Falling=S.JumpTime>0?S.JumpGravity:G*Rules.Gravity*S.AirGravity;
    S.Vel.Z-=Falling*Dt;
    S.JumpTime=Toward(S.JumpTime,0,Dt);
    const float Chute=V.Ability==TEXT("chute")?S.Deployed:0.f;
    S.Vel+=F*(ExtraForce*Dt);
    S.Vel*=1.f-Dt*(.003f*V.Drag+Chute*.87f);
    const float Authority=V.Kind==EKind::Bike?3.4f:2.65f;
    const bool Spinning=AirTrick(S,V,C,Rules,Dt,Probe);
    const bool Catching=S.TrickCatch>0;
    const bool Trick=!Catching && std::abs(C.Pitch)+std::abs(C.Roll)>.09f;
    if (S.BowlReturn && (S.AirTime>std::abs(S.BowlReturn)+.51f || C.Boost)) S.BowlReturn=0;
    const bool Turning=S.BowlReturn && !Spinning && !Trick;
    if (S.BowlReturn) TurnInBowl(S,C,Falling,Dt,Turning);
    float YawCommand=Catching?0.f:C.Turn*1.2f;
    if (!Spinning && !Trick && S.Vel.SizeSquared2D()>36 && F.Z<.8)
    {
        // A short hop while holding steering should land near the direction
        // of travel. A deliberate roll, pitch or prolonged spin has full range.
        const float Angle=std::atan2(Dot(S.Vel,R),Dot(S.Vel,F));
        const float Assist=Sat(Rules.Assist)*Sat(2.4f-1.5f*S.AirTime)*Sat(3.f-std::abs(Angle));
        YawCommand=Mix(YawCommand,Bound(YawCommand+Angle*3.3f,-1.8f,1.8f),Assist);
    }
    const FVector Desired=U*YawCommand-(F*C.Roll+R*C.Pitch)*(Catching?0.f:Authority);
    if (!Spinning && !Turning) S.Omega+=(Desired-S.Omega)*Blend(Catching?15.f:4.3f,Dt);
    if (!Spinning && !Trick && !Turning && S.AirTime>.09f)
    {
        // Bias toward the landing attitude, keeping complete manual authority.
        const bool Jump=S.JumpTime>0;
        const float Slope=Jump?float(-S.Vel.Z+.18*S.JumpGravity)/Bound(S.Speed,10,250):float(-S.Vel.Z*.018);
        FVector Target=Unit(FVector::UpVector+Horizontal(S)*Bound(Slope,-.20f,.31f),FVector::UpVector);
        bool Approach=Jump;
        const bool Balance=Rider && !Jump && !Catching;
        if (Balance)
        {
            // Carry the takeoff angle over the crest, then follow the arc.
            // Spinning up the rear wheel raises the nose. The brake dips it.
            const float Arc=std::atan2(float(S.Vel.Z),FMath::Max(6.f,float(S.Vel.Size2D())));
            const float Drive=V.Pedals()?0.f:.044f*C.Gas;
            const float Lift=Bound(.68f*Arc+Drive-.16f*C.Brake,-.66f,.74f);
            Target=Unit(FVector::UpVector-Horizontal(S)*std::tan(Lift),FVector::UpVector);
        }
        if (Jump && S.JumpTime<.62f && S.Vel.Z<0)
        {
            // The tray levels off before its exit. A fast car can clear the
            // down-slope entirely, so use the normal at predicted touchdown.
            const FVector Up=FVector::UpVector;
            const FVector Ahead=S.Pos+InPlane(S.Vel,Up)*Bound(S.JumpTime-.24f,.01f,.38f)+Up*2.7;
            const FGround Deck=Probe(Ahead,-Up,36.f);
            if (Deck.Hit && Deck.Guide>0 && Deck.Normal.Z>.38) Target=Deck.Normal;
        }
        else if (!Jump && S.Vel.Z<-.8 && Rules.Assist>0)
        {
            const FVector Up=FVector::UpVector;
            const FVector Ahead=S.Pos+InPlane(S.Vel,Up)*(Balance?.32:.24)+Up*.7;
            const FGround Catch=Probe(Ahead,-Up,Bound(1.6f-float(S.Vel.Z)*.44f,2,18));
            if (Catch.Hit && Catch.Normal.Z>.38 && Catch.Surface!=ESurface::Water)
            {
                const float Weight=Balance?Sat((float(-S.Vel.Z)*.39f+.68f-float(S.Pos.Z-Catch.Point.Z))/
                    (.6f-.18f*float(S.Vel.Z))):1.f;
                Target=Balance?Unit(Target+(Catch.Normal-Target)*Weight,Catch.Normal):Catch.Normal;
                Approach=true;
            }
        }
        if (Approach || Balance)
            S.Omega-=InPlane(S.Omega,U)*Blend(Approach?(Catching?15.f:9.f):2.65f,Dt);
        S.Omega+=Cross(U,Target)*((Approach?(Catching?254.f:Balance?75.f:57.f):Balance?17.f:9.f)*Dt*Rules.Assist);
    }
    Rotate(S,Dt);
    // Pos locates the axle datum. Rotate it around the airborne centre of
    // mass so a long vehicle does not pivot through its own contact patch.
    if (Spinning) S.Pos+=(U-S.Rot.GetUpVector())*V.ComHeight;
    S.Pos+=S.Vel*Dt;
    if (!Turning) S.Lean=Mix(S.Lean,Rider && !Catching?C.Turn*18.f:0,Blend(5,Dt));
    if (Rider) S.Steer=Mix(S.Steer,C.Turn*V.Steer*.55f,Blend(9.f,Dt));
    S.RiderJolt=Toward(S.RiderJolt,0,10.f*Dt);
    // A sprung wheel unloads on takeoff. Let the motor flare and fall back
    // toward idle if the driver lifts before the landing.
    const bool Staging=S.LaunchTime>.78f && S.Speed<2.2f;
    if (V.Pedals()) S.Rpm=Mix(S.Rpm,V.Redline*C.Gas*.83f,Blend(5.f,Dt));
    else if (!Staging) S.Rpm=Mix(S.Rpm,V.Redline*Mix(.14f,.98f,C.Gas),Blend(C.Gas>.2f?3.4f:1.9f,Dt));
    S.Torque=V.Torque*C.Gas*.2f;
    const FAxles Axles(V);
    const bool Skis=V.Ability==TEXT("sled") || V.Ability==TEXT("snowbike");
    const bool Mono=V.Ability==TEXT("monowheel");
    const bool IceSail=V.Ability==TEXT("icesail");
    for (int32 I=0;I<Axles.Count();I++)
    {
        FWheel& W=Tyre(S,I);
        W.Contact=false;
        W.Load=0;
        W.Deflection=0;
        W.Slip=W.SlipAngle=0;
        W.Travel=Mix(W.Travel,-V.Travel*.48f,Blend(12,Dt));
        W.Compression=0;
        const bool Driven=Mono || (Axles.Front(I)?V.Drive!=EDrive::Rear:V.Drive!=EDrive::Front);
        W.Speed=Toward(W.Speed,!Staging && Driven && C.Gas>.1f?V.TopSpeed*C.Gas:0,
                       Dt*(C.Brake>.1f?100.f:Driven?9.f:1.2f));
        if (!IceSail && (!Skis || !Axles.Front(I)))
        {
            const float Radius=Axles.Tandem && Axles.Front(I)?TandemRadius:
                I>=2 && V.Ability==TEXT("combine")?.607f:V.WheelRadius;
            W.Spin+=W.Speed*Dt/(Rules.Damage?Radius*S.RadiusScale(Axles.Corner(I),V.Kind!=EKind::Bike&&V.HasTyres()):Radius);
        }
    }
}

struct FSailForce {float Drive, Side, Heel;};
static FSailForce Sail(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,
                       FVector Forward,FVector Right,float Throttle,float Dt);

static void Land(FState& S,const FSpec& V,FControls C,const FRules& Rules,float Dt,
                 FProbe Probe,bool Action)
{
    const bool Sidecar=V.Ability==TEXT("sidecar"), Trike=V.Ability==TEXT("trike");
    const FTyreProfile Tyres(V);
    const bool Skis=Tyres.Skis, Snowbike=Tyres.Snowbike, Sled=Skis && !Snowbike;
    const bool Mono=V.Ability==TEXT("monowheel");
    const bool IceSail=Tyres.Sail;
    const bool Loader=V.Ability==TEXT("dozer");
    const bool Compact=Loader && V.Body==TEXT("miniloader");
    const bool Orchard=V.Body==TEXT("orchard");
    const bool Sprayer=V.Ability==TEXT("sprayer");
    const bool Combine=V.Ability==TEXT("combine");
    const bool Tipper=V.Ability==TEXT("tipper");
    const ESteerLayout Layout=V.Layout();
    const bool Hinge=Layout==ESteerLayout::Hinge;
    const bool Bike=V.Kind==EKind::Bike && !Sidecar, Tank=Tyres.Tracks;
    const bool Endurance=Rules.TyreRate>0 && V.HasTyres();
    const bool ClampOn=V.Ability==TEXT("magnet") && C.Special;
    // The electric rallycross driveline uses the same loose-surface tyres.
    const bool Rally=Tyres.Rally;
    const bool DriftTruck=V.Ability==TEXT("bogie") && V.Body==TEXT("drifttruck");
    const bool DriftCar=V.Ability==TEXT("drift") || DriftTruck;
    const bool HadGround=S.Grounded;
    const FVector ChassisUp=S.Rot.GetUpVector(), Up=FVector::UpVector;
    if (S.CrashTime>0 || (!HadGround && ChassisUp.Z<.28 && S.AirTime>.08f && !S.BowlReturn))
    {
        const FGround Roof=Probe(S.Pos+Up*2.75,-Up,3.8f);
        if (S.CrashTime<=0 && Roof.Hit && Roof.Surface!=ESurface::Water &&
            S.Pos.Z-Roof.Point.Z<V.Height*.45)
        {
            S.CrashTime=1.52f;
            S.Omega+=Horizontal(S)*Sign(C.Roll)*4.7f;
            HitDamage(S,Rules,float(S.Vel.Size())*.55f+7.f);
        }
        if (S.CrashTime>0) { RollCrash(S,V,C,Rules,Roof,Dt); return; }
    }
    const FVector OldN=HadGround?S.Support:ChassisUp;
    // The sliding axle carriers keep the cockpit fixed. Move the contact
    // patches, load-transfer arms and steering geometry together.
    const float Wheelbase=V.Ability==TEXT("wheelbase")?FMath::Max(1.3f,V.Wheelbase-1.1f*S.Deployed):V.Wheelbase;
    const float Half=Wheelbase*.5f, Track=Bike?.055f:V.Width*.402f;
    const float SideWeight=.26f;
    const float SideX=Wheelbase*.03f;
    const float SledRear=(Snowbike?-.5f:-.443f)*Wheelbase;
    // The loader bucket moves forward while rising on the hydraulic arms.
    const float Raised=Loader?S.Deployed*(Compact?.67f:1.f):0.f;
    const float Bed=Tipper?S.Deployed:0.f;
    const float Cutter=Combine?S.Deployed:0.f;
    const float Height=V.ComHeight+.31f*Raised+.24f*Bed-.12f*Cutter;
    const float FrontBias=V.Bias+.011f*Raised-.052f*Bed+.018f*Cutter;
    float Offset=Wheelbase*(FrontBias-.5f);
    if (Mono) Offset=0;
    if (Sled) Offset=Mix(SledRear,Half,V.Bias);
    if (Sidecar) Offset=Mix(Offset,SideX,SideWeight);
    // The two rigid halves pivot about the centre joint. Both axle
    // centres move inwards on a turn, along with the supported mass.
    const float JointCos=Hinge?std::cos(S.Steer*Rad):1.f;
    const float JointSin=Hinge?std::sin(S.Steer*Rad):0.f;
    Offset*=JointCos;
    const float OffsetY=Sidecar?V.Width*Mix(-.198f,.415f,SideWeight):Half*JointSin;
    const FAxles Axles(V);
    const int32 Wheels=Axles.Count();
    FPatch P[6];
    FVector Sum=FVector::ZeroVector, AlongTrack=FVector::ZeroVector;
    float Magnet=0, BestGap=1000, HitStrength=0;
    float Guide=0, Lane=0, JumpRange=0, Bowl=0;
    int32 Contacts=0, WaterHits=0;
    const float Reach=.5f*V.Travel+.013f;
    const float Rocket=V.Ability==TEXT("rocket") && C.Special && S.Boosting ? 30.f : 0.f;
    for (int32 I=0;I<Wheels;I++)
    {
        FPatch& T=P[I];
        T.X=Axles.Front(I)?Half:-Half;
        T.Y=I%2?Track:-Track;
        // Four contact samples also cover three-wheel and belt layouts.
        // The unpaired tyre gets two half-width patches. The belt uses a
        // leading and trailing pad so rough ground can rock the sled.
        if (Mono)
        {
            // One rolling ring, with two shoulders either side of the
            // cockpit. Reuse each hit for the two load shares on that rim.
            T.X=0;
            T.Y=I%2?.32f:-.32f;
        }
        else if (IceSail) T.Y=I<2?0.f:V.Width*(I==2?-.469f:.469f);
        else if (Axles.Tandem && Axles.Front(I))
        {
            T.X+=I<2?TandemOffset:-TandemOffset;
            T.Y=I%2?.848f:-.848f;
        }
        else if (Axles.Bogie)
        {
            T.Y=(I%2?1.f:-1.f)*(DriftTruck?.965f:1.086f);
            if (!Axles.Front(I)) T.X+=I<4?.64f:-.64f;
        }
        else if (Loader) T.Y=(I%2?1.f:-1.f)*(Compact?.72f:1.058f);
        else if (Orchard) T.Y=(I%2?1.f:-1.f)*(I<2?.687f:.648f);
        else if (Sprayer) T.Y=(I%2?1.f:-1.f)*1.5265f;
        else if (Combine) T.Y=(I%2?1.f:-1.f)*(I<2?1.299f:1.265f);
        else if (Tipper) T.Y=(I%2?1.f:-1.f)*(V.Body==TEXT("dray")?(I<2?.903f:.814f):.699f);
        else if (Hinge)
        {
            const float SideAtHub=I%2?1.337f:-1.337f;
            T.X=(I<2?1.f:-1.f)*(Half*JointCos-SideAtHub*JointSin);
            T.Y=Half*JointSin+SideAtHub*JointCos;
        }
        else if (Sidecar)
        {
            T.Y=V.Width*(I%2?.415f:-.198f);
            if (I%2) T.X=SideX;
        }
        else if (Skis)
        {
            // The snow bike has two ski edges on a single steering stem.
            // The wider twin-ski machine carries a longer belt footprint.
            if (I<2) T.Y=V.Width*(I?1.f:-1.f)*(Snowbike?.063f:.43f);
            else {T.X=SledRear+Wheelbase*(I==2?1.f:-1.f)*(Snowbike?.147f:.194f); T.Y=0;}
        }
        else if (Trike && I>=2) T.Y=0;
        T.Base=S.Rot.GetForwardVector()*T.X+S.Rot.GetRightVector()*T.Y;
        const FVector Centre=S.Pos+T.Base;
        T.Hit=Mono && I>=2?P[I-2].Hit:Probe(Centre+OldN*1.85,-OldN,3.7f);
        if (!T.Hit.Hit) continue;
        // A near-horizontal fork can see the top deck through the lip.
        // Only the curved strips support a bike heading out of that wall.
        if (Bike && S.BowlWall>.76f && T.Hit.Bowl<.1f && T.Hit.Surface==ESurface::Stunt &&
            ((HadGround && S.Vel.Z>1) || S.BowlReturn)) continue;
        if (T.Hit.Surface==ESurface::Water)
        {
            if (Centre.Z-T.Hit.Point.Z<.15) WaterHits++;
            continue;
        }
        const float Align=Dot(T.Hit.Normal,OldN);
        if (Align<.27f) continue;
        T.Gap=Dot(Centre-T.Hit.Point,T.Hit.Normal);
        const float Adhesion=ClampOn?1.f:Sat(T.Hit.Magnet*Rules.Assist);
        // The dedicated magnets can catch a wheel off the deck. Keep the
        // planned flight arc intact until the car reaches its landing tray.
        const bool Catch=ClampOn && S.JumpTime<=0 && Align>.73f && Dot(S.Vel,T.Hit.Normal)<.1f;
        const float Capture=Catch?1.45f:HadGround?Adhesion*.95f:0;
        if (T.Gap>Reach+Capture) continue;
        Sum+=T.Hit.Normal;
        AlongTrack+=T.Hit.Tangent;
        Lane+=T.Hit.Offset;
        Guide=Bound(T.Hit.Guide*Rules.Assist,Guide,1.f);
        JumpRange=Bound(T.Hit.JumpRange,JumpRange,9999.f);
        if (Bike) Bowl=FMath::Max(Bowl,T.Hit.Bowl);
        T.Touch=true;
        ++Contacts;
        Magnet=Bound(Adhesion,Magnet,1.f);
        Pad(S,T.Hit);
        if (T.Gap<BestGap)
        {
            BestGap=T.Gap;
            S.Surface=T.Hit.Surface;
        }
    }
    // Gear the personal boost to the vehicle. Stunt tiles and rockets retain
    // their own acceleration so even a bicycle can clear a launch ramp.
    const bool Pedals=Bike && V.Pedals();
    const float SprintPower=Pedals && S.Boosting?S.Sprint:0.f;
    const float Motor=Bound(V.TopSpeed*.021f,.32f,1.f)*Sat((1.28f+.12f*SprintPower-S.Speed/V.TopSpeed)*3.65f)*(1.f+.36f*SprintPower);
    const float ExtraForce=Rocket+Extra(S,Rules,C.Brake,Rocket>0?1.f:Motor);
    S.InWater=WaterHits>=Wheels/2;
    if (S.InWater && !Contacts)
    {
        // Road vehicles lose drive in deep water. Resist sinking past the roof.
        const float Surface=Rules.Water+Wave(S.Pos,Rules.Time,Rules.Wet);
        S.Vel*=1.f-Blend(2.4f,Dt);
        S.Vel.Z+=Dt*Bound(28.f*(Surface-.47f*V.Height-float(S.Pos.Z)), -G, 2*G);
        S.Pos+=S.Vel*Dt;
        SetAttitude(S,Horizontal(S),Mix(PitchOf(S),-.08f,Blend(4,Dt)),Mix(BankOf(S),0,Blend(4,Dt)));
        S.Grounded=false;
        S.Surface=ESurface::Water;
        S.Omega=FVector::ZeroVector;
        S.AirTime=0;
        S.Rpm=Mix(S.Rpm,0,Blend(4,Dt));
        return;
    }
    if (!Contacts)
    {
        FreeFall(S,V,C,Rules,Dt,ExtraForce,Probe);
        return;
    }
    FVector N=Unit(Sum,OldN);
    // A raised kerb can put each axle on a different slope. Carrying the
    // whole chassis onto every small triangle would turn lateral rumble
    // into a large vertical impulse. Keep the tyres on the sampled surface
    // while the sprung mass follows the bank over several fixed steps.
    const bool Compliant=HadGround && Magnet==0 && Guide==0 && N.Z>.94 && OldN.Z>.94 &&
        S.Surface!=ESurface::Stunt && (N-OldN).SizeSquared()>1.e-10;
    if (Compliant)
    {
        const float Rate=Bound(5.6f/std::sqrt(V.Travel),9.f,19.f);
        N=Unit(OldN+(N-OldN)*Blend(Rate,Dt),N);
    }
    const FVector Tangent=Unit(InPlane(AlongTrack,N),S.Rot.GetForwardVector());
    Lane/=Contacts;
    const float Closing=-Dot(S.Vel,N);
    if (!HadGround && Closing<-1.f && BestGap>-.025f)
    {
        FreeFall(S,V,C,Rules,Dt,ExtraForce,Probe);
        return;
    }
    if (HadGround)
    {
        // Parallel transport preserves heading and energy on banked surfaces.
        // Keep free separation velocity over normal road crests.
        FQuat Follow=FQuat::FindBetweenNormals(OldN,N);
        if (Guide>0 && S.Guide>0)
        {
            // The exit lane of a loop can be laterally displaced from the
            // entrance. Transport the local heading, including driver input,
            // through both the pitch of the track and the changing lane yaw.
            const FVector OldTangent=Follow.RotateVector(S.TrackTangent);
            const float YawDelta=std::atan2(Dot(Cross(OldTangent,Tangent),N),Dot(OldTangent,Tangent));
            Follow=FQuat(N,Bound(YawDelta,-.026f,.026f)*Guide)*Follow;
        }
        const FVector TangentVel=InPlane(S.Vel,OldN);
        const float Rise=Dot(TangentVel,N);
        if (Rise<=0 || Magnet>0)
        {
            const FVector Aligned=Follow.RotateVector(S.Vel);
            const float Transfer=Compliant && Rise< -15.f*Dt?15.f*Dt/-Rise:1.f;
            S.Vel+=(Aligned-S.Vel)*(Rise>0?Magnet:Transfer);
        }
        S.Rot=Follow*S.Rot;
        S.Rot.Normalize();
        S.Omega=Follow.RotateVector(S.Omega);
        for (FPatch& T:P)
        {
            if (!T.Touch) continue;
            const FVector Carried=Follow.RotateVector(T.Base);
            T.Gap+=Dot(Carried-T.Base,T.Hit.Normal);
        }
    }
    else
    {
        const bool Assisted=(ClampOn || (S.JumpTime>0 && Guide>0)) && Dot(ChassisUp,N)>.75f;
        HitStrength=Closing*(Assisted?.24f:1.f);
        if (Rules.Damage && HitStrength*.63f>8.f)
        {
            // Drop first onto one corner and that strut takes most of the
            // hit. A level touchdown spreads it over the whole underbody.
            FVector Landing=FVector::ZeroVector;
            float Total=0;
            for (const FPatch& T:P) if (T.Touch)
            {
                const float Share=Sat(1.f-(T.Gap-BestGap)/FMath::Max(.03f,V.Travel*.55f));
                Landing+=FVector(T.X,T.Y,0)*Share;
                Total+=Share;
            }
            S.Impact(V,Landing/FMath::Max(.001f,Total),Sat((HitStrength*.63f-8.f)*.022f));
        }
        if (Assisted && Closing>0 && S.JumpTime>0)
        {
            const FVector Aligned=Unit(InPlane(S.Vel,N),Tangent);
            S.Vel=Aligned*(S.Vel.Size()*.994)-N*Closing;
        }
        if (Closing>4.6f) S.Vel+=N*(Closing-4.6f);
        if (S.AirTime>.05f) S.Omega*=.44;
    }
    S.Guide=Guide;
    // Retain the previous sample when the last tyre is on the seam
    // between the final curved segment and the level coping.
    if (Bowl>0 || N.Z>.48f || S.Surface!=ESurface::Stunt || !HadGround)
        S.BowlWall=Bowl;
    S.BowlReturn=0;
    S.TrackTangent=Tangent;
    S.JumpRange=JumpRange;
    S.JumpTime=0;
    if (Guide>0)
    {
        // Four wheels straddling a twisting ribbon see a saddle-shaped road.
        // Suppress its diagonal warp without cancelling real pitch and roll.
        float Datum=0;
        for (const FPatch& T:P) if (T.Touch)
            Datum+=T.Gap-Dot(S.Rot.GetForwardVector()*T.X+S.Rot.GetRightVector()*T.Y,N);
        Datum/=Contacts;
        for (FPatch& T:P) if (T.Touch)
            T.Gap=Mix(T.Gap,Datum+Dot(S.Rot.GetForwardVector()*T.X+S.Rot.GetRightVector()*T.Y,N),.93f*Guide);
    }
    const FVector F=Unit(InPlane(S.Rot.GetForwardVector(),N),S.Rot.GetForwardVector());
    const FVector R=Cross(N,F);
    const float U=Dot(F,S.Vel), Side=Dot(R,S.Vel), Normal=Dot(N,S.Vel);
    const float Speed=std::abs(U), Yaw=Dot(S.Omega,N);
    const float GField=G*Rules.Gravity*S.AirGravity;
    // Iridium lifts its rear wing into the stream at speed. Hard braking
    // moves it through the remaining travel and exposes the drag surface.
    const bool ActiveWing=V.Body==TEXT("activeev");
    if (ActiveWing)
    {
        const float Cruise=.34f*Sat((U-22.f)*.026f);
        const float Brake=Sat((U-9.f)*.045f)*Sat(C.Brake*1.16f);
        const float Angle=Mix(Cruise,1.f,Brake);
        S.Trim=Toward(S.Trim,Angle,(Angle>S.Trim?4.3f:2.6f)*Dt);
    }
    const float Wing=ActiveWing?S.Trim:0.f;
    // Underfloor pressure follows fan speed squared. A lifted edge leaks
    // the seal, so the pump can aid a standing start but cannot catch air.
    const float Pump=V.Ability==TEXT("fan")?S.Rotor*S.Rotor:0.f;
    const float Seal=Sat((Contacts-2)*.5f)*Sat(1.34f-BestGap*12.f);
    const float Suction=7.86f*Pump*Seal;
    const float Downforce=Bound(U*U*V.Aero*(1.f+.31f*Wing)/V.Mass,0,36);
    // The nose enters disturbed air first. Keep fan suction independent
    // of outside flow, and let front grip fall slightly more than rear.
    const float Wake=U>0?Sat(S.Wake):0.f;
    const bool Worn=Rules.Damage && S.Damage>.0001f;
    const bool Pneumatic=Worn && V.Kind!=EKind::Bike && V.HasTyres();
    const float FrontWear=Worn?.5f*(S.Bend(0)+S.Bend(1)):0.f;
    const float RearWear=Worn?.5f*(S.Bend(2)+S.Bend(3)):0.f;
    const float FrontAero=Downforce*V.WingFront*(1.f-.08f*Wake-.22f*FrontWear)+Suction;
    const float RearAero=Downforce*V.WingRear*(1.f-.05f*Wake-.22f*RearWear)+Suction;
    const float Aero=Mix(RearAero,FrontAero,FrontBias);
    const float Adhesion=Magnet*(G-GField*float(N.Z));
    S.Support=N;
    S.Grounded=true;
    S.AirTime=0;
    S.TrickAxis=0;
    S.TrickLeft=S.TrickRate=0;
    if (S.TrickCatch>0)
    {
        // Releasing the stunt controls at touchdown must not lock the rear
        // axle, or push a rider straight into a wheelie.
        C.Handbrake=false;
        C.Pitch=0;
        C.Turn*=1.f-Sat(S.TrickCatch*6.f);
    }
    // A slow, deliberate pedal tap in a tight turn pins only the inside
    // wheel. Straight parking and faster slides still use both brakes.
    const bool SplitPedal=Orchard && C.Handbrake && std::abs(C.Turn)>.35f &&
        Speed<7.f && (U>.6f || C.Gas>.12f);
    if (SplitPedal) C.Handbrake=false;
    const bool Drift=C.Handbrake || (DriftCar && C.Special);
    if (Pedals && C.Special && S.AbilityTime<=0)
        S.HopCharge=Sat(S.HopCharge+Dt/.35f);
    const bool Hop=Pedals && !C.Special && S.HopCharge>0;
    if (S.AbilityTime<=0 && (Hop || (Action && V.Ability==TEXT("jump"))))
    {
        const float Pop=Hop?Mix(3.46f,5.82f,S.HopCharge)*Bound(std::sqrt(97.f/V.Mass),.81f,1.f):
            Bike?5.2f:13.9f;
        S.AbilityTime=Hop?.32f+.55f*S.HopCharge:Bike?1.1f:2.6f;
        S.Vel+=N*(Pop-Normal);
        if (Hop) S.Omega-=R*(.54f+.39f*S.HopCharge);
        FreeFall(S,V,C,Rules,Dt,ExtraForce,Probe);
        return;
    }
    const float Stiffness=Bound(48.f*V.Spring*V.Spring/V.Travel,85,870);
    const float Damping=1.54f*std::sqrt(Stiffness);
    float Load=0, RollMoment=0, AvgGrip=0, AvgGap=0;
    // Independent wing changes move the centre of pressure. Apply the
    // corresponding nose-down moment as well as the net downward force.
    float PitchMoment=(FrontAero-RearAero)*FrontBias*(1.f-FrontBias)*Wheelbase;
    const float BodyRoll=Dot(S.Rot.GetUpVector(),R)*Deg;
    float FrontLoad=0, RearLoad=0, SnowLoad=0, Vibration=0;
    float RollingLoad=0;
    bool Mixed=false;
    for (int32 I=0;I<Wheels;I++)
    {
        FPatch& T=P[I];
        FWheel& W=Tyre(S,I);
        const bool Front=Axles.Front(I);
        T.Camber=Front?V.CamberFront:V.CamberRear;
        T.Toe=Front?V.ToeFront:V.ToeRear;
        if (Worn)
        {
            const int32 Corner=Axles.Corner(I);
            T.Bend=S.Bend(Corner);
            T.RadiusScale=S.RadiusScale(Corner,Pneumatic);
            T.Flat=Pneumatic?S.Puncture(Corner):0.f;
            // A two-wheeler or skid has no opposed steering knuckles.
            if (!Bike && !Tank && !Skis && !IceSail && !Sidecar && !(Trike && !Front))
            {
                T.Camber+=S.BentCamber(Corner);
                T.Toe+=S.BentToe(Corner);
            }
        }
        const float Bias=Front?FrontBias:1.f-FrontBias;
        const float Static=Sidecar?(I%2?SideWeight*.5f:(1-SideWeight)*Bias):Bias*(Axles.Paired(I)?.25f:.5f);
        float RutRate=0;
        if (T.Touch && Guide<=0)
        {
            const float Pressure=W.Contact?W.Load/(G*Static*V.Mass+.001f):1.f;
            const float Target=RutHeight(T.Hit,Tyres,Speed,Rules.Wet,Pressure,Sat(std::abs(W.Slip)),V.Travel);
            if (Target!=W.Rut)
            {
                const float Change=Bound((Target-W.Rut)*Blend(24.f+Speed*.62f,Dt),-.22f*Dt,.22f*Dt);
                W.Rut+=Change;
                if (Target==0 && std::abs(W.Rut)<.00001f) W.Rut=0;
                RutRate=Change/Dt;
                Vibration+=std::abs(RutRate);
            }
            T.Gap+=W.Rut;
        }
        else W.Rut=0;
        // On a sharp step the tyre deforms before the hub rises. Limit
        // compliance to part of the sidewall and keep the raw road gap
        // for the chassis stop below. Landings use the whole strut.
        const float Step=(W.Contact && HadGround && Guide==0 && !Tank && !Skis && !IceSail)?
            Bound(-T.Gap-W.Travel-.006f,0,.37f*V.WheelRadius):0.f;
        const float Jounce=-T.Gap-.68f*Step;
        W.Contact=T.Touch;
        W.Load=W.Slip=W.SlipAngle=0;
        W.Travel=T.Touch?Bound(Jounce,-V.Travel*.5f,V.Travel*.5f):-V.Travel*.5f;
        W.Compression=Sat(.5f+W.Travel/V.Travel);
        if (!T.Touch) { W.Deflection=0; continue; }
        const float X=T.X-Offset;
        const float Y=T.Y-OffsetY;
        // The rod can compress quickly over a kerb but extends more slowly
        // on rebound. A separate progressive stop catches the last part of
        // travel before hard contact with the chassis.
        const float Rate=Normal+Dot(Cross(S.Omega,F*X+R*Y),N)+.1f*RutRate;
        const float Valve=Rate>0?1.20f:.98f-.17f*Sat((-Rate-.45f)*.49f);
        const float Stop=Bound(Jounce-.401f*V.Travel,0,.16f);
        const float Bump=Stop*Mix(112.f,577.f,Stop/(V.Travel*.164f));
        // A bent strut loses preload and damping. Keep actual tyre contact,
        // wheel travel and the chassis stop referenced to the same ground
        // plane, including across a step or a bank with only one tyre up.
        const float Sag=T.Bend*FMath::Min(.029f,.12f*V.Travel)+T.Flat*FMath::Min(.032f,.11f*V.Travel);
        const float SpringRate=Stiffness*(Front?V.SpringFront:V.SpringRear)*(1.f-.18f*T.Bend);
        const float DamperRate=Damping*(Front?V.DamperFront:V.DamperRear)*(1.f-.36f*T.Bend);
        const float Spring=G+SpringRate*(W.Travel-Sag)+Bump-Rate*DamperRate*Valve;
        // Bias a little downforce directly through the contact patch, leaving
        // the remainder to compress the suspension (including formula cars).
        const float AtWing=Front?FrontAero:RearAero;
        T.NormalLoad=Static*Bound(Spring+.58f*AtWing,0,8*G+AtWing);
        if (T.Hit.Surface==ESurface::Snow) SnowLoad+=T.NormalLoad;
        else RollingLoad+=Rolling(T.Hit.Surface,Rally)*T.NormalLoad;
        Mixed|=(T.Hit.Surface!=S.Surface);
        T.SurfaceGrip=FTyreProfile::Base(T.Hit.Surface,Rules.Wet,Rally)*T.Hit.Grip;
        T.Mu=V.Grip*T.SurfaceGrip*(ClampOn?1.27f:1.f)*(1.f-.16f*T.Bend-.31f*T.Flat);
        if (Endurance)
        {
            T.Mu*=S.Tyres.Grip(Axles.Corner(I),Rules.Wet);
            T.Pressure=T.NormalLoad/(G*Static+1.e-5f);
        }
        // Normal force increases grip sublinearly. The outside tyre
        // cannot recover all grip lost by the unloaded inside tyre.
        if (!Skis && !Tank && !IceSail)
        {
            const float Pressure=T.NormalLoad/(Static*(G+AtWing)+1.e-5f);
            T.Mu*=Bound(1.f+.082f*(1.f-Pressure),.885f,1.062f);
            // Negative camber gives the loaded outside tyre a squarer
            // footprint as the body rolls, at a cost in straight-line grip.
            const float Camber=T.Camber;
            const float RollOut=BodyRoll*Sign(T.Y);
            T.Mu*=Bound(1.f-.005f*Camber*(Camber+1.54f*RollOut),.88f,1.08f);
        }
        else T.Mu*=Tyres.Tread(T.Hit.Surface,Front);
        W.Load=T.NormalLoad*V.Mass;
        Load+=T.NormalLoad;
        if (Front) FrontLoad+=T.NormalLoad;
        else RearLoad+=T.NormalLoad;
        RollMoment+=T.NormalLoad*Y;
        PitchMoment-=T.NormalLoad*X;
        AvgGrip+=T.Mu;
        AvgGap+=T.Gap;
    }
    AvgGrip/=Contacts;
    AvgGap/=Contacts;
    S.Grip=AvgGrip;
    const float Buzz=Sat(3.0f*Vibration/Contacts)*Sat(Speed*.36f);
    S.Roughness=Mix(S.Roughness,Buzz,Blend(Buzz>S.Roughness?17.f:9.f,Dt));
    S.Slip=std::atan2(Side,Speed+1.f)*Deg;
    S.Drift=Mix(S.Drift,Drift && U>3?1.f:0.f,Blend(Drift?8.f:3.7f,Dt));
    // Steering lock is speed limited. A soft countersteer term catches the
    // rear under power but yields to a deliberate handbrake slide.
    float Lock=Bound(3.25f+V.Steer/(1.f+.0038f*U*U),3,V.Steer);
    if (Layout!=ESteerLayout::Front || Orchard)
    {
        // Steering two axles or swinging a long tail has more leverage
        // than steering the front pair. Retain full lock when parking.
        const float Ratio=Hinge?2.f:Sprayer?1.f-FSpec::AxleSteer(Layout,1.f,Speed,false):1.f;
        const float Safe=2.7f+Deg*std::atan2(1.19f*AvgGrip*G*Wheelbase,Ratio*U*U+.1f);
        Lock=FMath::Min(Lock,Safe);
    }
    if (Bike || Sidecar || Sled)
    {
        // Short wheelbases develop large yaw rates at even small steering
        // angles. Limit the rider's input to a balanced turn plus tyre slip.
        const float Balanced=3.1f+1.35f*Deg*std::atan2(AvgGrip*(G+Aero)*Wheelbase,U*U+.1f);
        if (Bike && !C.Handbrake) Lock=FMath::Min(Lock,1.29f*Balanced+.37f);
        Lock=Mix(Lock,Bound(Balanced,2.f,Lock),Rules.Assist);
    }
    const float ReverseHelp=Sat((-U-1.4f)*.4f)*Sat(Rules.Assist);
    if (ReverseHelp>0)
    {
        const float SafeLock=1.f+Deg*std::atan2(.74f*AvgGrip*G*Wheelbase,U*U+.1f);
        Lock=Mix(Lock,Bound(SafeLock,1.f,Lock),ReverseHelp);
    }
    // Blend toward the direction of travel as the rear steps out. Steering
    // against the slide gives the driver the rest of the available lock.
    const float Catch=Sat((std::abs(S.Slip)-4)*.07f)*Sat(S.Drift*2.2f)*Sat(Rules.Assist);
    const float SlipCorrection=Bound(S.Slip,-40,40)*Sat((std::abs(S.Slip)-3)*.08f)
        *Rules.Assist*Mix(DriftCar?.42f:.63f,.90f,Catch)*Sat(U*.16f);
    const float Precision=1.f-.27f*C.Turn*C.Turn*Sat((Speed-30.f)/27.f)*Sat(Rules.Assist);
    const float Recovery=Drift?0.f:Sat(S.Drift*5.f)*Sat(Rules.Assist);
    float Handle=C.Turn;
    const float Agility=Bike?Bound(std::sqrt(236.f/V.Mass),.73f,1.29f):1.f;
    const float ShortBase=Sat((2.68f-Wheelbase)*1.25f)*.68f;
    const float AssistBrakes=V.Kind==EKind::Bike?1.f:FMath::Max(ShortBase,Sat((Aero-1.f)*.24f)*.22f);
    // Linked bike brakes still account for front load transfer on the
    // low-assist setting. The separate rear pedal bypasses that linkage.
    const float Linked=Bike && Rules.ABS && !C.Handbrake?FMath::Max(.74f,Sat(Rules.Assist)):Sat(Rules.Assist);
    const float Trail=Drift || Tank?0.f:AssistBrakes*Sat((U-4.f)*.10f)*Sat(C.Brake*1.25f)*
        Linked*(1.f-S.Drift);
    if (Bike)
    {
        // Briefly push the bar away from a new turn to initiate lean.
        // Low-speed manoeuvres and a rider already sliding use direct input.
        S.RiderTurn=Mix(S.RiderTurn,C.Turn,Blend(15.f*Agility,Dt));
        const float Push=Sat((U-3.f)/Bound(V.TopSpeed*.35f,5.f,10.6f))*(1.f-S.Drift)*
            Sat(FrontLoad*.4f)*(1.f-.78f*Trail);
        Handle=Bound(C.Turn-(C.Turn-S.RiderTurn)*1.48f*Push,-1.f,1.f);
    }
    const float Command=Handle*Lock*Precision*(1.f-.54f*Catch)*(1.f-.68f*Recovery);
    // A tyre on the verge develops less stopping force than its partner
    // on pavement. Feed in a little opposite lock while the brake is held.
    // Deliberate steering, drifting or disabling assists hands it back.
    const float SplitAssist=Bike || Sidecar || Skis || IceSail || Tank || Drift?0.f:
        Sat(Rules.Assist)*Sat(1.f-2.1f*std::abs(C.Turn));
    const bool Pulling=S.Gear>0?C.Gas>.03f && U>=-.3f:C.Brake>.03f;
    const float PowerAssist=Pulling && !C.Handbrake && !(C.Gas>.05f && C.Brake>.05f)?SplitAssist:0.f;
    float SplitSteer=0;
    if (SplitAssist>0)
    {
        for (int32 I=0;I<Wheels;I+=2)
        {
            const FPatch& Left=P[I];
            const FPatch& Right=P[I+1];
            if (!Left.Touch || !Right.Touch || Left.Y==Right.Y) continue;
            const float Weight=(Axles.Front(I)?FrontBias:1.f-FrontBias)*(Axles.Paired(I)?.5f:1.f);
            const float Difference=Left.SurfaceGrip-Right.SurfaceGrip;
            SplitSteer+=Weight*Difference/(.28f+Left.SurfaceGrip+Right.SurfaceGrip);
        }
        const float Error=.37f*S.Slip-4.f*Yaw;
        const float Pull=Sat(.22f+Sign(SplitSteer)*Error);
        // On throttle either side may spin up. Follow measured yaw rather
        // than pre-emptively steering towards the high-traction side.
        const float CatchPower=PowerAssist*Sat((std::abs(U)-.45f)*.6f)*
            Bound((.6f*S.Slip-Yaw*17.f)*Sign(U),-2.5f,2.5f)*2.7f;
        SplitSteer=SplitAssist*Sat((U-3.f)*.14f)*3.8f*C.Brake*SplitSteer*Pull+
            std::abs(SplitSteer)*CatchPower;
    }
    const float SteeringStop=Hinge?Mix(V.Steer,4.f,S.Deployed):V.Steer;
    const float TargetSteer=Tank?0.f:Bound(Command+SlipCorrection+SplitSteer,-SteeringStop,SteeringStop);
    const float Response=Bound(13.f*std::sqrt(1450.f/V.Mass),7,19);
    S.Steer=Hinge?Toward(S.Steer,TargetSteer,36.f*Dt):Mix(S.Steer,TargetSteer,Blend(Response,Dt));
    const float FrontSteer=FSpec::AxleSteer(Layout,S.Steer,Speed,true)*Rad;
    const float RearSteer=FSpec::AxleSteer(Layout,S.Steer,Speed,false)*Rad;
    const float Curvature=Hinge?2.f*std::sin(FrontSteer)/Wheelbase:
        (std::tan(FrontSteer)-std::tan(RearSteer))/Wheelbase;
    FEngine Engine=Transmission(S,V,C,Rules,U,float(F.Z),Rally,Dt);
    Engine.Drive*=1.f-.078f*Pump*S.Rotor;
    if (Combine) Engine.Drive*=1.f-.096f*S.Rotor;
    if ((Mono || IceSail) && Engine.Burnout) Engine={0,1,0,false};
    // The rider can cover the rear brake independently of the front.
    // With the throttle open the chain keeps the wheel turning. A tap on
    // one wheel instead cuts drive and brings the nose down under control.
    const bool Cover=Bike && !Mono && C.Handbrake && !Engine.Burnout;
    const float BalanceBrake=Cover?Sat(C.Pitch*2.f)*Sat(U*.28f):0.f;
    const float RearBrake=Cover?Sat(.28f+S.Drift*1.37f)*Mix(1.f-.82f*C.Gas,.48f,BalanceBrake):0.f;
    Engine.Drive*=1.f-.92f*BalanceBrake;
    FSailForce Rig{};
    if (IceSail)
    {
        // Use the same gust field as sailing boats. The auxiliary drive
        // handles reversing and close manoeuvres when sailing into the wind.
        const float Throttle=S.Gear>0 && Engine.Brake<.05f?C.Gas:0.f;
        Rig=Sail(S,V,C,Rules,F,R,Throttle,Dt);
        if (Engine.Drive>0) Engine.Drive*=.36f;
        Engine.RollDrag*=.27f;
    }
    const float FrontShare=Mono?.5f:V.Drive==EDrive::Front?1.f:(V.Drive==EDrive::Rear || Engine.Burnout)?0.f:
        V.TorqueFront>0?V.TorqueFront:Mix(.46f,FrontLoad/(Load+.0001f),V.Diff*.83f);
    // Trail braking unloads the rear on a short wheelbase. Move brake force
    // forward with the measured load to reserve lateral grip at the rear.
    const float StaticBrakes=Bound(FrontBias+.115f,.54f,.72f);
    const float BrakeBias=Mono?.5f:V.BrakeFront>0?V.BrakeFront:
        Mix(StaticBrakes,Bound(FrontLoad/(Load+.0001f)+.12f,StaticBrakes,.88f),Trail);
    const float Launch=S.LaunchTime>0 && !Drift && !Engine.Burnout && S.Gear==1?
        GridLaunch::Match(S,V)*S.LaunchTime*Sat(C.Gas*1.8f)*Sat(1.f-std::abs(C.Turn)*2.f):0.f;
    const float RearRadius=Combine?.607f:V.WheelRadius;
    const float FrontRadius=Axles.Tandem?TandemRadius:V.WheelRadius;
    const float BaseInertia=Bound(.0125f*std::sqrt(RearRadius/.34f),.008f,.025f);
    const float FrontInertia=FrontRadius==RearRadius?BaseInertia:.0125f*std::sqrt(FrontRadius/.34f);
    // Resolve both shafts before either contact integrates its wheel speed.
    for (int32 I=0;I<Wheels;I+=2)
    {
        const bool Front=Axles.Front(I);
        const float Demand=Engine.Drive*(Front?FrontShare:1.f-FrontShare);
        if (Demand==0) continue;
        const float AxleLoad=(Front?FrontLoad:RearLoad)+.0001f;
        const float Share=Axles.Paired(I)?.5f:1.f;
        FPatch& Left=P[I];
        FPatch& Right=P[I+1];
        if (Bike || Sidecar || Tank || Skis || Trike || IceSail || Engine.Burnout || (C.Handbrake && !Front))
        {
            Left.Drive=Demand*(Sidecar?1.f:Mix(.5f*Share,Left.NormalLoad/AxleLoad,V.Diff));
            Right.Drive=Demand*(Sidecar?0.f:Mix(.5f*Share,Right.NormalLoad/AxleLoad,V.Diff));
            continue;
        }
        const float Portion=Axles.Paired(I)?Mix(.5f,(Left.NormalLoad+Right.NormalLoad)/AxleLoad,V.Diff):1.f;
        const float Coupling=.5f*(Front?FrontInertia:BaseInertia)*Share/Dt;
        DriveAxle(Left,Right,Demand*Portion,V.Diff,Tyre(S,I+1).Speed-Tyre(S,I).Speed,
            Coupling,Yaw,Rules.TC && !(DriftCar && !Front));
    }
    // Split rear pedals on the orchard tractor. Cover the inside brake
    // near full lock and transfer drive torque to the outside wheel.
    const float PivotBrake=SplitPedal?1.f:Orchard && !Drift && C.Brake<.05f?
        Sat((std::abs(S.Steer)/V.Steer-.66f)*3.3f)*Sat((6.4f-Speed)*.42f)*Sat(U)*Sat(C.Gas*6.f):0.f;
    const int32 Inside=(SplitPedal?C.Turn:S.Steer)>0?3:2;
    if (PivotBrake>0)
    {
        const float Share=P[Inside].Drive*.78f*PivotBrake;
        P[Inside].Drive-=Share;
        P[Inside^1].Drive+=Share;
    }
    // A driver actively steering around an obstacle needs some of the
    // friction circle for cornering. Small course corrections, parking
    // manoeuvres and deliberate rear-wheel slides keep full pedal control.
    const float Evade=Rules.ABS && !Tank && !Drift && !C.Handbrake && !Engine.Burnout && Engine.Brake>.45f?
        Sat((Engine.Brake-.45f)*2.f)*Sat((std::abs(C.Turn)-.21f)*1.69f)*Sat((U-6.f)*.095f)*Linked:0.f;
    float FX=0, FY=0, YawMoment=0;
    float BrakeRequest=0, BrakeRelief=0, DriveRequest=0, DriveRelief=0;
    // Lightweight racing discs heat up faster than the larger cast rotors
    // used for freight. A garage brake upgrade increases thermal capacity.
    const float RotorMass=V.Engine==EEngineProfile::Race?.60f:Mix(.72f,.94f,Sat((V.Mass-2100.f)*.00035f));
    const float ThermalMass=RotorMass*Bound(V.Brake,.75f,1.45f);
    for (int32 I=0;I<Wheels;I++)
    {
        const bool Front=Axles.Front(I);
        FPatch& T=P[I];
        FWheel& W=Tyre(S,I);
        const float X=T.X-Offset, Y=T.Y-OffsetY;
        const bool Pair=Axles.Paired(I);
        const float Radius=(Front?FrontRadius:RearRadius)*T.RadiusScale;
        const bool Outrigger=Sidecar && (I%2);
        const float Share=Sidecar?(Outrigger?.5f:1.5f):Pair?.5f:1.f;
        const float Inertia=(Front?FrontInertia:BaseInertia)*Share*(Skis && !Front?1.51f:1.f);
        const float Driven=Front?FrontShare:1-FrontShare;
        const float Torque=T.Drive;
        const bool HoldAxle=Front!=(V.Drive==EDrive::Front);
        const bool Foot=!Front && Cover;
        const bool Locked=(SplitPedal && I==Inside) || (C.Handbrake && !Front && !Bike && !Outrigger) ||
            (Engine.Burnout && HoldAxle) ||
            (Foot && C.Gas<.08f && RearBrake>.74f && std::abs(W.Speed)<1.6f);
        const float Pedal=Engine.Burnout?(HoldAxle?1.f:0.f):Engine.Brake;
        const float Brake=Pedal*V.Brake*9.5f*(Front?BrakeBias:1.f-BrakeBias)*Share*(1.f-.14f*T.Bend);
        if (!T.Touch)
        {
            W.Speed=Toward(Bound(W.Speed+Dt*Torque/Inertia,-V.TopSpeed,V.TopSpeed),0,
                           Dt*(Locked?600.f:Brake/Inertia));
            if (!IceSail && !(Skis && Front)) W.Spin+=W.Speed*Dt/Radius;
            continue;
        }
        // Ackermann correction follows the shared instantaneous centre
        // of rotation. A hinged tractor has rigid axles on rotating halves.
        const float Ang=Tank || Outrigger || Mono?0.f:Front?FrontSteer:RearSteer;
        const float Link=Pair && Front?(Half+T.X)/Wheelbase:1.f;
        const float SideSign=T.Y>0?1.f:T.Y<0?-1.f:0.f;
        const float Toe=SideSign*T.Toe*Rad;
        const float Steer=Hinge?Ang-Toe:Layout==ESteerLayout::Front?
            std::atan2(Link*std::sin(Ang),std::cos(Ang)-Y/Wheelbase*std::sin(Ang))-Toe:
            std::atan2(std::tan(Ang),1.f-Y*Curvature)-Toe;
        const float Cs=std::cos(Steer), Sn=std::sin(Steer);
        const float CU=U-Yaw*Y, CV=Side+Yaw*X;
        const float Long=CU*Cs+CV*Sn, Lat=CV*Cs-CU*Sn;
        const float Ref=Bound(std::abs(Long),3.4f,500);
        const float Grip=T.Mu*T.NormalLoad;
        const bool Traction=Rules.TC && !Engine.Burnout && !(DriftCar && !Front && Launch<.18f);
        // The loaded contact patch can use static friction while the clutch
        // bites. The advantage vanishes as soon as the wheel spins or steers.
        const float Bite=Launch*Sat((.17f-std::abs(W.Speed-Long)/Ref)*14.f)*Sat(Driven*3.f);
        const float Drive=Traction?Bound(Torque,-Grip*.97f,Grip*(.97f+.126f*Bite)):Torque;
        const float Lateral=(Skis?(Front?7.12f:8.47f):Trike && !Front?8.93f:Front?8.8f:10.3f)*(1.f-.34f*T.Flat);
        float Stop=Rules.ABS?Bound(Brake,0,Grip*(Front?.96f:.96f-.28f*Trail)):Brake;
        if (PivotBrake>0 && I==Inside) Stop+=Grip*.53f*PivotBrake;
        if (Evade>0)
        {
            // Ease pressure only at tyres developing lateral slip.
            // Leave a little more grip on the unloaded rear axle.
            const float Fraction=Sat(std::abs(Lat)*Lateral/Ref);
            const float Reserve=Fraction*Evade*(Front?.81f:.85f);
            Stop=FMath::Min(Stop,Grip*std::sqrt(.96f*.96f-Reserve*Reserve));
        }
        // Measure pressure and torque removed at the individual contacts.
        // A lightly loaded wheel should only report its share of the
        // request. Exclude deliberate skids and independent pivot brakes.
        if (!Locked && !Foot && !Engine.Burnout && T.NormalLoad>.05f)
        {
            if (Rules.ABS && Brake>0 && Speed>1.6f && !(PivotBrake>0 && I==Inside))
            {
                BrakeRequest+=Brake;
                BrakeRelief+=FMath::Max(0.f,Brake-Stop);
            }
            if (Traction && Torque!=0)
            {
                DriveRequest+=std::abs(Torque);
                DriveRelief+=std::abs(Torque-Drive);
            }
        }
        float Coast=Driven*Engine.RollDrag*(Sidecar?(Outrigger?0.f:1.f):.5f*Share);
        // A sudden downshift can lock the inside driven tyre on ice.
        // Ease driveline drag when braking or steering takes up its grip.
        const bool Couple=Coast>0 && Coast>Drive && Long>1.f && !Locked && !Foot && !Engine.Burnout &&
            Pedal<.5f && (Rules.ABS || Rules.TC);
        if (Couple)
        {
            const float Curve=Sat(std::abs(Lat)*Lateral/Ref);
            const float Spare=FMath::Max(0.f,Grip*(.78f-.51f*Curve)-Stop);
            Coast=FMath::Min(Coast,Spare);
        }
        // Feather the pedal under power. A partial trigger can hold a
        // controlled scrub between a locked skid and a rolling tyre.
        const float Release=Foot?Sat(C.Gas*5.f)*Sat(Rules.Assist)*
            Sat((Long*(.18f+.79f*C.Gas)-W.Speed)/(Ref*.17f)):0.f;
        const float Independent=Foot?RearBrake*V.Brake*6.1f*(1.f-Release):0.f;
        // A deformed tyre scrubs energy on its own shaft, creating a
        // steering pull without adding a scripted force at the chassis.
        // A collapsed sidewall drags on the loaded rim. Let it pull the car
        // towards that corner through the solver, easing off as it unloads.
        const float Dragging=T.Flat*(.087f+.051f*Sat(std::abs(Lat)*.37f));
        const float Scrub=(.074f*T.Bend+Dragging)*T.NormalLoad*Sat(std::abs(Long)*.72f);
        const float BrakeStep=Dt*(Stop+Coast+Independent+Scrub)/Inertia;
        // During a neutral pivot the two belts are driven in opposite
        // directions by the steering differential, even with no throttle.
        if (Tank && Speed<1.f && C.Gas<.02f && C.Brake<.02f) W.Speed=Long;
        W.Speed=Toward(W.Speed+Drive*Dt/Inertia,0,BrakeStep);
        if (Locked) W.Speed=0;
        // Semi-implicit contact compliance avoids alternating wheel lock and
        // spin near zero speed. A combined slip envelope then limits shear.
        const float Kx=13.f*Grip/Ref, Ky=Lateral*Grip/Ref;
        const float SlipVel=W.Speed-Long;
        const float FreeForce=SlipVel*Kx/(1.f+Kx*Dt*(1.f/Inertia+4.f));
        W.SlipAngle=std::atan2(Lat,Ref)*Deg;
        const float Attrition=1.f-.21f*Sat((std::abs(W.SlipAngle)-10)*.035f);
        float Tx=Locked?-Sign(Long)*Grip*Sat(std::abs(Long)*(Engine.Burnout?5.f:1.f))*.72f:FreeForce;
        // An inclined rolling tyre tends to turn towards the side it leans
        // into. Camber thrust cancels across a balanced axle on a straight.
        const float Incline=SideSign*T.Camber*Rad;
        float Shear=Lat-.134f*Incline*std::abs(Long);
        if (!Skis && !Tank && !IceSail)
        {
            // A rolling tread needs a little distance to develop side
            // force. Let the sidewall store this deformation, while the
            // excess velocity of a sliding contact goes directly to scrub.
            const float Sidewall=.31f*Radius;
            const float Flex=Bound(Lat/Ref,-.34f,.34f)*Sidewall;
            const float Relaxation=.13f+.39f*Radius+.19f*V.Travel;
            W.Deflection=Mix(W.Deflection,Flex,Blend(17.f+Ref/Relaxation,Dt));
            Shear+=Ref*(W.Deflection-Flex)/Sidewall*Sat(Speed*.21f);
        }
        float Ty=-Shear*Ky/(1.f+4.f*Ky*Dt);
        if (Skis && Front)
        {
            // Skis push laterally as their edges bite. They contribute only
            // skid drag to a stop, leaving the track to do the braking.
            if (!Engine.Burnout) Tx=-Bound(Long,-1,1)*Grip*(.034f+.34f*Pedal);
            W.Speed=Long;
        }
        const float Slide=Front?0.f:S.Drift;
        Ty*=1.f-Slide*.51f;
        const float Demand=std::sqrt(Tx*Tx+Ty*Ty)+.000001f;
        const float Loss=Sat((std::abs(SlipVel)/Ref-.35f)*.41f);
        const float Limit=Grip*Attrition*(1.f-.33f*Slide)*(1.f-.19f*Loss)*(1.f+.083f*Bite);
        const float Scale=Sat(Limit/Demand);
        Tx*=Scale;
        Ty*=Scale;
        if (!Locked && !(Skis && Front))
        {
            // Roll freely above redline after a pad or downhill launch.
            // A gearing-based wheel clamp would lock both axles on bicycles
            // and introduce yaw from even a tiny left/right load imbalance.
            const float SpinLimit=FMath::Max(V.TopSpeed*1.45f,std::abs(Long)*1.1f+3.f);
            W.Speed=Bound(W.Speed-Tx*Dt/Inertia,-SpinLimit,SpinLimit);
            if (Traction && Torque!=0)
                W.Speed=Bound(W.Speed,Foot?FMath::Min(0.f,Long-Ref*.12f):Long-Ref*.12f,Long+Ref*.12f);
            if (Couple && Pedal<.05f) W.Speed=FMath::Max(W.Speed,Long-Ref*.112f);
            if (Rules.ABS && Pedal>.05f && !Engine.Burnout && !Foot)
                W.Speed=Bound(W.Speed,Long-Ref*.18f,Long+Ref*.18f);
        }
        W.Slip=Bound((W.Speed-Long)/Ref,-5,5);
        if (!Locked && !Tank && !IceSail && !(Skis && Front) && Stop+Independent>0)
        {
            // Rotor work is brake force times the spinning tyre's speed.
            // A locked skid dissipates heat at the road instead. Both
            // force and rotor heat capacity are per kg of vehicle mass.
            const float Heat=(Stop+Independent)*std::abs(W.Speed)*.89f;
            const float Capacity=(Front?3.36f:2.62f)*ThermalMass;
            float& Temp=S.Disc[Axles.Corner(I)];
            Temp=FMath::Min(1000.f,Temp+Dt*Heat/Capacity);
        }
        if (Endurance && T.NormalLoad>.001f)
        {
            // Measure power lost after the contact impulse. The requested
            // drive torque can far exceed the actual grip of a spinning tyre.
            const float SlipWork=(std::abs(Tx*(W.Speed-Long))+std::abs(Ty*Lat))/T.NormalLoad;
            const float BrakeWork=FMath::Min(Stop+Independent,Grip)*std::abs(W.Speed)/T.NormalLoad;
            S.Tyres.Work(Axles.Corner(I),Pair?.5f*Dt:Dt,Rules.TyreRate,Rules.Wet,std::abs(Long),
                         T.Pressure,SlipWork,BrakeWork,Abrasion(T.Hit.Surface));
        }
        if (!IceSail && !(Skis && Front)) W.Spin+=W.Speed*Dt/Radius;
        const float Ax=Tx*Cs-Ty*Sn, Ay=Tx*Sn+Ty*Cs;
        FX+=Ax;
        FY+=Ay;
        // A sidecar yaws under power because the driven tyre is offset.
        // Rider steering compensates on a straight with assists enabled.
        // Damp torque steer only for a straight, assisted launch with
        // different grip across a loaded axle. Turning gives it back.
        const float Balance=Sidecar?Sat(Rules.Assist)*(1.f-.37f*std::abs(C.Turn)):
            PowerAssist>0 && P[I^1].Touch?PowerAssist*.72f*Sat((std::abs(T.SurfaceGrip-P[I^1].SurfaceGrip)-.04f)*3.f):0.f;
        YawMoment+=X*Ay-Y*Ax*(1.f-Balance);
    }
    const float BrakeFraction=Sat(BrakeRelief/FMath::Max(.18f,BrakeRequest));
    const float DriveFraction=Sat(DriveRelief/FMath::Max(.18f,DriveRequest));
    S.BrakeRelease=Mix(S.BrakeRelease,BrakeFraction,Blend(BrakeFraction>S.BrakeRelease?37.f:11.f,Dt));
    S.TorqueCut=Mix(S.TorqueCut,DriveFraction,Blend(DriveFraction>S.TorqueCut?30.f:10.f,Dt));
    if (IceSail)
    {
        // Wind force acts on the mast above the runners, independently
        // of their grip. Lower the sheet with the handbrake to shed power.
        const float ReachSpeed=Sat((V.TopSpeed-U)/(V.TopSpeed*.27f));
        FX+=Rig.Drive*5.25f*ReachSpeed;
        FY+=Rig.Side*(.83f-.34f*Sat(Rules.Assist));
        RollMoment+=Rig.Heel*V.Height*2.6f;
    }
    else if (Mono)
    {
        // Both rims turn together around the seat. There is no steering
        // fork and no independent front brake.
        const float RingSpeed=.25f*(S.Wheels[0].Speed+S.Wheels[1].Speed+S.Wheels[2].Speed+S.Wheels[3].Speed);
        const float RingSpin=.25f*(S.Wheels[0].Spin+S.Wheels[1].Spin+S.Wheels[2].Spin+S.Wheels[3].Spin);
        for (FWheel& W:S.Wheels) {W.Speed=RingSpeed; W.Spin=RingSpin;}
    }
    else if (Trike || Skis || Sidecar)
    {
        // Two samples on one wheel or continuous track share angular speed.
        auto& A=S.Wheels[Sidecar?1:2];
        auto& B=S.Wheels[3];
        A.Speed=B.Speed=(A.Speed+B.Speed)*.5f;
        A.Spin=B.Spin=(A.Spin+B.Spin)*.5f;
    }
    // Opposing pedals pin one axle during a standing burnout. The driven
    // wheels keep spinning, and turning lets the car walk into a doughnut.
    if (Engine.Burnout && Contacts>=3)
        FX=Mix(FX,-U*8.f,Sat(1.f-std::abs(C.Turn)*2.4f));
    // On the self-propelled sprayer the two booms unfold from the body
    // out to 5.8 m on either side. Each carries 4.3% of the loaded mass.
    const float Arms=Sprayer?S.Deployed:0.f;
    const float BoomInertia=.086f*Arms*(1.7f*4.1f+4.1f*4.1f*Arms/3.f);
    // Wheel assemblies are about a sixth of the mass. Sliding them in
    // reduces pitch and yaw inertia, with no change to the track width.
    const float RailInertia=.16f*(Half*Half-.25f*V.Wheelbase*V.Wheelbase);
    const float IYaw=(V.Length*V.Length+V.Width*V.Width)*.078f+BoomInertia+RailInertia;
    const float IRoll=(V.Width*V.Width+V.Height*V.Height)*.09f+BoomInertia;
    const float IPitch=(V.Length*V.Length+V.Height*V.Height)*.086f+RailInertia;
    float RollRate=Dot(S.Omega,F), PitchRate=Dot(S.Omega,R);
    const float NewLoad=Bound(Load,G*.6f,G*2.f);
    const float YawLimit=AvgGrip*NewLoad/Bound(Speed,5,400);
    float Geometric=Layout==ESteerLayout::Front?U*std::tan(FrontSteer)/Wheelbase:U*Curvature;
    if (PivotBrake>0) Geometric*=1.f+(SplitPedal?.66f:.18f)*PivotBrake;
    const float Goal=Tank?C.Turn*Bound(YawLimit*.83f,.14f,1.22f):Bound(Geometric,-YawLimit,YawLimit);
    const float PivotLoad=SplitPedal?Sat(P[Inside].NormalLoad*.5f)*Sat((7.f-Speed)*.67f):0.f;
    const float Control=Rules.Assist*(1.f-.72f*S.Drift)*(Mix(2.4f,6.1f,Speed*.029f)+16.f*PivotLoad);
    float NextYaw=Yaw+Dt*YawMoment/IYaw;
    if (Mono)
    {
        // Lean into the curve. The balance motor provides a little yaw
        // at walking speed, where there is little gyroscopic steering.
        const float Precession=Bound(G*std::tan(S.Lean*Rad)/Bound(Speed,5,100),-YawLimit,YawLimit);
        const float Target=Mix(Goal,Precession,.75f*Sat((U-1.f)*.19f));
        NextYaw=Mix(NextYaw,Target,Blend(9.f,Dt));
    }
    if (Tank) NextYaw=Mix(Yaw,Goal,Blend(6.7f,Dt));
    else
    {
        NextYaw=Mix(NextYaw,Goal,Blend(Control,Dt));
        NextYaw+=Bound(S.Slip*Rad,-.63f,.63f)*Dt*Rules.Assist*Sat(U*.17f)*(Drift?1.f:4.f);
        if (Trail>0)
        {
            const float Straighten=Bound(S.Slip*Rad*5.8f,-1.6f,1.6f);
            NextYaw=Mix(NextYaw,.65f*C.Turn*YawLimit+Straighten,Blend(16.f*Trail,Dt));
        }
        if (Bike && !Mono && !C.Handbrake && !Drift && S.RiderGrace<=0 && std::abs(S.Slip)>4.f && U>4.f)
        {
            // A loaded front wheel tracks towards the direction of travel
            // as the rider catches a slide. Leave the rear pedal and the
            // initial sideways kick from a collision under player control.
            const float Align=Sat((std::abs(S.Slip)-4.f)*.15f)*Sat((U-4.f)*.12f)*Sat(FrontLoad*.46f)*
                Sat(.81f+.26f*C.Turn*Sign(S.Slip))*(1.f-S.Drift);
            const float CourseRate=(U*FY-Side*(FX+ExtraForce))/(U*U+Side*Side+1.f);
            const float Follow=CourseRate+Bound(S.Slip*Rad*3.7f,-1.14f,1.14f);
            NextYaw=Mix(NextYaw,Follow,Blend(13.f*Align,Dt));
        }
        NextYaw+=C.Turn*S.Drift*.96f*Dt;
        if (ReverseHelp>0)
        {
            const float RearSlip=Side-Yaw*(Half+Offset);
            const float Counter=Bound(RearSlip/(Speed+1),-.65f,.65f);
            NextYaw=Mix(NextYaw,Goal-Counter*1.45f,Blend(7.f*ReverseHelp,Dt));
        }
        if (S.Drift>.025f && U>2.5f && Rules.Assist>0)
        {
            // Rate of change of velocity heading from the tyre forces.
            // Control the difference between that and chassis yaw. This
            // holds a drift around a curve without forcing a fixed turn rate.
            const float TurnRate=(U*FY-Side*(FX+ExtraForce))/(U*U+Side*Side+1.f);
            const float Angle=Bike?16.f+6.f*RearBrake:Sidecar?23.f:Sled?29.f:Trike?39.f:DriftTruck?37.f:DriftCar?42.f:V.Mass>3600?22.f:
                V.Drive==EDrive::Front?26.f:V.Drive==EDrive::Rear?35.f:31.f;
            const bool Opposed=S.Slip*C.Turn>0;
            const float TargetAngle=Opposed?S.Slip*.35f:-C.Turn*Angle*(Drift?1.f:.62f*S.Drift);
            const float Correction=Bound((S.Slip-TargetAngle)*Rad*3.3f,-1.52f,1.52f);
            const float Help=Sat(S.Drift*2.75f)*Sat((U-2.5f)*.2f)*Sat((std::abs(S.Slip)-3.f)*.1f);
            NextYaw=Mix(NextYaw,TurnRate+Correction,Blend(16.f*Help*Rules.Assist,Dt));
        }
        NextYaw=Bound(NextYaw,-3.2f,3.2f);
    }
    if (Guide>0 && Dot(F,Tangent)>.6f && !Drift)
    {
        const float HeadingError=Dot(Tangent,R);
        const float OffLine=Lane-Bound(Lane,-2.35f,2.35f);
        const float Correction=Bound(HeadingError*2.85f-OffLine*.024f,-.56f,.56f);
        const float Strength=Guide*Sat(1.f-std::abs(C.Turn)*2.f);
        NextYaw=Mix(NextYaw,Correction,Blend(8.5f*Strength,Dt));
    }
    // Ground force moments applied at the tyre plane transfer weight through
    // the suspension. A progressive anti-roll bar comes in near wheel lift.
    const FVector BodyUp=S.Rot.GetUpVector();
    const float RollError=Dot(BodyUp,R), PitchError=Dot(BodyUp,F);
    RollMoment+=FY*Height;
    if (Sidecar || Sled || Trike)
    {
        // The passenger leans across the frame to keep the side wheel down.
        // Sled riders likewise move their weight onto the inside ski.
        const float Aim=Bound(FY*2.87f,-36,36);
        const float ShiftDistance=Sidecar?.171f:Sled?.161f:.078f;
        S.Lean=Mix(S.Lean,Aim,Blend(7.6f,Dt));
        RollMoment-=Load*ShiftDistance*(S.Lean/36.f);
    }
    // A rider moves over the tank under throttle and aft under braking.
    // This shortens the effective lever until explicitly requesting a trick.
    PitchMoment-=FX*Height*(Bike?.61f:1.f);
    RollRate+=Dt*(RollMoment/IRoll+RollError*(Bike?120.f:36.f)-RollRate*(Bike?20.f:3.f));
    const float BarLift=Pedals?FMath::Max(C.Gas,.9f*Sat(1.f-C.Brake*2.4f)):C.Gas;
    const float Lift=Bike?C.Pitch*Sat(U*.3f)*(C.Pitch>0?BarLift:C.Brake):0;
    if (Mono)
    {
        // The rider shifts forward under power and braces aft to brake.
        const float Balance=Bound(-.021f*FX+C.Pitch*.14f,-.25f,.25f);
        PitchRate+=Dt*(-(Balance+PitchError)*78.f-PitchRate*14.f);
    }
    else if (Bike && std::abs(Lift)>.05f)
    {
        const float Angle=Rally?.583f:Mix(.42f,.559f,(Agility-.73f)/.56f);
        const float GoalPitch=Lift*(Lift>0?Angle*(1.f-BalanceBrake):.35f);
        PitchRate+=Dt*(-(GoalPitch+PitchError)*74.f*Agility-PitchRate*15.f);
    }
    else PitchRate+=Dt*(PitchMoment/IPitch-PitchError*(Bike?88.f:31.f)-PitchRate*(Bike?9.f:3.1f));
    if (Bike)
    {
        // The rear tyre can support a coasting manual. A dab of rear brake
        // returns the front wheel to the road without adding chain torque.
        const bool Manual=Pedals && C.Gas<.12f && Lift>.16f && !C.Handbrake &&
            -PitchError>.13f && FrontLoad<.1f && RearLoad>1.f;
        S.ManualTime=Manual?S.ManualTime+Dt:0.f;
        const float Balanced=Bound(Deg*std::atan2(FY*.82f,G),-51,51);
        const float Intent=Deg*std::atan(AvgGrip*.8f*S.RiderTurn)*Sat((U-2.f)*.12f);
        float Aim=Mix(Balanced,Intent,Mono?.84f:.23f);
        if (S.RiderJolt!=0)
        {
            // A shove moves the bike sideways under its rider. Steer into
            // the skid or ease the throttle to get back over the tyres.
            const float Catching=Sat(Sign(S.RiderJolt)*C.Turn*1.8f);
            const float Brace=Catching*31.f+Sat(1.f-C.Gas*2.f)*6.f;
            const float RecoveryRate=6.f+6.f*Sat(Rules.Assist)+Brace;
            Aim-=Bound(S.RiderJolt*4.8f,-61.f,61.f)*(1.f-.42f*Catching);
            S.RiderJolt=Toward(S.RiderJolt,0,RecoveryRate*Dt);
        }
        S.Lean=Bound(Mix(S.Lean,Aim,Blend(7.f*Agility,Dt)),-66.f,66.f);
        RollRate=RollError*10.f;
        // On one wheel a rider steers with body weight. Lock on a raised
        // front wheel cannot produce an instant full-grip change of direction.
        const float Balance=Mono?0.f:Sat((std::abs(PitchError)-.09f)*4.f)*Sat(U*.2f);
        const float Carve=Bound(S.Lean*.025f,-1.f,1.f)*YawLimit*.61f;
        NextYaw=Mix(NextYaw,Carve,Blend(16.f*Balance,Dt));
    }
    const bool Buckled=Bike && std::abs(S.RiderJolt)>4 && S.RiderGrace<=0 &&
        std::abs(S.Lean)>61.f && C.Turn*Sign(S.RiderJolt)<.2f;
    const bool Tip=Buckled || std::abs(RollError)>.78f ||
        (Bike && ((std::abs(S.Slip)>66 && Speed>14) || HitStrength>20));
    S.Omega=F*Bound(RollRate,-4,4)+R*Bound(PitchRate,-4,4)+N*NextYaw;
    if (Tip && Magnet<.5f)
    {
        S.CrashTime=Bike?1.03f:1.67f;
        if (Bike)
        {
            S.Rot*=FQuat(FVector::ForwardVector,-S.Lean*Rad);
            S.Omega+=F*Sign(-S.Lean)*4.2f;
            S.Lean=0;
        }
        else S.Omega+=F*Sign(RollRate)*5.f;
        if (!Buckled) HitDamage(S,Rules,Speed*.61f);
    }
    // Larger wing angles also cost straight-line speed through induced drag.
    const float AddedDrag=.108f*V.Aero*(Mix(V.WingRear*V.WingRear,V.WingFront*V.WingFront,FrontBias)-1.f);
    const float BodyDrag=FMath::Max(.18f*V.Drag,.31f*V.Drag+AddedDrag)*(1.f-(Bike?.45f:.38f)*Wake);
    const float Drag=(BodyDrag*(1.f+.09f*FrontWear+.06f*RearWear)+.52f*Wing*Wing+1.34f*Arms)*U*Speed/V.Mass;
    const float Chute=V.Ability==TEXT("chute")?S.Deployed*U*.71f:0;
    // Blend the extra drag by supported weight as each tyre passes from
    // compact ice into powder. Skis and a broad belt stay on top of it.
    const float BaseDrag=S.Surface==ESurface::Snow?.15f:Rolling(S.Surface,Rally);
    const float PowderDrag=Skis?.28f:IceSail?.36f:Tyres.Snowcat?.31f:Tank?.49f:Rolling(ESurface::Snow,Rally);
    // Keep drag continuous while the front and rear axles straddle a boundary.
    const float Roll=Mixed?(RollingLoad+PowderDrag*SnowLoad)/(Load+.0001f):Mix(BaseDrag,PowderDrag,SnowLoad/(Load+.0001f));
    const float Resistance=(Roll+.31f*Cutter)*Bound(U*3,-1,1);
    const FVector Gravity=-Up*GField;
    FVector Grade=InPlane(Gravity,N)*(1.f-.49f*Magnet);
    // Pump the transition with the rider's legs when the approach is slow.
    // Only the concave vert walls carry this marker. Fade before racing
    // speed, when braking, or if the rider has run out of momentum.
    if (Pedals && Bowl>0 && F.Z>.08 && U>1 && U<14 && !C.Handbrake && Rules.Assist>.58f)
    {
        const float LegDrive=Sat(3.5f*Bowl)*Sat((14.f-U)*.24f)*Sat((U-1.f)*.58f)*Sat(1.f-C.Brake*3.f);
        Grade-=F*(Dot(Grade,F)*.42f*LegDrive);
    }
    if (Guide>0) Grade-=InPlane(Grade,Tangent)*Guide;
    const float Vert=Dot(Gravity,N)+Load-Adhesion-Aero;
    S.Vel+=Dt*(F*(FX+ExtraForce-Drag-Chute-Resistance)+R*FY+N*Vert+Grade);
    if (Magnet>0)
    {
        const float Separation=Dot(S.Vel,N);
        S.Vel-=N*(Separation+Bound(AvgGap*16,-3,6))*Magnet*Blend(35,Dt);
        if (Guide>0) S.Pos-=N*Bound(AvgGap,-.22f,.22f)*Guide*Blend(27,Dt);
    }
    const float CompressionLimit=V.Travel*.48f;
    if (AvgGap < -CompressionLimit)
    {
        S.Pos+=N*Bound(-AvgGap-CompressionLimit,0,.7f);
        const float Sink=Dot(S.Vel,N);
        if (Sink<0) S.Vel-=N*Sink;
    }
    const bool Stopped=Speed<.25f && std::abs(Side)<.25f && S.Gear>0 && !S.Pulled && ExtraForce<=0;
    const bool Applied=C.Handbrake || C.Brake>.04f;
    if (!Stopped || C.Gas>.02f || Rules.Assist<=0) S.HillHold=0;
    else if (Applied && Grade.SizeSquared()>.06) S.HillHold=.61f*Sat(Rules.Assist);
    if (Stopped && C.Gas<.02f && (Applied || S.HillHold>0 || Grade.SizeSquared()<.06))
    {
        S.Vel=N*Dot(S.Vel,N);
        if (!Tank)
        {
            S.Omega-=N*NextYaw;
            for (int32 I=0;I<Wheels;I++) Tyre(S,I).Speed=0;
        }
    }
    Rotate(S,Dt);
    S.Pos+=S.Vel*Dt;
}

static void Spool(FState& S,const FSpec& V,float Throttle,float Demand,float Dt)
{
    S.Rpm=Mix(S.Rpm,V.Redline*Mix(.16f,1,Demand),Blend(4.8f,Dt));
    S.Torque=Throttle*V.Torque;
    S.Lean=0;
    S.Slip=0;
    S.Grip=1;
}
static void Parafoil(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,float Dt,FProbe Probe)
{
    const FVector Up=FVector::UpVector, Forward=Horizontal(S);
    const FGround H=Probe(S.Pos+Up*2.8,-Up,5.6f);
    const bool Sea=H.Surface==ESurface::Water;
    const double Floor=H.Point.Z+(Sea?Wave(S.Pos,Rules.Time,Rules.Wet):0.f);
    const bool Touch=H.Hit && S.Pos.Z+S.Vel.Z*Dt<Floor+(S.Grounded?.22:.025);
    S.Rpm=S.Torque=0;
    S.InWater=Touch && Sea;
    S.Steer=C.Turn*V.Steer;
    if (Touch)
    {
        // The reference point is at the rider's feet. Run off the remaining
        // forward motion as the weight comes off the suspension lines.
        if (!S.Grounded) HitDamage(S,Rules,-float(S.Vel.Z)*1.4f);
        S.Grounded=true;
        S.AirTime=0;
        S.Surface=H.Surface;
        S.Deployed=Toward(S.Deployed,0,Dt*1.25f);
        S.Trim=Toward(S.Trim,0,Dt*2.f);
        S.Lean=Toward(S.Lean,0,Dt*2.f);
        S.Vel=InPlane(S.Vel,Up)*(1.f-Blend(Sea?5.7f:3.8f,Dt));
        S.Omega=FVector::ZeroVector;
        S.Pos+=S.Vel*Dt;
        S.Pos.Z=Floor;
        SetAttitude(S,Forward,0,0);
        return;
    }
    S.Deployed=1;
    S.Grounded=false;
    S.AirTime+=Dt;
    // Pulling both toggles shortens the glide. The first pull exchanges
    // kinetic energy for lift, so a timed flare softens the touchdown.
    const float OldTrim=S.Trim;
    S.Trim=Mix(S.Trim,Bound(C.Brake-C.Gas,-1,1),Blend(3.1f,Dt));
    S.Lean=Mix(S.Lean,C.Turn,Blend(5.4f,Dt));
    const float Brake=Sat(S.Trim), Bar=Sat(-S.Trim);
    const float Speed=float(S.Vel.Size2D());
    const float Flare=Sat((S.Trim-OldTrim)/(Dt*1.25f))*Sat((Speed-6.f)*.2f);
    const float Gravity=std::sqrt(Bound(Rules.Gravity,.25f,2.f));
    const float Boost=S.Boosting?Rules.Boost:0.f;
    const float Pace=V.TopSpeed*(.75f+.25f*Bar-.375f*Brake+.21f*Boost);
    const float Bank=Mix(BankOf(S),S.Lean*(.67f-.24f*Brake),Blend(4.6f,Dt));
    const float Pitch=Mix(PitchOf(S),.15f*Brake-.12f*Bar+.14f*Flare,Blend(4.2f,Dt));
    const float Sink=(4.8f+.52f*Bar-1.46f*Brake+1.82f*Bank*Bank-2.64f*Flare)*Gravity;
    // In a bank the horizontal component of lift changes the direction of
    // both the velocity and canopy, preserving momentum through the turn.
    const float Rate=Bound(G*Gravity*std::tan(Bank)/Bound(Speed,6,25),-.86f,.86f);
    const float Yaw=Mix(float(S.Omega.Z),Rate,Blend(8.f,Dt));
    const FQuat Turn(Up,Yaw*Dt);
    const FVector Heading=Turn.RotateVector(Forward);
    S.Omega=Up*Yaw;
    S.Vel=Turn.RotateVector(S.Vel);
    S.Vel+=(Heading*Pace-InPlane(S.Vel,Up))*Blend(2.4f,Dt);
    S.Vel.Z=Mix(float(S.Vel.Z),-Sink,Blend(4.7f,Dt));
    SetAttitude(S,Heading,Pitch,Bank);
    S.Pos+=S.Vel*Dt;
}

static float CushionRate(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,
                         float Dt,FProbe Probe,float Alt,float Bank)
{
    // The skirt can compress a little on land. Keep the rigid hull above
    // the ground at minimum trim, even as the driver banks into a corner.
    const float Skirt=V.Body==TEXT("hover")?.42f:V.Body==TEXT("racecushion")?.64f:
        V.Body==TEXT("bigcushion")?.96f:.78f;
    const float Rise=FMath::Min(.47f,.36f*V.Width*std::abs(std::sin(Bank)));
    S.Trim=Bound(S.Trim+C.Lift*Dt*8,Skirt-1.f,15.f);
    float Target=1.05f+S.Trim+Rise;
    if (S.Speed>7 && Alt<7)
    {
        // Pressure builds first under the leading edge. Look up the slope
        // before reaching it, and average over waves at high cruising speeds.
        const FVector Lead=S.Pos+InPlane(S.Vel,FVector::UpVector)*.26;
        FGround Bow=Probe(Lead+FVector::UpVector*2.8,-FVector::UpVector,12.f);
        if (Bow.Hit)
        {
            const bool Sea=Bow.Surface==ESurface::Water;
            if (Sea) Bow.Point.Z+=Wave(Bow.Point,Rules.Time+.26f,Rules.Wet);
            const float Step=Alt-float(S.Pos.Z-Bow.Point.Z);
            Target+=Bound(Step,0.f,2.6f)*(Sea?.65f:.91f);
        }
    }
    // Damped height servo. Limit climb speed by the distance still available
    // for gravity to arrest it, including on low-gravity custom courses.
    const float Room=FMath::Max(0.f,16.05f+Rise-Alt);
    const float Limit=FMath::Min(9.f,std::sqrt(1.55f*G*Rules.Gravity*Room));
    return Bound((Target-Alt)*1.98f,-10.f,Limit);
}

static bool VerticalJet(const FSpec& V)
{
    return V.Ability==TEXT("vtol") || V.Ability==TEXT("gyrojet");
}

static void Flight(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,float Dt,
                   FProbe Probe,bool RotorMode)
{
    const bool Jet=V.Kind==EKind::Jet, Glider=V.Kind==EKind::Glider;
    const bool Suit=V.Ability==TEXT("wingsuit"), Gyrojet=V.Ability==TEXT("gyrojet");
    const bool Hover=V.Kind==EKind::Hover, Wings=V.Ability==TEXT("wings");
    const bool Floats=V.Ability==TEXT("seaplane"), Gyro=V.Ability==TEXT("gyro");
    const bool Skids=Floats && V.Body!=TEXT("amphfloat");
    if (Skids) {S.GearRetracted=true; S.GearDown=0;}
    const bool Cargo=V.Ability==TEXT("cargo"), Transport=V.Ability==TEXT("winch");
    const FVector Up=FVector::UpVector;
    // Scan farther below a descending aircraft. A three-metre landing probe
    // alone can give a fast jet less than one render frame before impact.
    const float Sink=FMath::Max(0.f,-float(S.Vel.Z));
    const float Scan=Hover?24.f:RotorMode?Bound(10.f+1.1f*Sink,10,78):Bound(6.1f+2.44f*Sink,6.1f,193.f);
    FGround H=Probe(S.Pos+Up*2.8,-Up,Scan);
    const bool Sea=H.Hit && H.Surface==ESurface::Water;
    if (Sea) H.Point.Z+=Wave(H.Point,Rules.Time,Rules.Wet);
    const float Alt=H.Hit?float(S.Pos.Z-H.Point.Z):200.f;
    const bool Floating=Sea && Floats;
    const bool Touch=Alt<(Floating?(S.InWater?.36f:.19f):.11f) && S.Vel.Z<(Floating?3.f:1.2f);
    const bool OnWheels=Touch && !Sea && !Suit && !Hover && !Skids && S.GearDown>.7f;
    const FVector F=S.Rot.GetForwardVector(), R=S.Rot.GetRightVector(), U=S.Rot.GetUpVector();
    const FVector Heading=Horizontal(S), Side=Cross(Up,Heading);
    const float Speed=float(S.Vel.Size()), Forward=Dot(S.Vel,F);
    const float Gravity=G*Rules.Gravity;
    const float Yaw=Dot(S.Omega,Up), Bank=BankOf(S), Pitch=PitchOf(S);
    const float Reheat=Suit && S.Engaged?Sat(1.f-C.Brake*1.4f):0.f;
    const float Throttle=FMath::Max(C.Gas,Reheat)*(Rules.Damage?1-.58f*S.Damage:1.f);
    const float Turbo=Extra(S,Rules,C.Brake);
    S.Grounded=Touch;
    S.InWater=Sea && Touch;
    S.Gear=1;
    S.AirTime=Touch?0:S.AirTime+Dt;
    float NoseAngle=0;
    if (Touch)
    {
        S.Surface=H.Surface;
        Pad(S,H);
        S.Support=H.Normal;
        if (std::abs(Bank)>1.35f || std::abs(Pitch)>1.1f)
        {
            HitDamage(S,Rules,Speed*.4f);
            SetAttitude(S,Heading,0,0);
            S.Omega=FVector::ZeroVector;
            S.Vel*=.38;
        }
    }
    if (V.Ability==TEXT("airship"))
    {
        // Static buoyancy carries the envelope. Vectored fans provide slow
        // acceleration and a damped climb without continuous pilot input.
        const float Lift=Bound(C.Lift+.68f*C.Pitch,-1,1);
        const float Drive=Throttle-.67f*C.Brake;
        const float Idle=Sat(std::abs(Drive)+.48f*std::abs(Lift)+.34f*std::abs(C.Turn));
        S.Rotor=Mix(S.Rotor,Idle,Blend(1.8f,Dt));
        const float Axial=Dot(S.Vel,Heading), Lateral=Dot(S.Vel,Side);
        const float Fin=Sat(std::abs(Axial)/V.TopSpeed);
        const float Turn=C.Turn*(.31f+.2f*Fin);
        const float Rate=Mix(Yaw,Turn,Blend(1.85f,Dt));
        const float Clearance=Throttle>.26f && Lift>=0?Bound((3.8f-Alt)*1.45f,0,3.4f)*Rules.Assist:0.f;
        const float Climb=Bound(Lift*5.3f,Clearance>0?Clearance:-4.5f,5.3f);
        const float Vertical=Bound((Climb-float(S.Vel.Z))*1.9f,-3.4f,4.3f);
        const float Thrust=Drive*(1.f+3.1f*S.Rotor)+.25f*Turbo;
        const float Drag=Axial*(.033f+3.32f*std::abs(Axial)/(V.TopSpeed*V.TopSpeed));
        const float Drift=Bound((C.Roll*6.7f-Lateral)*1.12f,-8.1f,8.1f);
        S.Vel+=Dt*(Heading*(Thrust-Drag)+Side*Drift+Up*Vertical);
        if (C.Handbrake) S.Vel*=1.f-Blend(1.1f,Dt);
        const FVector Nose=FQuat(Up,Rate*Dt).RotateVector(Heading);
        SetAttitude(S,Nose,Mix(Pitch,.092f*Lift-.005f*(Thrust-Drag),Blend(1.7f,Dt)),
                    Mix(Bank,.15f*Rate+.047f*C.Roll,Blend(1.45f,Dt)));
        S.Omega=Up*Rate;
        S.Stalled=false;
        Spool(S,V,Idle,S.Rotor,Dt);
    }
    else if (RotorMode)
    {
        // Collective commands climb rate, cyclic commands horizontal airspeed.
        // Hands-off control feeds back vertical speed to hold a steady hover.
        const float Spooling=Hover?1.f:Mix(.77f,1,Sat(std::abs(C.Lift)+Throttle+C.Brake));
        // Fan acceleration follows installed power per tonne. The inertia of
        // a longer cushion makes it slower to yaw, bank and halt a sideslip.
        const bool Helicopter=V.Kind==EKind::Heli;
        const bool Pack=V.Ability==TEXT("jetpack");
        const bool Show=V.Ability==TEXT("aeroheli");
        const float Response=Pack?1.36f:Show?1.39f:Gyrojet?.92f:
            Helicopter?Bound(std::sqrt(9.21f/V.Length),.79f,1.14f):1.f;
        const float HullResponse=Hover?Bound(std::sqrt(5.34f/V.Length),.6f,1.22f):Response;
        const float FanPower=Hover?Bound(.58f*V.Power/(.367f*V.Mass)+.42f*std::sqrt(1360.f/V.Mass),.47f,1.34f):
            Helicopter?Bound(.36f+1.46f*V.Power/V.Mass,.82f,1.18f):1.f;
        const float CyclicRate=(Transport?3.1f:5.f)*HullResponse;
        S.Rotor=Toward(S.Rotor,Spooling,Dt*(Pack?3.7f:Transport?.71f:.96f)*Response);
        const float Hop=V.Ability==TEXT("trident")?.42f*Sat(S.AbilityTime*2):0;
        const float Lift=Bound(C.Lift+.65f*C.Pitch+Hop,-1,1);
        const float Cyclic=Throttle-C.Brake;
        if (Pack) S.Trim=Mix(S.Trim,Cyclic,Blend(8.4f,Dt));
        const float Top=Gyrojet?V.TopSpeed*.28f:V.Ability==TEXT("vtol")?V.TopSpeed*.37f:V.TopSpeed;
        const float Axial=Dot(S.Vel,Heading), Lateral=Dot(S.Vel,Side);
        const float YawRequest=C.Turn*HullResponse*(Hover?1.68f:Transport?1.08f:1.36f)/(1+.016f*std::abs(Axial));
        const float NextYaw=Mix(Yaw,YawRequest,Blend(CyclicRate,Dt));
        const FVector Nose=FQuat(Up,NextYaw*Dt).RotateVector(Heading);
        const float CruiseHeight=Pack?2.81f:Helicopter?Bound(.73f*V.Length,4.5f,8.1f):3.2f;
        const float Clearance=Lift>=0 && Throttle>.35f?Bound((CruiseHeight-Alt)*2.2f,0,5.f)*Rules.Assist:0;
        const float Climb=(Pack?13.4f:Transport?11.f:Gyrojet?14.7f:Show?21.f:18.f)*(Helicopter?FanPower:1.f);
        float Vertical=Hover ? CushionRate(S,V,C,Rules,Dt,Probe,Alt,Bank):
            Bound(Lift*Climb,Clearance>0?Clearance:-Climb,Climb);
        const float Fans=VerticalJet(V)?Mix(.24f,1.f,S.Transition):1.f;
        // Rotor lift rises with the square of blade speed. Ground effect
        // increases available thrust close to the pad, especially in a hover.
        const float Revs=Sat(S.Rotor/.77f);
        const float Authority=Hover?1.f:(Helicopter || Gyrojet?Revs*Revs:Revs)*Fans;
        const float GroundEffect=Helicopter?Sat(1.f-Alt/(.49f*V.Length))*Sat(1.f-Speed*.04f):0.f;
        const float Reserve=(Transport?12.f:21.f)*(1.f+.24f*GroundEffect);
        if (!Hover && H.Hit && !Touch && H.Guide<=0 && S.JumpTime<=0)
        {
            // Holding collective down should make a controlled landing.
            // Reserve thrust for the flare. Pushing the nose down as well
            // overrides it, and a rotor still spooling up may lack authority.
            // The jetpack lands on the rider's feet. Start reducing sink rate
            // one thruster response time before crossing the flare height.
            const float Cushion=FMath::Max(0.f,Alt-(Pack?.17f+.22f*Sink:.36f));
            const float Limit=std::sqrt((Pack?.64f:4.f)+Reserve*(Pack?.76f:.92f)*Cushion);
            const float Flare=Sat(Rules.Assist)*Sat(1.9f+2.5f*C.Pitch);
            if (Vertical<-Limit) Vertical=Mix(Vertical,-Limit,Flare);
            const float Remaining=(Reserve+Gravity)*Authority-Gravity;
            const float Hard=Sink*Sink-2.f*FMath::Max(0.f,Remaining)*Cushion;
            const float Warning=Sat((Hard-38.f)*.028f)*Sat((Sink-6.2f)*.56f);
            S.PullUp=FMath::Max(S.PullUp,Warning);
        }
        const float LiftAccel=Bound((Vertical-float(S.Vel.Z))*(Hover?8.f:4.6f)+Gravity,0,Gravity+Reserve)*Authority;
        const float Thrust=(Pack?19.5f:Transport?10.5f:18.f)*FanPower;
        const float ForwardAccel=Bound((Cyclic*Top-Axial)*(Pack?1.53f:Hover?1.16f:.81f),-Thrust*1.17f,Thrust);
        const float Strafe=Bound((C.Roll*Top*.43f-Lateral)*2.25f*HullResponse,-Thrust*1.61f,Thrust*1.61f);
        S.Vel+=Dt*(Heading*(ForwardAccel*Authority+Turbo)+Side*Strafe*Authority+Up*(LiftAccel-Gravity));
        if (C.Handbrake) S.Vel*=1.f-Blend(2.f*HullResponse,Dt);
        const float NoseDown=Pack?-.46f:Show?-.48f:Gyrojet?-.18f:Hover?-.04f*HullResponse:-.31f;
        const float Aim=Bound(.7f*Cyclic+.018f*ForwardAccel,-.8f,1.f);
        const float Heel=FMath::Min(Show?1.55f:1.15f,HullResponse*HullResponse);
        SetAttitude(S,Nose,Mix(Pitch,NoseDown*Aim,Blend(CyclicRate,Dt)),
                    Mix(Bank,Heel*(C.Roll*.41f+C.Turn*Sat(Speed*.07f)*.31f),Blend(CyclicRate,Dt)));
        S.Omega=Up*NextYaw;
        S.Stalled=false;
        Spool(S,V,std::abs(Cyclic),Hover?std::abs(Cyclic):S.Rotor,Dt);
        if (Hover) S.Slip=Deg*std::atan2(Lateral,Speed+1.f);
    }
    else
    {
        const bool Acrobatic=V.Ability==TEXT("aerobatic");
        const bool Spoilers=V.Ability==TEXT("airbrake");
        const bool PoweredRig=V.Ability==TEXT("paramotor");
        const float Stall=Cargo?Bound(V.TopSpeed*.235f,33,53):Jet?Bound(V.TopSpeed*.17f,32,49):
            PoweredRig?8.4f:Suit?12.3f:Glider?9.f:Gyro?10.5f:Bound(V.TopSpeed*.224f,14,33);
        const float PlaneUp=Floating?Sat((Forward/Stall-.39f)*1.86f):0.f;
        const float LiftFactor=Sat((Forward/Stall-.49f)*1.81f);
        const float AngleOfAttack=std::atan2(-Dot(S.Vel,U),Bound(Forward,1,500));
        const float Flow=LiftFactor*(1.f-.83f*Sat((std::abs(AngleOfAttack)-.31f)*1.25f));
        const bool RotateOff=Touch && (C.Pitch>.2f || Throttle>.7f) && Forward>Stall &&
            C.Pitch>-.12f && !C.Handbrake;
        const float Runway=OnWheels?FTyreProfile::Base(H.Surface,Rules.Wet,false)*H.Grip:0.f;
        const float Pedal=C.Handbrake?1.f:C.Brake;
        S.Stalled=!Touch && Flow<.68f;
        // The autogyro's free rotor remains spun up by airflow with the
        // motor off. Propeller thrust still follows the throttle directly.
        const float Rotation=Suit?Throttle*(.64f+.36f*Reheat):
            Gyro?Bound(Throttle,Sat((Forward-float(S.Vel.Z)*.65f)/Stall),1.f):Throttle;
        S.Rotor=Mix(S.Rotor,Rotation,Blend(Cargo?1.85f:Jet?2.2f:4.7f,Dt));
        const float Agility=V.FlightAgility();
        // Longer wings resist roll more strongly. Aileron response fades
        // in a stall, retaining just enough authority to level the wings.
        const float Span=Bound(std::sqrt((Jet?11.4f:Glider?10.2f:8.1f)/V.Width),.75f,1.11f);
        const float RollScale=Acrobatic?1.72f:Span*(Cargo?.61f:Floats?.89f:1.f);
        const float Level=Rules.Assist*Sat(1.f-std::abs(C.Pitch)*1.8f);
        const float RollCommand=C.Roll;
        const float TargetBank=C.Turn*1.01f*Sat(Forward/Stall);
        const float BankDiff=std::atan2(std::sin(TargetBank-Bank),std::cos(TargetBank-Bank));
        float RollRate=((C.HoldRoll || std::abs(RollCommand)>.05f) ? RollCommand*2.9f :
            Bound(BankDiff*4.6f,-2.7f,2.7f)*Level)*RollScale*Mix(.49f,1,Flow);
        const float Vectoring=VerticalJet(V)?Sat(2.2f*S.Transition):0.f;
        // A normal throttle-only departure holds a short positive climb
        // after rotation. Deliberate steering or braking cancels it outright.
        if (std::abs(C.Pitch)>.06f || std::abs(RollCommand)>.17f ||
            std::abs(C.Turn)>.25f || C.Handbrake || C.Brake>.04f || Throttle<.64f) S.AbilityTime=0;
        const float Departure=Sat(S.AbilityTime*1.18f)*Flow*(Cargo?.151f:.192f);
        float PitchRate=C.Pitch*Agility+(Departure-Pitch)*Level*1.46f-(1.f-Flow)*.39f*Level*(1.f-Vectoring);
        // With the jets wound down the rider trades height for forward
        // speed. Spreading the suit panels under braking steepens the glide.
        if (Suit) PitchRate-=Level*Flow*(.32f+.11f*S.Trim)*Sat(1.f-S.Rotor*1.83f);
        if (Vectoring>0)
        {
            // Keep the nozzles supporting the fuselage as it comes out of
            // nose-low powered hover. The pilot can deliberately override.
            PitchRate=Mix(PitchRate,Bound(-Pitch*5.7f,-1.43f,1.43f),Level*Vectoring);
            if (Vectoring>.42f) S.Stalled=false;
        }
        float TurnRate=(C.Turn*.61f+.61f*std::sin(Bank))*Agility/(1.f+Speed*.0045f);
        const float Lines=PoweredRig?Mix(S.Lean,Bound(C.Turn+.74f*C.Roll,-1.f,1.f),Blend(5.1f,Dt)):0.f;
        if (PoweredRig)
        {
            // A pusher trike hangs beneath its wing. Pull one toggle to
            // turn, or both to flare. Throttle and airflow open the canopy.
            S.GearRetracted=false;
            S.GearDown=1;
            S.Deployed=Touch?Toward(S.Deployed,Sat(Forward/6.f+.64f*Throttle),Dt*1.23f):1.f;
            const float OldTrim=S.Trim;
            const float Brake=C.Handbrake?1.f:Sat(C.Brake+.46f*C.Pitch);
            S.Trim=Mix(S.Trim,Brake,Blend(4.5f,Dt));
            const float Flare=Sat((S.Trim-OldTrim)/(Dt*1.79f))*Flow;
            if (!C.HoldRoll)
            {
                RollRate=(Lines*.64f*Flow-Bank)*3.2f;
                TurnRate=Bound(.27f*Lines+G*std::tan(Bound(Bank,-.7f,.7f))/FMath::Max(8.f,Speed),-.94f,.94f);
            }
            const float Angle=.45f*C.Pitch+.17f*Flare+Departure-.15f*(1.f-Flow);
            PitchRate=Bound((Angle-Pitch)*3.8f,-1.f,1.f);
        }
        if (H.Hit && !Touch && Sink>2.3f && Throttle>.2f && S.JumpTime<=0 &&
            H.Guide<=0 && H.JumpRange<=0)
        {
            // Recovery distance includes roll-out time and the distance
            // needed to arrest the sink. Use the control surfaces so low
            // airspeed, late input and deliberate dives can still cost height.
            const float LevelTime=.41f+std::abs(Bank)*(Cargo?.52f:.31f);
            const float Needed=3.f+LevelTime*Sink+Sink*Sink/(Cargo?58.f:97.f);
            const float Danger=Sat((Needed+.54f*Sink-Alt)/(.54f*Sink+2.f));
            const float Risk=Danger*Sat((Sink-2.3f)*.23f)*Sat(Throttle*2.f);
            S.PullUp=FMath::Max(S.PullUp,Risk);
            const float Input=Sat((.85f+C.Pitch)*2.f)*Sat((.94f-std::abs(RollCommand))*2.8f);
            const float Assist=C.Handbrake?0.f:Sat(Rules.Assist)*Risk*Input;
            const float WingsLevel=Bound(-Bank*5.f,-3.1f,3.1f)*(Cargo?.51f:1.f);
            const float Pull=Bound((.082f-Pitch)*3.f+Sink/(Speed+1),-.34f,1.13f)*Agility;
            RollRate=Mix(RollRate,WingsLevel,Assist);
            PitchRate=Mix(PitchRate,Pull*Bound(float(U.Z)*1.65f,-1,1),Assist*Flow);
        }
        if (Touch && !RotateOff)
        {
            const float Steering=Floating?Mix(.92f,.53f,PlaneUp):Cargo?.69f:1.22f;
            float Taxi=C.Turn*Steering*Sat(std::abs(Forward)/3.f)/(1.f+Speed*.043f);
            if (OnWheels)
            {
                // The nose wheel has finite lock, and shares available
                // cornering grip with the brakes on the runway.
                const float Pace=FMath::Max(3.f,std::abs(Forward));
                const float Grip=Gravity*Runway*(.91f-.26f*Pedal)/(Pace*Pace);
                const float Lock=FMath::Min(Grip,.94f/V.Wheelbase);
                const float Curve=Bound(C.Turn*Steering/(Pace*(1.f+Speed*.043f)),-Lock,Lock);
                Taxi=Curve*Forward;
                NoseAngle=Deg*std::atan(Curve*V.Wheelbase);
            }
            const FVector Nose=FQuat(Up,Taxi*Dt).RotateVector(Heading);
            float TrimPitch=0, TrimBank=0;
            if (Floating)
            {
                // Sample each end of the floats. Climbing onto the step
                // lifts the bow first and unloads most of the water rudder.
                const FVector Bow=Heading*(.31f*V.Length), Beam=Side*(.145f*V.Width);
                const auto SeaLevel=[&](const FVector& P){return Wave(S.Pos+P,Rules.Time,Rules.Wet);};
                const float Slope=(SeaLevel(Bow)-SeaLevel(-Bow))/(.62f*V.Length);
                const float Heel=(SeaLevel(-Beam)-SeaLevel(Beam))/(.29f*V.Width);
                TrimPitch=Slope*(1.f-.6f*PlaneUp)+.076f*Sat(2.7f*Forward/Stall)-.031f*PlaneUp;
                TrimBank=Heel*(1.f-.57f*PlaneUp)-Taxi*.048f;
            }
            SetAttitude(S,Nose,Mix(Pitch,TrimPitch,Blend(9,Dt)),Mix(Bank,TrimBank,Blend(9,Dt)));
            S.Omega=Up*Taxi;
        }
        else
        {
            const FVector Demand=Up*TurnRate-R*PitchRate-F*RollRate;
            S.Omega+=(Demand-S.Omega)*Blend(Acrobatic?11.2f:Cargo?3.4f:6.8f,Dt);
            Rotate(S,Dt);
        }
        const float SpecificPower=1000.f*V.Power/V.Mass;
        const float MaxAccel=Jet?Bound(13.f+.00254f*SpecificPower,15.f,27.f):
            Suit?13.2f:Glider?5.8f:Bound(6.f+.0195f*SpecificPower,7.f,17.f)*(Cargo?.56f:1.f);
        // Induced drag costs speed in hard manoeuvres. The brake surfaces
        // take time to travel, with less authority as airspeed bleeds away.
        const float Incidence=Sat(std::abs(AngleOfAttack)*2.7f);
        const float Induced=Flow*(.087f*Incidence*Incidence+.018f*Sat(std::abs(RollRate)*.39f));
        const float Drag=MaxAccel*V.Drag*Speed/(V.TopSpeed*V.TopSpeed)+Induced;
        if (!PoweredRig) S.Trim=Toward(S.Trim,C.Handbrake?1.f:0.f,Dt*(Spoilers?6.1f:3.8f));
        const float Panels=S.Trim*(Spoilers?1.05f:PoweredRig?.46f:.72f)*Mix(.32f,1,Speed/(1.5f*Stall));
        const float Limit=Spoilers?112.f:Cargo?39.f:Jet?69.f:38.f;
        const float Brake=FMath::Min(C.Brake*(OnWheels?.078f:.43f)+Panels,Limit/(1.f+Speed))+(Suit?0.f:S.GearDown*.013f);
        const float Power=(Gyro?Throttle:S.Rotor)*MaxAccel+Turbo*(Jet?2.16f:1.f);
        const float Dynamic=LiftFactor*Bound(Forward/Stall,.45f,1.5f);
        const float Vertical=Bound(-Dot(S.Vel,U)*4.9f*Dynamic,-113,141);
        const float Rudder=Bound(-Dot(S.Vel,R)*4.5f*Dynamic,-93,93);
        const float Autorotation=Gyro?Sat(S.Rotor*1.4f)*Sat(-float(S.Vel.Z)*.15f)*.73f*(1.f-Flow):0.f;
        const float Load=Gravity*(Flow+Autorotation)*(1.f+.65f*Sat(1.f-float(U.Z))*Level);
        const float FanLift=Vectoring*(Gravity*(1.f-Flow)-Level*FMath::Min(0.f,Power*float(F.Z)));
        const FVector Lift=U*(Load+Vertical*(1.f-Vectoring))+R*Rudder+Up*FanLift;
        S.Vel+=Dt*(Lift+F*Power-Up*Gravity-S.Vel*(Drag+Brake));
        if (RotateOff)
        {
            S.Vel.Z=Bound(float(S.Vel.Z),4.7f,40.f);
            S.Pos.Z+=.15;
            SetAttitude(S,Heading,.157f,0);
            S.AbilityTime=Bound(4.78f-V.TopSpeed*.0065f,2.54f,4.41f);
            S.Grounded=false;
        }
        else if (Touch)
        {
            const float Scrape=Floating?Mix(.19f,.038f,PlaneUp)+.075f*S.GearDown:
                Sea?.46f:Suit?.17f:Skids?.126f:Mix(.83f,.016f,S.GearDown);
            if (Floating)
            {
                // Float displacement and damping follow the moving surface.
                // A high sink rate can still bottom the pontoons out.
                const float Next=Wave(S.Pos+S.Vel*.05,Rules.Time+.05f,Rules.Wet);
                const float Heave=Bound((Next-Wave(S.Pos,Rules.Time,Rules.Wet))*20.f,-2.3f,2.3f);
                const float Support=67.f*(.098f*PlaneUp-Alt)+10.7f*(Heave-float(S.Vel.Z));
                S.Vel.Z+=Dt*Bound(Support+Gravity*(1.f-Flow),-4.f,28.f);
            }
            S.Vel-=Side*Dot(S.Vel,Side)*Blend(Floating?3.5f:7.f,Dt);
            S.Vel*=1.f-Blend(Scrape,Dt);
            if (OnWheels)
            {
                const float Roll=Dot(S.Vel,Heading);
                const float Pressure=Pedal*Gravity*Runway*(.97f-.22f*std::abs(C.Turn))*(1.f-.18f*Flow);
                const float Resistance=Rolling(H.Surface,false)*(1.f-Throttle);
                // Hold the parking brake at rest while spooling up. Release
                // to roll out with the full thrust already available.
                const bool Park=C.Handbrake && std::abs(Forward)<.37f;
                const float Next=Park?0.f:Toward(Roll,0,Dt*(Pressure+Resistance));
                S.Vel+=Heading*(Next-Roll);
            }
            if (S.GearDown<.2f && !Wings && !Floats && !Suit && Speed>11.f && Rules.Damage)
                S.Damage=Sat(S.Damage+Dt*.095f);
        }
        Spool(S,V,Throttle,S.Rotor,Dt);
        if (PoweredRig) S.Lean=Lines;
    }
    if (RotorMode && OnWheels) NoseAngle=C.Turn*26.f/(1.f+Speed*.17f);
    S.Steer=Mix(S.Steer,NoseAngle,Blend(11.f,Dt));
    for (FWheel& W:S.Wheels)
    {
        W.Contact=OnWheels && S.Grounded;
        W.Speed=W.Contact?Dot(S.Vel,Heading):Toward(W.Speed,0,Dt*(S.GearRetracted?16.f:4.f));
        W.Spin+=W.Speed*Dt/V.WheelRadius;
    }
    S.Pos+=S.Vel*Dt;
    const double Floor=H.Point.Z-(Floating?.145:0.);
    if (H.Hit && S.Pos.Z<Floor)
    {
        HitDamage(S,Rules,float(-S.Vel.Z)*(Floating?.67f:Skids?1.08f:2.f-S.GearDown));
        S.Pos.Z=Floor;
        if (S.Vel.Z<0) S.Vel.Z=0;
    }
}

static FSailForce Sail(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,
                       FVector Forward,FVector Right,float Throttle,float Dt)
{
    // A shared, slowly veering breeze keeps two nearby skippers in the same
    // air. Trim against the apparent wind, including the boat's own motion.
    const float Bearing=1.03f+.23f*std::sin(.065f*Rules.Time+.00061f*float(S.Pos.Y));
    const float Gust=1.f+.11f*std::sin(.43f*Rules.Time-.009f*float(S.Pos.X))+.2f*Rules.Wet;
    const FVector Direction(std::cos(Bearing),std::sin(Bearing),0);
    const FVector Wind=Direction*(15.f*Gust)-S.Vel;
    const float Across=Dot(Wind,Right), Tail=Dot(Direction,Forward);
    const float WindAngle=std::atan2(std::abs(Across),-Dot(Wind,Forward))*Deg;
    const float Sheet=Bound(WindAngle*.49f,4.f,82.f);
    const float Tack=std::abs(Across)>.7f?-Sign(Across):Sign(S.Trim);
    const float Fullness=C.Handbrake?0.f:Sat(Throttle)*Sat((Tail+.96f)*3.8f);
    S.Deployed=Toward(S.Deployed,Fullness,Dt*(Fullness>S.Deployed?1.17f:2.5f));
    S.Trim=Toward(S.Trim,Tack*Sheet*S.Deployed,Dt*93.f);
    // A broad reach is fastest. The auxiliary drive keeps reverse and
    // harbour manoeuvres available when pointing straight into the wind.
    const float Polar=.53f+.44f*std::abs(Dot(Direction,Right))+.16f*Tail;
    const float Set=S.Deployed*Gust*Bound(1.f-std::abs(Tack*Sheet-S.Trim)/105.f,.13f,1.f);
    const float Leeway=Bound(Across*.076f,-1,1)*Set;
    if (V.Ability==TEXT("proa"))
    {
        // Hike to windward to keep the foil vertical. With the stick at
        // rest the sailor takes some of the load, leaving room to trim.
        const float Crew=std::abs(C.Roll)>.05f?C.Roll:-.41f*Leeway;
        S.Lean=Toward(S.Lean,35.f*Bound(Crew,-1,1),Dt*118.f);
        const float Heel=.414f*Leeway+.36f*S.Lean/35.f;
        const float Upright=Sat(1.f-1.52f*std::abs(Heel));
        const float Pull=Polar*Set*(.71f+.28f*Upright);
        return {Throttle<0?Throttle:.2f*Throttle+Pull,Leeway*Mix(1.85f,.85f,Upright),Heel};
    }
    const bool Cat=V.Width>V.Length*.43f;
    return {Throttle<0?Throttle:.2f*Throttle+.9f*Polar*Set,Leeway*1.7f,
            Leeway*(Cat?.18f:.39f)+C.Roll*.21f};
}

// Near the beach the bow meets the bank before the middle of the hull.
// Track the rising surface through that interval, then carry the approach
// speed into the rolling direction as the suspension takes the load.
static void Shoreline(FState& S,const FSpec& V,const FRules& Rules,float Dt,
                      FProbe Probe,const FGround& H,bool Wet)
{
    const bool Recent=S.InWater || (S.Surface==ESurface::Water && S.AirTime<.21f);
    if (!Recent || S.CrashTime>0 || !H.Hit || S.Pos.Z>Rules.Water+1.25 ||
        S.Pos.Z<Rules.Water-1.2 || (V.Ability==TEXT("quadboat") && S.AbilityTime>1.15f)) return;
    const FVector Up=FVector::UpVector;
    const FVector F=Horizontal(S);
    const FVector Travel=Unit(InPlane(S.Vel,Up),F);
    const float Speed=float(S.Vel.Size2D());
    if (Wet)
    {
        const float Look=Bound(V.Wheelbase*.56f+Speed*.15f,2.f,9.f);
        const FVector Ahead=S.Pos+Travel*Look;
        const FGround Bank=Probe(FVector(Ahead.X,Ahead.Y,Rules.Water+3.),-Up,4.5f);
        if (!Bank.Hit || Bank.Surface==ESurface::Water || Bank.Normal.Z<.82f) return;
        const float Grade=-Dot(Travel,Bank.Normal)/float(Bank.Normal.Z);
        const float Rise=float(Bank.Point.Z)-Rules.Water;
        if (Grade<.012f || Rise<0 || Rise>Grade*Look+.43f) return;
        const float Approach=Sat(Rise/(Grade*Look));
        const float Height=Rules.Water+FMath::Min(.42f,.19f*Grade*Look)*Approach*Approach;
        const float Heave=Bound(Height-float(S.Pos.Z),-.28f,.58f)*9.f;
        const float Goal=Bound((.71f*Speed*Grade+Heave)*Approach,-1.f,13.f);
        const float Rate=Blend(24.f*Approach,Dt);
        if (S.Vel.Z<Goal)
        {
            const float Lift=Mix(float(S.Vel.Z),Goal,Rate);
            const float Cost=FMath::Max(0.f,Lift*Lift-float(S.Vel.Z*S.Vel.Z));
            S.Vel-=Travel*FMath::Min(.14f*Speed,Cost/(2.f*Speed+.1f));
            S.Vel.Z=Lift;
        }
        // A wave trough cannot carry the hull under the rising seabed.
        const float Floor=Rules.Water-.062f-.59f*(1.f-Approach);
        if (!S.Engaged && S.Pos.Z<Floor) S.Pos.Z=Mix(float(S.Pos.Z),Floor,Rate);
        const float Incline=std::atan(Grade)*Dot(F,Travel);
        SetAttitude(S,F,Mix(PitchOf(S),Incline,.74f*Rate),Mix(BankOf(S),0,Rate));
        return;
    }
    if (H.Surface==ESurface::Water || H.Normal.Z<.78 || H.Point.Z>Rules.Water+.85) return;
    const float Clearance=float(S.Pos.Z-H.Point.Z);
    if (Clearance>.74f || Clearance< -1.2f) return;
    const FVector N=H.Normal, Direction=Unit(InPlane(S.Vel,N),F);
    const float Impact=Dot(S.Vel,N);
    if (Impact>2.f) return;
    const float Preserve=std::sqrt(FMath::Max(0.f,float(S.Vel.SizeSquared())-.27f*Impact*Impact));
    const float Settle=Bound(-Clearance*5.f,-2.9f,1.1f);
    S.Vel=Direction*Preserve+N*Settle;
    S.Rot=FRotationMatrix::MakeFromXZ(F,N).ToQuat();
    S.Omega=N*Dot(S.Omega,N);
    S.Support=N;
    S.Grounded=true;
    S.InWater=false;
    const float Roll=Dot(S.Vel,S.Rot.GetForwardVector());
    for (FWheel& W:S.Wheels)
    {
        W.Deflection=0;
        W.Speed=Roll;
        W.Slip=W.SlipAngle=0;
    }
}

static void Water(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,float Dt,
                  FProbe Probe,const FGround& H,bool Launch)
{
    const bool Quad=V.Ability==TEXT("quadboat");
    const bool Amph=V.Kind==EKind::Amphibian, Ski=V.Ability==TEXT("jetski") || Quad;
    const bool Proa=V.Ability==TEXT("proa");
    const bool Sailing=Proa || V.Ability==TEXT("sail");
    const bool Paddle=V.Ability==TEXT("paddle"), Scooter=V.Ability==TEXT("scooter");
    const bool RocketBoat=V.Ability==TEXT("rocket");
    const bool FoilCar=V.Ability==TEXT("hydrocar");
    const bool Airboat=V.Ability==TEXT("airboat"), Foil=V.Ability==TEXT("foil") || FoilCar || Proa, Hydro=V.Ability==TEXT("hydro");
    // On a proa Trim is the sheet angle, independent of foil extension.
    float& Extension=Proa?S.Transition:S.Trim;
    const bool Pedal=Foil && V.Power<3.f;
    const bool Diving=V.Kind==EKind::Sub || (Amph && S.Engaged && !Quad && !FoilCar);
    const FVector Up=FVector::UpVector, F=Horizontal(S), R=Cross(Up,F);
    const float U=Dot(S.Vel,F), L=Dot(S.Vel,R);
    float VZ=float(S.Vel.Z);
    const float Top=V.WaterSpeed(Diving);
    const float Speed=std::abs(U), Ratio=Sat(Speed/Top);
    const bool Beach=H.Hit && H.Surface!=ESurface::Water && H.Point.Z>=Rules.Water-.08f;
    const float Bank=BankOf(S);
    const float Fore=.37f*V.Length, Span=.36f*V.Width;
    const auto Surface=[&](FVector Point){return Rules.Water+Wave(Point,Rules.Time,Rules.Wet);};
    float Height=Beach?float(H.Point.Z):Surface(S.Pos);
    if (Amph && !Diving && !Beach)
    {
        // At planing speed a long, broad floor bridges adjacent crests.
        const float Ends=.5f*(Surface(S.Pos+F*Fore)+Surface(S.Pos-F*Fore));
        Height=Mix(Mix(Height,Ends,.54f),Rules.Water,Ratio*(.14f+.25f*Rules.Wet));
    }
    float Slope=0, CrossSlope=0, Lift=0;
    if (Foil || Hydro)
    {
        // A hydroplane rides on two forward sponsons and the tail. A foil
        // rises farther, unloading its hull while the wings stay submerged.
        const float Rise=Pedal?(U-2.8f)/5.5f:Proa?(U-6.8f)/9.6f:(U-7.f)/(Foil?15.f:29.f);
        float Landing=0;
        if (FoilCar && U>7.f)
        {
            // At race speed the struts need several car lengths to fold.
            // Extrapolate a sloping bank back to its waterline, rejecting
            // level bridge decks and walls that the hull cannot climb.
            const float Look=Bound(U*.62f,6.f,46.f);
            const FVector Ahead=S.Pos+F*Look;
            const float Scan=2.f+.64f*Look;
            const FGround Ramp=Probe(FVector(Ahead.X,Ahead.Y,Rules.Water+Scan),-Up,Scan+1.f);
            if (Ramp.Hit && Ramp.Surface!=ESurface::Water && Ramp.Normal.Z>.82)
            {
                const float Grade=-Dot(F,Ramp.Normal)/float(Ramp.Normal.Z);
                const float Elevation=float(Ramp.Point.Z)-Rules.Water;
                if (Grade>.012f && Elevation>=0 && Elevation<=Grade*Look+.43f)
                    Landing=Sat(2.1f*Elevation/(Grade*Look));
            }
        }
        const float Target=Beach?0.f:Sat(Rise)*Sat((.89f-std::abs(Bank))*2.7f)*(1.f-Landing);
        Extension=Mix(Extension,Target,Blend(Landing>0?11.f:Foil?2.65f:5.4f,Dt));
        Lift=Extension*(Proa?.8f:Pedal?.56f:FoilCar?.59f:Foil?.76f:.18f);
        if (!Beach)
        {
            const FVector Bow=S.Pos+F*Fore;
            const float Left=Surface(Bow-R*Span), Right=Surface(Bow+R*Span), Tail=Surface(S.Pos-F*Fore);
            const float Front=.5f*(Left+Right);
            Height=Mix(Height,.5f*(Front+Tail),Extension);
            Height=Mix(Height,Rules.Water,Landing);
            const float Sensitivity=Foil?1.f-.74f*Extension:1.f;
            Slope=(Front-Tail)/(2*Fore)*Sensitivity;
            CrossSlope=(Left-Right)/(2*Span)*Sensitivity;
        }
    }
    const float Planing=Diving || Sailing || Paddle?0.f:Sat(Ratio*2.9f);
    const float Draft=Bound(.076f*V.Height,.08f,.33f);
    const float Gap=float(S.Pos.Z)-Height-(Beach?0.f:Planing*Draft+Lift);
    // A partially submerged hull still displaces water through small wave
    // crests. Avoid switching drive modes for a single unloaded sample.
    const float Crest=Amph && S.InWater && !Diving?.15f+.18f*Rules.Wet:0.f;
    const bool Wet=!Beach && Gap<.31f+Lift*.43f+Crest;
    const bool Touch=Beach && Gap<.25f;
    if (!Diving && Wet && std::abs(Bank)>1.52f && S.CrashTime<=0)
    {
        S.CrashTime=1.9f;
        HitDamage(S,Rules,Speed*.44f);
    }
    if (S.CrashTime>0)
    {
        S.Vel*=1.f-Blend(3.f,Dt);
        S.Pos+=S.Vel*Dt;
        S.Pos.Z=Mix(float(S.Pos.Z),Height,Blend(15.f,Dt));
        S.CrashTime=Toward(S.CrashTime,0,Dt);
        const float TurnOver=Sat((S.CrashTime-.21f)*1.42f);
        const float Target=Sign(Bank)*3.12f*TurnOver*TurnOver*(3-2*TurnOver);
        SetAttitude(S,F,Mix(PitchOf(S),0,Blend(8,Dt)),Mix(Bank,Target,Blend(13,Dt)));
        S.Omega=FVector::ZeroVector;
        S.AirTime=0;
        S.InWater=Wet;
        return;
    }
    if (Wet && !S.InWater && (S.AirTime>.22f || (Amph && !Diving)) && VZ<-3.f)
    {
        // The hull displaces water on re-entry before its suspension in the
        // waves takes over. Keep a transformed boat from diving through the sea.
        if (S.AirTime>.22f) HitDamage(S,Rules,-VZ*.48f);
        const float Entry=Amph && !Diving?Blend(35.f+Rules.Assist*15.f,Dt):Rules.Assist;
        VZ=Mix(VZ,Bound(VZ*.28f,-5.f,-2.f),Entry);
        S.Vel.Z=VZ;
    }
    S.InWater=Wet;
    S.Grounded=Touch;
    S.Surface=Beach?H.Surface:ESurface::Water;
    S.AirTime=Wet || Touch?0:S.AirTime+Dt;
    if (Amph)
    {
        for (FWheel& W:S.Wheels)
        {
            W.Contact=false;
            W.Load=W.Slip=W.SlipAngle=W.Deflection=0;
            W.Speed=Toward(W.Speed,0,Dt*16.f);
            W.Spin+=W.Speed*Dt/V.WheelRadius;
        }
    }
    S.Gear=Reverse(S,C,U,Dt)?-1:1;
    const float Throttle=S.Gear<0?-.48f*C.Brake:C.Gas;
    if (Airboat) S.Rotor=Mix(S.Rotor,Sat(.14f+.86f*std::abs(Throttle)),Blend(3.7f,Dt));
    float Drive=Throttle, Differential=0.f;
    if (Paddle)
    {
        // Independent port and starboard wheels can turn in opposition
        // for a stationary pivot, even with the rudder out of the stream.
        const float Split=C.Turn*Mix(.74f,.33f,Ratio);
        const float Common=Throttle*(1.f-std::abs(Split));
        for (int32 I=0;I<2;++I)
        {
            FWheel& W=S.Wheels[I];
            const float Demand=Common+(I==0?Split:-Split);
            W.Speed=Mix(W.Speed,Demand*Top,Blend(2.45f,Dt));
            W.Spin+=W.Speed*Dt/V.WheelRadius;
        }
        Drive=.5f*(S.Wheels[0].Speed+S.Wheels[1].Speed)/Top;
        Differential=.5f*(S.Wheels[0].Speed-S.Wheels[1].Speed)/Top;
        S.Rotor=Sat(std::abs(Drive)+std::abs(Differential));
    }
    if (Scooter)
    {
        const float Kick=Sat(std::abs(Throttle)+.74f*std::abs(C.Lift)+.52f*std::abs(C.Pitch));
        S.Rotor=Mix(S.Rotor,Kick,Blend(4.3f,Dt));
        S.Trim=std::fmod(S.Trim+Dt*UE_TWO_PI*(.63f+.71f*S.Rotor),float(UE_TWO_PI));
        Drive*=1.f+.073f*S.Rotor*std::sin(2.f*S.Trim);
    }
    const float Weight=Bound(std::pow(1960.f/V.Mass,.14f),.67f,1.08f);
    const float MassAccel=Paddle?3.73f:Scooter?4.27f:Pedal?Bound(1.f+109.f*V.Power/V.Mass,1.f,2.7f):
        Sailing?Bound(2.9f+78.f*V.Power/V.Mass,3.f,6.6f):
        Weight*Bound(7.1f+14.f*V.Power/V.Mass,6.1f,16.f);
    const FSailForce Rig=Sailing?Sail(S,V,C,Rules,F,R,Throttle,Dt):FSailForce{Drive,0,0};
    const float Thrust=MassAccel*Rig.Drive*(Rules.Damage?1-.58f*S.Damage:1.f)*(Airboat?S.Rotor:1.f);
    const float Brake=S.Gear>0?C.Brake:0;
    const float Steering=(Ski?2.12f:Diving?.91f:Sailing?.94f:Airboat?1.7f:Hydro?1.16f:1.39f)*Weight/(1.f+Speed*.025f);
    const float Rudder=Airboat?U*.14f+S.Rotor*S.Gear:U*.24f;
    float YawGoal=C.Turn*Steering*Bound(Rudder,-1,1);
    if (Paddle) YawGoal=Differential*.86f+.18f*YawGoal;
    if (Scooter) YawGoal=C.Turn*1.52f/(1.f+.019f*Speed);
    // At speed the hull can rotate faster than its path curves, especially
    // across a wave crest. Ease the rudder into the actual track and let
    // the submerged edge bite on re-entry. Keep the pivot brake available.
    const float KeelLimit=V.Grip*(Ski?31.f:Hydro?28.f:Foil?27.f:Airboat?19.f:Diving?21.f:24.f);
    if (U>3 && !Diving && !Sailing && !C.Handbrake && !Beach)
    {
        const float Drift=std::atan2(L,U+1.f);
        const float Balance=Sat(Rules.Assist)*Sat((U-3.f)*.097f)*Sat((std::abs(Drift)-.09f)*5.8f);
        const float Limit=KeelLimit/(U+2.f);
        const float Catch=Bound(Drift,-.65f,.65f)*(Airboat?.68f:1.18f);
        YawGoal=Mix(YawGoal,Bound(YawGoal,-Limit,Limit)+Catch,Balance);
        if (!Wet && !Airboat) YawGoal*=.31f;
    }
    const float DragScale=Foil?Mix(1.44f,.93f,Extension):Hydro?Mix(1.23f,.95f,Extension):1.f;
    const float WaterDrag=MassAccel*(FoilCar?1.f:V.Drag)*DragScale*U*Speed/(Top*Top);
    const float Skin=(Foil || Hydro)?Mix(.037f,.012f,Extension):.028f;
    const float Resist=(C.Handbrake?1.4f:Skin)+Brake*.77f;
    const float Response=Scooter?5.4f:Paddle?1.77f:Airboat?4.1f:Wet?(Ski?6.9f:Diving?2.2f:Sailing?1.83f:3.5f)*Weight:1.2f;
    const float Yaw=Mix(Dot(S.Omega,Up),YawGoal,Blend(Response,Dt));
    const FVector Forward=FQuat(Up,Yaw*Dt).RotateVector(F);
    const float Rocket=RocketBoat && C.Special && S.Boosting?Sat((1.53f-Speed/Top)*2.8f):0.f;
    const float ExtraForce=Extra(S,Rules,C.Brake,Pedal?.22f*Sat((1.45f-Speed/Top)*1.7f):1.f+1.83f*Rocket);
    float Pitch=PitchOf(S), NextBank=Bank;
    if (Wet)
    {
        if (!Foil && !Hydro && !Diving)
        {
            Slope=(Surface(S.Pos+F*Fore)-Surface(S.Pos-F*Fore))/(2*Fore);
            CrossSlope=(Surface(S.Pos-R*Span)-Surface(S.Pos+R*Span))/(2*Span);
        }
        float Vertical=0;
        if (Diving)
        {
            const float Heave=Bound(C.Lift+.75f*C.Pitch,-1,1);
            const float LimitUp=Bound(-Gap*2.1f,-6,10);
            const float Climb=Bound(Heave*(Scooter?6.25f:10.f),-11,LimitUp);
            Vertical=Bound((Climb-VZ)*3.2f,-17,19);
            Pitch=Mix(Pitch,Scooter?.59f*Climb/6.25f:.36f*Heave,Blend(Scooter?4.7f:2.7f,Dt));
            NextBank=Mix(Bank,Yaw*.33f+(Scooter?C.Roll*.48f:0.f),Blend(Scooter?4.1f:2.4f,Dt));
        }
        else
        {
            const float WaveRate=Bound(U*Slope-L*CrossSlope,-4,4)*(Amph?1.f-.62f*Ratio:1.f);
            const float Pull=Sat(C.Pitch)*Planing*Sat(Slope*26.f)*Sat(Ratio*2.f);
            const float Buoyancy=-Gap*(Amph?64.f:85.f)+(Amph?15.f:13.f)*(.65f*WaveRate-VZ)+Pull*(Ski?46.f:26.f);
            const float Displacement=Amph?54.f+FMath::Square(Bound(VZ,-12.f,0.f)):41.f;
            Vertical=Bound(Buoyancy,-G*Rules.Gravity,Displacement);
            float BowRise=Planing*(.04f+.105f*(1.f-Ratio))+(Paddle?.014f:.047f)*Throttle+.074f*Rocket;
            if (Foil || Hydro) BowRise=Mix(BowRise,Foil?.016f:.049f,Extension);
            Pitch=Mix(Pitch,Bound(Slope+BowRise+.21f*C.Pitch,-.31f,.46f),Blend(7,Dt));
            const float Lean=Paddle?.094f:Ski?.72f:Airboat?.16f:Hydro?.11f:Foil?.46f:.34f;
            const float Heel=Sailing?Rig.Heel:C.Turn*Ratio*Lean+C.Roll*.37f;
            NextBank=Mix(Bank,Heel+CrossSlope,Blend(5,Dt));
        }
        const float Keel=Bound(-L*(Ski?4.2f:Diving?2.1f:Airboat?1.97f:Foil?4.18f:3.6f),-KeelLimit,KeelLimit);
        S.Vel+=Dt*(F*(Thrust-WaterDrag-U*Resist+ExtraForce)+R*(Keel+Rig.Side)+Up*Vertical);
    }
    else if (Touch && Airboat)
    {
        // Air thrust and rudders keep working on mud and sand. Side slip is
        // deliberately higher than a keel's. Use the hull normal on slopes.
        const float Drag=U*(.20f+.023f*Speed+Resist);
        S.Vel+=Dt*(F*(Thrust*.79f-Drag+.42f*ExtraForce)-R*(L*1.46f)-InPlane(Up,H.Normal)*G);
        S.Vel=InPlane(S.Vel,H.Normal);
        S.Pos.Z=Height;
        Pitch=Mix(Pitch,-Dot(F,H.Normal),Blend(8,Dt));
        NextBank=Mix(Bank,Dot(R,H.Normal),Blend(8,Dt));
    }
    else if (Touch)
    {
        S.Vel*=1.f-Blend(2.8f,Dt);
        S.Vel+=F*(Thrust*.28f*Dt);
        S.Vel.Z=0;
        S.Pos.Z=Height;
        Pitch=Mix(Pitch,0,Blend(6,Dt));
        NextBank=Mix(Bank,0,Blend(6,Dt));
    }
    else
    {
        S.Vel.Z-=G*Rules.Gravity*Dt;
        if (Rocket>0) S.Vel+=S.Rot.GetForwardVector()*(ExtraForce*Dt);
        Pitch=Bound(Pitch+C.Pitch*Dt*1.91f,-1.22f,1.22f);
        NextBank+=C.Roll*Dt*2.47f;
        if (!Diving && Gap<2.8f)
        {
            // A momentary hop over a crest should not turn a held lean into
            // a full barrel roll. Full controls still permit a deliberate flip.
            const float Assist=Sat(Rules.Assist)*Sat((2.8f-Gap)*.67f);
            const float RollHold=Assist*Sat((.92f-std::abs(C.Roll))*3.4f);
            const float PitchHold=Assist*Sat((.93f-std::abs(C.Pitch))*3.3f);
            const float Heel=C.Roll*.48f+C.Turn*(Ski?.48f:.28f)*Ratio;
            NextBank=Mix(NextBank,Heel,Blend(5.4f*RollHold,Dt));
            Pitch=Mix(Pitch,.05f+C.Pitch*.29f,Blend(5.2f*PitchHold,Dt));
        }
    }
    S.Omega=Up*Yaw;
    SetAttitude(S,Forward,Pitch,NextBank);
    if (Wet && Launch && Quad && S.AbilityTime<=0 && U>4.f)
    {
        // A short water jet lifts the bow. Retain steering in flight and
        // the normal hull response when the quad drops onto the next wave.
        S.Vel.Z=Bound(5.4f+U*.129f,5.4f,10.4f);
        S.AbilityTime=2.65f;
        S.InWater=false;
    }
    S.Pos+=S.Vel*Dt;
    if (S.Pos.Z<Rules.Water-.75f)
    {
        const FGround Bottom=Probe(S.Pos+Up*.64,-Up,2.4f);
        const float Floor=Bottom.Hit && Bottom.Surface!=ESurface::Water ?
            float(Bottom.Point.Z)+.36f:Rules.Water-54.f;
        if (S.Pos.Z<Floor)
        {
            HitDamage(S,Rules,-VZ);
            S.Pos.Z=Floor;
            if (S.Vel.Z<0) S.Vel.Z=0;
        }
    }
    const float Motor=Airboat || Paddle || Scooter?S.Rotor:Sailing?.22f*std::abs(Throttle):Sat(.71f*Ratio+.37f*std::abs(Throttle));
    const float CrewLean=S.Lean;
    Spool(S,V,std::abs(Throttle),Motor,Dt);
    if (Proa) S.Lean=CrewLean;
    S.Slip=Deg*std::atan2(L,Speed+1.f);
    S.Steer=C.Turn*V.Steer;
}
} // namespace Dynamics

void FControls::SampleTurn(float Keys,float Stick,const FSpec& V,const FState& S,float Assist,float Dt)
{
    using namespace Dynamics;
    if (Keys*KeyHold<=0) KeyHold=0;
    const float Step=Bound(Dt,0,.1f);
    const float Held=std::abs(KeyHold)+.5f*Step;
    KeyHold=Bound(KeyHold+Keys*Step,-1,1);
    // A key has no travel of its own. Give the initial tap a smaller angle
    // as available cornering force increases, retaining full lock on hold.
    // Analog steering and the bike's bar-and-lean response are independent.
    if (Keys!=0 && S.Grounded && !S.InWater && Assist>0 &&
        (V.Kind==EKind::Car || V.Kind==EKind::Amphibian) &&
        !Handbrake && S.Drift<.05f && S.Slip*Keys<4.f)
    {
        const float Grip=Bound(S.Grip,.3f,2.6f);
        const float Load=Grip*(1.f+V.Aero*S.Speed*S.Speed/(V.Mass*G));
        const float Response=Sat((Load-1.22f)*.48f);
        const float Strength=Sat(Assist)*Sat((S.Speed-10.f)/14.f)*Sat((Grip-.54f)*1.86f);
        const float T=Sat(Held/Mix(.18f,.32f,Response));
        const float Lock=Mix(Mix(.55f,.12f,Response),1,T*T*(3.f-2.f*T));
        Keys*=Mix(1.f,Lock,Strength);
    }
    Turn=Bound(Keys+Stick,-1,1);
}

void ReactToImpact(FState& S,const FSpec& V,const FVector& DeltaVelocity)
{
    using namespace Dynamics;
    if (V.Kind!=EKind::Bike || V.Ability==TEXT("sidecar") || !S.Grounded ||
        S.CrashTime>0 || S.InWater || DeltaVelocity.SizeSquared()<6.25) return;
    // Contact resolution already transferred momentum and damage. Only the
    // rider's balance and the bike's rotation need a response here.
    const FVector F=S.Rot.GetForwardVector(), R=S.Rot.GetRightVector();
    const float Speed=Dot(S.Vel-DeltaVelocity,F);
    const float Weight=Sat((Speed-1.f)*.13f)*(1.f-.58f*Sat(S.Guide));
    const float Side=Dot(DeltaVelocity,R)*Weight;
    const float Stop=Bound(-Dot(DeltaVelocity,F),0,FMath::Max(0.f,Speed*1.24f))*Weight;
    const float Shift=Sign(Side)*FMath::Max(0.f,std::abs(Side)-2.5f);
    if (std::abs(Shift)>5 && std::abs(S.RiderJolt)<4) S.RiderGrace=.29f;
    S.RiderJolt=Bound(S.RiderJolt+Shift,-19,19);
    S.Omega+=R*Bound((Stop-2.f)*.11f,0,2.3f);
    if (Stop>21.f || std::abs(Side)>20.f)
    {
        // A hard frontal stop pitches the rider forward. A broadside sweeps
        // the wheels away. Both use the same finite tumble and recovery.
        const bool Frontal=Stop>std::abs(Side);
        S.CrashTime=1.36f;
        S.RiderJolt=0;
        S.Omega=Frontal?R*2.37f+F*Bound(Side*.24f,-1.15f,1.15f):F*(Sign(Side)*5.8f)+R;
        S.Rot*=FQuat(FVector::ForwardVector,-S.Lean*Rad);
        S.Lean=0;
        S.Vel+=S.Support*1.65f;
        S.Grounded=false;
    }
}

void Simulate(FState& S,const FSpec& V,const FControls& C,const FRules& Rules,float Dt,FProbe Probe)
{
    using namespace Dynamics;
    if (Dt<=0) return;
    if (!S.Initialized)
    {
        S.Initialized=true;
        S.Support=S.Rot.GetUpVector();
        if (S.Vel.Size()>5 && V.Ability!=TEXT("fan") && V.Ability!=TEXT("combine"))
            S.Rotor=FMath::Max(S.Rotor,.73f);
        const float Speed=Dot(S.Vel,S.Rot.GetForwardVector());
        // A transformation can hand a newly spawned car full racing speed.
        // Catch the driveline in a legal gear instead of rattling through
        // every lower ratio. Preserve any ratio already staged on the grid.
        if (Speed>0 && V.HasGearbox() && !V.Pedals() && S.Gear==1 && S.ShiftTime<=0 && S.LaunchTime<=0)
        {
            const float Step=GearStep(V);
            float Rev=Speed*V.Ratio/V.TopSpeed*std::pow(Step,float(V.Gears-1));
            if (Rev>1.f)
            {
                while (S.Gear<V.Gears && Rev>.94f) {++S.Gear;Rev/=Step;}
                S.Rpm=Bound(Rev,.12f,1.f)*V.Redline;
            }
        }
        for (FWheel& W:S.Wheels) W.Speed=Speed;
        if (FAxles(V).Count()>4) for (FWheel& W:S.Tandem) W.Speed=Speed;
    }
    const FVector OldVelocity=S.Vel;
    const bool Action=C.Special && !S.PrevSpecial;
    const bool GearEdge=C.Gear && !S.PrevGear;
    S.PrevSpecial=C.Special;
    S.PrevGear=C.Gear;
    S.AbilityTime=Toward(S.AbilityTime,0,Dt);
    // Cooling continues while airborne. Airflow through the wheel and
    // wet roads increase heat loss, with radiation strongest at high heat.
    const float Vent=S.InWater?.94f:.0065f+.00032f*S.Speed+.028f*Rules.Wet;
    for (float& Temp:S.Disc)
    {
        const float Heat=Temp-20.f;
        Temp-=Heat*Sat(Dt*(Vent+Heat*Heat*.000000026f));
    }
    S.PullUp=Toward(S.PullUp,0,3.1f*Dt);
    S.RiderGrace=Toward(S.RiderGrace,0,Dt);
    S.HillHold=Toward(S.HillHold,0,Dt);
    S.LaunchTime=Toward(S.LaunchTime,0,Dt);
    if (S.LaunchTime<=0) S.LaunchCharge=0;
    S.TrickCatch=Toward(S.TrickCatch,0,Dt);
    if (S.CrashTime>0 || S.InWater)
    {
        S.TrickLeft=S.TrickRate=S.TrickCatch=0;
        S.TrickAxis=0;
    }
    S.PadTime=Toward(S.PadTime,0,Dt);
    S.BoostWait=Toward(S.BoostWait,0,Dt);
    const bool Rocket=V.Ability==TEXT("rocket") && C.Special;
    const bool Bicycle=V.Pedals();
    const bool Request=Bicycle?PedalStroke(S,C,Dt):C.Boost || Rocket;
    S.Boosting=Request && S.Boost>0 && Rules.Boost>0 && (S.Boosting || S.Boost>.085f);
    if (S.Boosting)
    {
        S.Boost=Sat(S.Boost-Dt*(Rocket?.367f:Bicycle?.238f-.059f*S.Sprint:.238f));
        S.BoostWait=1.23f;
    }
    else if (S.BoostWait<=0) S.Boost=Sat(S.Boost+Dt*.111f);
    const bool Wings=V.Ability==TEXT("wings"), VTOL=VerticalJet(V);
    const bool Chute=V.Ability==TEXT("chute"), Amph=V.Kind==EKind::Amphibian;
    const bool Trident=V.Ability==TEXT("trident"), Hook=V.Ability==TEXT("grapple");
    if (Hook) Grapple(S,C,Action,Dt,Probe);
    if (V.Ability==TEXT("magnet")) S.Engaged=C.Special;
    const bool Loader=V.Ability==TEXT("dozer");
    const bool Quad=V.Ability==TEXT("quadboat");
    const bool Sprayer=V.Ability==TEXT("sprayer");
    const bool Combine=V.Ability==TEXT("combine");
    const bool Tipper=V.Ability==TEXT("tipper");
    const bool Hinge=V.Ability==TEXT("hinge");
    const bool SlidingAxles=V.Ability==TEXT("wheelbase");
    const bool Fan=V.Ability==TEXT("fan");
    const bool FoilCar=V.Ability==TEXT("hydrocar");
    const bool Smoke=V.Ability==TEXT("aerobatic") || V.Ability==TEXT("aeroheli");
    const bool Suit=V.Ability==TEXT("wingsuit");
    if (Action && (Wings || VTOL || Chute || (Amph && !Quad && !FoilCar) || Loader || Sprayer || Fan || Smoke || Suit ||
        Hinge || Combine || SlidingAxles || (Tipper && (S.Engaged || S.Vel.SizeSquared()<25.))))
    {
        S.Engaged=!S.Engaged;
        if (Wings && S.Engaged && S.Grounded)
        {
            S.Grounded=false;
            S.Vel.Z+=9.5;
            S.Pos.Z+=.38;
        }
        if (Trident)
        {
            // Kick the hull clear of the surface while the fans unfold.
            S.AbilityTime=0;
            if (S.Engaged)
            {
                S.Rotor=Bound(S.Rotor,.68f,1.f);
                if (S.Grounded || S.InWater || S.AirTime<.03f)
                {
                    S.AbilityTime=.81f;
                    S.Pos.Z+=.22;
                    S.Vel.Z=FMath::Max(3.5,S.Vel.Z);
                }
            }
            S.Grounded=S.InWater=false;
            S.Omega*=.3;
        }
    }
    const bool Canopy=V.Ability==TEXT("canopy");
    if (Fan) S.Rotor=Toward(S.Rotor,S.Engaged?1.f:0.f,Dt*(S.Engaged?2.85f:1.59f));
    if (Tipper && S.Vel.SizeSquared()>64.) S.Engaged=false;
    if (Combine) S.Rotor=Toward(S.Rotor,S.Engaged?Sat(S.Deployed*2.f):0.f,Dt*(S.Engaged?1.46f:.83f));
    if (V.Ability!=TEXT("sail") && V.Ability!=TEXT("icesail") && V.Ability!=TEXT("proa") &&
        V.Ability!=TEXT("paramotor") && !Canopy && !Hook)
    {
        const float Rate=SlidingAxles?Mix(1.25f,.65f,Sat(S.Speed*.017f)):
            Sprayer?.63f:Loader || Combine || Tipper?(S.Engaged?.75f:1.07f):2.6f;
        S.Deployed=Toward(S.Deployed,S.Engaged?1.f:0.f,Dt*Rate);
    }
    if (GearEdge && !Suit && (!S.Grounded || (S.InWater && V.Body==TEXT("amphfloat"))))
        S.GearRetracted=!S.GearRetracted;
    FGround H;
    bool Afloat=false;
    if (Amph || V.Sea())
    {
        H=Probe(S.Pos+FVector::UpVector*2.65,-FVector::UpVector,Quad?12.f:5.9f);
        const float Reach=Quad && S.Transition>.35f?8.5f:FoilCar && S.Transition>.1f?2.45f:1.35f;
        Afloat=(H.Hit && H.Surface==ESurface::Water && S.Pos.Z<Rules.Water+Reach) ||
            S.Pos.Z<Rules.Water-1.25;
        if (Amph && !(Trident && S.Engaged)) Shoreline(S,V,Rules,Dt,Probe,H,Afloat);
    }
    if (Trident)
    {
        S.GearRetracted=S.Engaged || Afloat;
        if (!S.Engaged) S.Rotor=Toward(S.Rotor,0,Dt*.97f);
    }
    S.GearDown=Toward(S.GearDown,S.GearRetracted?0.f:1.f,Dt*(Trident?2.8f:1.13f));
    ManualShift(S,V,C,Dt,!Afloat && !((Wings || Trident) && S.Engaged));
    if (Canopy)
    {
        Parafoil(S,V,C,Rules,Dt,Probe);
    }
    else if (V.Air() || V.Kind==EKind::Hover || ((Wings || Trident) && S.Engaged))
    {
        const bool Rotor=V.Kind==EKind::Heli || V.Kind==EKind::Hover || (VTOL && S.Engaged) || Trident;
        // During conversion the nozzles share the lift with the wings until
        // there is sufficient airspeed. A normal runway start leaves them aft.
        const bool Conversion=VTOL && !Rotor && S.Transition>0;
        const float Takeover=Conversion?Bound(V.TopSpeed*.17f,32,49):0.f;
        const float Carry=Conversion && C.Gas>.15f?Bound((Takeover-S.Speed)/19.f,0,S.Transition):0.f;
        const float TiltRate=Conversion?Mix(.43f,1.52f,Sat((S.Speed-.71f*Takeover)/22.f)):1.8f;
        const bool Gyrojet=V.Ability==TEXT("gyrojet");
        S.Transition=Toward(S.Transition,Rotor && !Trident?1.f:Carry,Dt*TiltRate*(Gyrojet?.84f:1.f));
        if (Gyrojet) S.Deployed=S.Transition;
        Flight(S,V,C,Rules,Dt,Probe,Rotor);
    }
    else if (V.Sea() || (Amph && Afloat))
    {
        if (V.Ability!=TEXT("proa")) S.Transition=Toward(S.Transition,1,Dt*2.1f);
        Water(S,V,C,Rules,Dt,Probe,H,Action);
    }
    else
    {
        S.Transition=Toward(S.Transition,0,Dt*2.1f);
        if (FoilCar) S.Trim=Toward(S.Trim,0,Dt*3.8f);
        Land(S,V,C,Rules,Dt,Probe,Action);
    }
    S.Pulled=false;
    const bool OnTyres=S.Grounded && !S.InWater && S.CrashTime<=0 && !V.Air() && !V.Sea() &&
        V.Kind!=EKind::Hover && !((Wings || Trident) && S.Engaged);
    if (!OnTyres || !Rules.ABS) S.BrakeRelease=0;
    if (!OnTyres || !Rules.TC) S.TorqueCut=0;
    if (!S.Grounded || S.InWater || S.CrashTime>0)
    {
        S.HopCharge=S.ManualTime=0;
        S.Roughness=Toward(S.Roughness,0,Dt*4.f);
        for (FWheel& W:S.Wheels) W.Rut=0;
        for (FWheel& W:S.Tandem) W.Rut=0;
    }
    S.Speed=float(S.Vel.Size());
    if (Rules.TyreRate>0 && V.HasTyres())
        S.Tyres.Cool(S.Speed,S.InWater?1.f:Rules.Wet,Dt);
    const FVector Acceleration=(S.Vel-OldVelocity)/Dt;
    S.Accel=Mix(S.Accel,Dot(Acceleration,S.Rot.GetForwardVector()),Blend(7.7f,Dt));
    S.Lateral=Mix(S.Lateral,Dot(Acceleration,S.Rot.GetRightVector()),Blend(7.7f,Dt));
}
} // namespace OD
