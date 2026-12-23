// Fast tuning tool. Includes the live fixed-step simulation, fleet loader and
// actual Unreal math. Run.ps1 -Mode brief, fleet, inputs, setup, evasion,
// contact, damage, launch, terrain, tyres, pedals, motor, tow, manual, trick, recovery, or a trace like drift:oni,
// turn:apex, hot:flux, boost:arrow, wet:rift, loop:talon, wheelie:talon,
// drop:talon, special:behemoth, brake:dart, burn:nova, pull:hammer, water:gull,
// pivot:bastion, tack:crescent, dive:axolotl, float:lifter, transition:pylon, glide:canopy.
#include "DriveSim.cpp"
#include "DriveContact.cpp"
#include "DriveTow.h"
#include "DriveTowDynamics.cpp"
#include "DriveTricks.cpp"
#include "Fleet.cpp"
#include <cstdio>

namespace
{
using namespace OD;
constexpr float Dt=1.f/120.f;
constexpr float Radius=38;
FGround Ground(const FVector& O,const FVector& D,float Range)
{
    FGround H;
    H.Hit=D.Z<0 && O.Z>=0 && O.Z<=-Range*D.Z;
    if (H.Hit) H.Point=O-D*(O.Z/D.Z);
    return H;
}
FGround Curb(const FVector& O,const FVector& D,float Range)
{
    const FVector Offset(0,0,O.X>4 && O.X<11 && O.Y>.12?.14:0.);
    auto H=Ground(O-Offset,D,Range);
    H.Point+=Offset;
    return H;
}
FGround Rumble(const FVector& O,const FVector& D,float Range)
{
    // Oblique crossing of the handling circuit's 64 mm triangular kerb.
    const double Along=O.Y+.47*O.X;
    if (Along<=0 || Along>=1.71) return Ground(O,D,Range);
    const double Grade=Along<.8?.064/.8:-.064/.91;
    const double Height=Along<.8?Along*Grade:(Along-1.71)*Grade;
    FGround H=Ground(O-FVector::UpVector*Height,D,Range);
    H.Point.Z+=Height;
    H.Normal=FVector(-.47*Grade,-Grade,1).GetSafeNormal();
    return H;
}
FGround Loop(const FVector& O,const FVector& D,float Range)
{
    // Circular track with an inside radius of 38 m.
    FGround H;
    const double B=O.X*D.X+(O.Z-Radius)*D.Z;
    const double A=D.X*D.X+D.Z*D.Z;
    const double C=O.X*O.X+(O.Z-Radius)*(O.Z-Radius)-Radius*Radius;
    const double Q=B*B-A*C;
    if (Q<0 || A<.001) return H;
    const double T=(std::sqrt(Q)-B)/A;
    if (T<0 || T>Range) return H;
    H.Hit=true;
    H.Point=O+D*T;
    H.Normal=FVector(-H.Point.X,0,Radius-H.Point.Z).GetSafeNormal();
    H.Surface=ESurface::Stunt;
    H.Magnet=1;
    return H;
}
FGround Ocean(const FVector& O,const FVector& D,float Range)
{
    FGround H=Ground(O,D,Range);
    H.Surface=ESurface::Water;
    return H;
}
FState Spawn(float Speed=0, float Height=0)
{
    FState S;
    S.Pos.Z=Height;
    S.Vel.X=Speed;
    return S;
}
bool Healthy(const FState& S)
{
    return !S.Pos.ContainsNaN() && !S.Vel.ContainsNaN() && !S.Rot.ContainsNaN() &&
        S.Rot.IsNormalized() && S.Speed<1000;
}
void Trace(const FState& S,int I)
{
    const FVector H=S.Rot.GetForwardVector();
    const FVector U=S.Rot.GetUpVector();
    std::printf("%5.2f  p%7.1f%7.1f%6.2f  v=%5.1f vz=%5.1f heading=%6.1f pitch=%5.1f upZ=%4.2f  "
           "g=%2d rpm=%4.0f  slip=%5.1f turn=%5.1f yaw=%5.2f lean=%5.1f  wheel=%5.1f/%5.1f  load=%4.0f/%4.0f  %s%s\n",
           (I+1)*Dt,S.Pos.X,S.Pos.Y,S.Pos.Z,S.Speed,S.Vel.Z,std::atan2(H.Y,H.X)*57.3,
           std::asin(H.Z)*57.3,U.Z,S.Gear,S.Rpm,S.Slip,S.Steer,S.Omega.Z,S.Lean,
           S.Wheels[0].Speed,S.Wheels[2].Speed,S.Wheels[0].Load,S.Wheels[2].Load,
           S.Grounded?"ground":S.InWater?"sea":"air",S.Stalled?" STALL":"");
}
bool Glide(const FSpec& V,bool Log)
{
    FState S=Spawn(12,72);
    FRules Rules;
    FControls C;
    bool OK=true;
    float Trim=0,Bar=0,Flare=0,Heading=0;
    for (int I=0;I<2400;I++)
    {
        const float T=I*Dt;
        C.Gas=T>=2 && T<5?1.f:0.f;
        C.Turn=T>=6 && T<8?1.f:0.f;
        C.Brake=T>=9 && T<10?1.f:0.f;
        Simulate(S,V,C,Rules,Dt,Ground);
        if (!Healthy(S)) return false;
        if (I==239) {Trim=float(S.Vel.Size2D());OK=FMath::Abs(S.Vel.Z+4.8)<.1;}
        if (I==599) Bar=float(S.Vel.Size2D());
        if (I==1079) Heading=float(S.Rot.Rotator().Yaw);
        if (I==1120) Flare=-float(S.Vel.Z);
        if (Log && I%60==59) Trace(S,I);
    }
    std::printf("%-13s trim %4.1f m/s   bar %4.1f m/s   turn %4.1f deg   flare %4.1f m/s   landed %d\n",
        TCHAR_TO_UTF8(*V.Id),Trim,Bar,Heading,Flare,int(S.Grounded));
    return OK && FMath::Abs(Trim-12)<.1 && Bar>15 && Flare<3.6f && Heading>50 && S.Grounded && S.Deployed==0;
}
bool HillStart(const FSpec& V)
{
    // Release the handbrake on a 24% climb. Test both a clean transfer
    // to the throttle and a delayed one with the hill assist disabled.
    const FVector Normal=FVector(-.24,0,1).GetSafeNormal();
    const auto Ramp=[&](const FVector& O,const FVector& D,float Range)
    {
        FGround H;
        const double T=((FVector(0,0,100)-O)|Normal)/(D|Normal);
        H.Hit=T>=0 && T<=Range;
        H.Point=O+D*T;
        H.Normal=Normal;
        return H;
    };
    for (int Test=0;Test<3;++Test)
    {
        const bool Flat=Test==2;
        FState S=Spawn(0,Flat?0:100);
        if (!Flat) S.Rot=FRotationMatrix::MakeFromXZ(FVector(1,0,.24),Normal).ToQuat();
        FRules Rules;
        Rules.Assist=Test==1?0.f:1.f;
        Rules.TC=!Flat;
        int Last=1,Previous=1,Changed=-1000;
        const int Launch=Test==1?180:108;
        // With rider assistance off, an unsteered sidecar yaws naturally
        // under power. Check the recovery from rollback before that turn.
        const int Duration=Test==1?Launch+420:1350;
        for (int I=0;I<Duration;++I)
        {
            FControls C;
            C.Handbrake=I<60;
            C.Brake=I<60?1:0;
            C.Gas=I>=Launch?1:0;
            Rules.Time=Dt*I;
            if (Flat) Simulate(S,V,C,Rules,Dt,Ground);
            else Simulate(S,V,C,Rules,Dt,Ramp);
            if (!Healthy(S) || S.Gear<1 || S.CrashTime>0) return false;
            if (I==Launch && (Test==1?S.Pos.X>-.08:std::abs(S.Pos.X)>.05)) return false;
            if (S.Gear!=Last)
            {
                // A full throttle pull may not hunt between adjacent
                // gears when the driven wheels regain traction.
                if (S.Gear==Previous && I-Changed<90) return false;
                Previous=Last;
                Last=S.Gear;
                Changed=I;
            }
        }
        if (S.Vel.X<.25 || S.Pos.X<(Test==1?-.25:2.)) return false;
    }
    return true;
}
bool Inputs(const FSpec& V)
{
    FState S;
    FRules Rules;
    FControls C;
    float Peak=0;
    auto Drive=[&](int Steps, FProbe Probe=Ground)
    {
        for (int I=0;I<Steps;I++)
        {
            Rules.Time+=Dt;
            Simulate(S,V,C,Rules,Dt,Probe);
            if (!Healthy(S) || S.CrashTime>0) return false;
            Peak=FMath::Max(Peak,FMath::Abs(S.Slip));
        }
        return true;
    };
    // S, then W, and a standing burnout. Include a short steering pulse.
    C.Brake=1;
    bool OK=Drive(60);
    C.Turn=1;
    OK&=Drive(48);
    const float Reverse=-float(S.Vel|S.Rot.GetForwardVector());
    if (V.Ability==TEXT("bike") || V.Body==TEXT("ebike"))
    {
        OK&=Reverse<1.85f && S.Rpm==0 && S.Torque==0;
        S=Spawn();
        C=FControls(); C.Gas=1;
        OK&=Drive(600) && S.Rpm>.3f*V.Redline;
        const float Entry=S.Speed;
        C.Gas=0;
        OK&=Drive(360) && S.Rpm==0 && S.Torque==0 && S.Speed>.8f*Entry && S.Speed<Entry;
    }
    C=FControls(); C.Gas=1;
    OK&=Drive(240) && (S.Vel|S.Rot.GetForwardVector())>.4;
    S=Spawn(); C.Brake=1;
    OK&=Drive(180) && S.Speed<.25f;
    C.Brake=0;
    OK&=Drive(125) && S.Speed>.6f;
    if (V.Ability==TEXT("tipper") || V.Ability==TEXT("combine") || V.Layout()==ESteerLayout::Hinge)
    {
        S=Spawn();
        C=FControls();
        C.Special=true;
        OK&=Drive(200) && S.Deployed>.99f;
        C.Special=false;
        if (V.Ability==TEXT("tipper"))
        {
            C.Gas=1;
            OK&=Drive(720) && S.Speed>8 && !S.Engaged && S.Deployed<.01f;
            C.Special=true;
            OK&=Drive(12) && !S.Engaged;
        }
        else if (V.Ability==TEXT("combine")) OK&=S.Rotor>.99f;
        else
        {
            C.Turn=1;
            OK&=Drive(120) && S.Steer>3.9f && S.Steer<4.1f;
            C.Special=true;
            OK&=Drive(120) && S.Steer>20.f;
        }
        C=FControls();
        C.Gas=1;
    }
    if (V.Body==TEXT("orchard"))
    {
        // Lock only the inside tyre at walking speed, then release it.
        for (int Side:{-1,1})
        {
            S=Spawn(3);
            C.Turn=float(Side); C.Gas=.37f; C.Handbrake=true;
            const int Index=Side<0?2:3;
            OK&=Drive(60) && S.Wheels[Index].Speed==0 && S.Wheels[Index^1].Speed>1;
            C.Handbrake=false;
            OK&=Drive(30) && S.Wheels[Index].Speed>.1f;
        }
        C.Turn=0;
        C.Gas=1;
    }
    // Pull the handbrake, then catch the slide with a partial stick input.
    S=Spawn(FMath::Min(25.f,V.TopSpeed*.93f)); Peak=0; C.Turn=1;
    OK&=Drive(18);
    C.Handbrake=true;
    OK&=Drive(120);
    C.Handbrake=false; C.Turn=-.45f;
    OK&=Drive(78);
    C.Turn=0;
    OK&=Drive(270);
    const float Slide=Peak, Settled=FMath::Abs(S.Slip);
    S=Spawn(FMath::Min(25.f,V.TopSpeed*.93f)); C.Gas=0;
    OK&=Drive(120,Curb);
    // Slow machinery can still straddle the kerb at one second. Wait until
    // both axles are clear before measuring recovery on level pavement.
    if (S.Pos.X<12+.5*V.Wheelbase)
    {
        for (int I=0;I<240 && S.Pos.X<12+.5*V.Wheelbase;++I) OK&=Drive(1,Curb);
        OK&=S.Pos.X>=12+.5*V.Wheelbase && Drive(60,Curb);
    }
    OK&=S.Grounded && FMath::Abs(S.Rot.Rotator().Roll)<4;
    S.Vel.Y+=8; S.Omega.Z-=1.35;
    OK&=Drive(360) && S.Grounded && FMath::Abs(S.Slip)<10;
    S=Spawn(); C.Gas=1; C.Boost=true;
    OK&=Drive(440) && S.Boost<.2f && S.Speed<V.TopSpeed*1.4f;
    OK&=Reverse>.7f && Slide<48 && Settled<9;
    const bool Climb=HillStart(V);
    OK&=Climb;
    // A wake lets the same vehicle coast farther. Firm braking on a boost
    // strip must still reduce speed even while the driven wheels cross it.
    const float Boost=S.Speed;
    const float Entry=FMath::Min(68.f,V.TopSpeed*.77f);
    S=Spawn(Entry);
    C=FControls();
    OK&=Drive(120);
    const float Coast=S.Speed;
    S=Spawn(Entry);
    S.Wake=1;
    OK&=Drive(120);
    const float Saved=S.Speed-Coast;
    OK&=Saved>0 && S.Speed<Entry;
    S=Spawn(Entry);
    C.Brake=1;
    OK&=Drive(32,[](const FVector& O,const FVector& D,float Range)
    {
        auto H=Ground(O,D,Range);
        H.Boost=1;
        return H;
    }) && S.PadTime>0 && S.Speed<Entry;
    std::printf("%s %-13s reverse %4.1f m/s   slip %4.1f deg   recovered %4.1f deg   boost %5.1f m/s   hill %d   wake %.3f m/s   pad stop %.2f m/s\n",
        OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Reverse,Slide,Settled,Boost,Climb,Saved,Entry-S.Speed);
    return OK;
}
bool Towing(const FSpec& V)
{
    using namespace OD::Hauling;
    FRules Rules;
    bool OK=true;
    if (V.Ability==TEXT("tow") || V.Ability==TEXT("grapple"))
    {
        const bool Rear=V.Ability==TEXT("tow");
        FSpec Other;
        FState S=Spawn(),Car=Spawn();
        Car.Pos.X=Rear?-17:30;
        Winch::Attach(S,RecoveryPoint(Car,Other),FirstYardLink-3);
        S.CableLength=float(FVector::Dist(S.Anchor,Rear?Fairlead(S):Winch::Fairlead(S)));
        float Load=0,Range=S.CableLength;
        for (int I=0;I<900;++I)
        {
            FControls C;
            C.Special=true;
            C.Gas=Rear && I>250?.76f:0;
            Simulate(S,V,C,Rules,Dt,Ground);
            Simulate(Car,Other,FControls{},Rules,Dt,Ground);
            if (Rear) OK&=Cable(S,V,Car,Other,Dt);
            else
            {
                S.Anchor=RecoveryPoint(Car,Other);
                Winch::Reel(S,C,Dt,&Car,V.Mass/Other.Mass);
            }
            OK&=Healthy(S) && Healthy(Car);
            Load=FMath::Max(Load,S.Trim);
            Range=float(FVector::Dist(S.Anchor,Rear?Fairlead(S):Winch::Fairlead(S)));
            if (!S.Engaged) break;
        }
        OK&=Load>.02f && Range<6 && (Rear?Car.Pos.X>5:!S.Engaged);
        std::printf("%s line %-12s peak %.2f   range %.2f   car x %.2f\n",OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Load,Range,Car.Pos.X);
        return OK;
    }
    float Speed[3]={};
    for (int Style=0;Style<3;++Style)
    {
        FSpec Cargo=TrailerSpec(Style);
        FState S=Spawn(),T;
        Snap(T,S,V);
        S.Grounded=true;
        OK&=Aligned(S,V,T);
        S.Pos.Y+=1.5;
        OK&=!Aligned(S,V,T);
        S.Pos.Y-=1.5;
        double Error=0;
        float Articulation=0,Corner=0,Rest=0;
        for (int I=0;I<2220;++I)
        {
            FControls C;
            C.Gas=I<1020?1:0;
            C.Turn=I>=600 && I<690?.71f:I>=690 && I<780?-.71f:0.f;
            C.Brake=I>=1080?1:0;
            Simulate(S,V,C,Rules,Dt,Ground);
            Follow(T,Cargo,S,V,C,Rules,Dt,Ground);
            Error=FMath::Max(Error,FVector::Dist(Eye(T),Pin(S,V)));
            OK&=Healthy(T) && Healthy(S) && !S.CrashTime;
            if (I==599) Speed[Style]=S.Speed;
            Articulation=FMath::Max(Articulation,FMath::Abs(T.Slip));
            if (I==1079) {Corner=Articulation;Rest=FMath::Abs(T.Slip);}
        }
        OK&=Error<.001 && Speed[Style]>5 && Corner>3 && Rest<5 && Articulation<66.6f && S.Gear==-1;
        std::printf("%s haul %-12s %d   speed %.1f   corner %.1f   recovery %.1f   hitch %.5f   reverse %d\n",
            OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Style,Speed[Style],Corner,Rest,Error,int(S.Gear==-1));
    }
    return OK && Speed[1]>Speed[0] && Speed[0]>Speed[2];
}

bool Contact(const FSpec& V)
{
    // Sweep across both directions of a mass mismatch. Preserve linear
    // momentum, allow a limited rebound and test local points on both skins.
    bool Good=true;
    double Drag=0,Spin=0,Error=0;
    for (int Pass=0;Pass<5;++Pass)
    {
        const bool Side=Pass==3,Offset=Pass==4;
        FState A,B;
        A.Grounded=B.Grounded=!V.Air() && !V.Sea();
        A.Vel=Side?FVector(8,1.5,0):FVector(9,0,0);
        FSpec Other=V;
        Other.Mass*=Pass==1?.027f:Pass==2?37.f:1.f;
        const FVector Initial=A.Vel;
        const FVector Expected=Initial*double(V.Mass);
        B.Pos=Side?FVector(0,V.Width*1.1,0):FVector(V.Length*1.1,Offset?V.Width*.36:0.,0);
        FVehicleContact Hit;
        bool Reached=false;
        for (int I=0;I<1800;++I)
        {
            if (Side) B.Pos.Y-=Dt*A.Vel.Y;
            else B.Pos.X-=Dt*A.Vel.X;
            if (ResolveContact(A,V,B,Other,Dt,Hit)) { Reached=true; break; }
        }
        const double Drift=(A.Vel*double(V.Mass)+B.Vel*double(Other.Mass)-Expected).Size()/Expected.Size();
        const double Energy=(V.Mass*A.Vel.SizeSquared()+Other.Mass*B.Vel.SizeSquared())/(V.Mass*Initial.SizeSquared());
        Error=FMath::Max(Error,Drift);
        Good&=Reached && Drift<1.e-6 && Energy<1.001 && !A.Vel.ContainsNaN() && !B.Omega.ContainsNaN();
        Good&=FVector::Dist(Hit.PointA,Hit.PointB)<.01;
        if (Side)
        {
            Drag=Initial.X-A.Vel.X;
            Good&=Drag>0 && Drag<.4 && Hit.Normal.Y>.99;
        }
        else if (Offset)
        {
            Spin=A.Omega.Z;
            Good&=FMath::Abs(Spin)<5. && (V.Air() || FMath::Abs(Spin)>.001);
        }
        else
        {
            Good&=Hit.Normal.X>.99 && FMath::Abs(Hit.Hit-9)<.05 && FMath::Abs(A.Omega.Z)<.06;
            Good&=B.Vel.X-A.Vel.X<2. && FMath::Abs(A.Vel.Z)<.8;
        }
    }
    if (V.Ability==TEXT("hinge") || V.Ability==TEXT("combine"))
    {
        FSpec Compact;
        Compact.Length=1.62f; Compact.Width=.64f; Compact.Height=1.14f;
        auto ContactAt=[&](double X,double Y,float Steer)
        {
            FState A,B;
            A.Grounded=B.Grounded=true; A.Steer=Steer; A.Deployed=1;
            B.Pos=FVector(X,Y,0);
            B.Vel.Y=-2;
            FVehicleContact Hit;
            return ResolveContact(A,V,B,Compact,Dt,Hit);
        };
        if (V.Ability==TEXT("combine"))
            Good&=!ContactAt(-1.1,2.36,0) && ContactAt(3.67,3.135,0);
        else
            Good&=!ContactAt(2.45,2.34,0) && ContactAt(2.45,2.34,25) && ContactAt(-2.45,2.34,25);
    }
    if (V.Id==TEXT("apex"))
    {
        // Two narrow vehicles fully cross between samples. Contact must
        // rewind to the approach side, but a clear overpass must stay clear.
        FSpec Narrow=V; Narrow.Width=.57f;
        FState A,B;
        A.Grounded=B.Grounded=true;
        A.Pos.Y=.70; A.Vel.Y=93.; B.Vel.Y=-93.;
        FVehicleContact Sweep;
        B.Pos.Z=4.;
        Good&=!ResolveContact(A,Narrow,B,Narrow,Dt,Sweep);
        B.Pos.Z=0.;
        Good&=ResolveContact(A,Narrow,B,Narrow,Dt,Sweep) && Sweep.Normal.Y>.99 &&
            A.Pos.Y<B.Pos.Y && A.Vel.Y<B.Vel.Y;
        Good&=!ResolveContact(A,Narrow,B,Narrow,Dt,Sweep);
    }
    std::printf("%s contact %-12s momentum=%.1e side=%.3f yaw=%+.3f\n",
        Good?"OK":"BAD",TCHAR_TO_UTF8(*V.Id),Error,Drag,Spin);
    return Good;
}

bool Evasion(const FSpec& V)
{
    // Two equal steering pulses with the throttle pinned. Repeat on a wet
    // surface using both a partial stick and a digital steering command.
    float WorstSlip=0, Residual=0, Yaw=0, Minimum=1000, Roll=0, Speed=0;
    bool OK=true;
    for (float Wet:{0.f,1.f})
    for (float Steer:{.52f,1.f})
    {
        FRules Rules;
        Rules.Wet=Wet;
        FState S=Spawn(FMath::Min(V.TopSpeed*.68f,36.f));
        FControls C;
        C.Gas=1;
        float Peak=0;
        for (int I=0;I<540;++I)
        {
            Rules.Time=I*Dt;
            C.Turn=I<54?0:I<126?Steer:I<198?-Steer:0;
            Simulate(S,V,C,Rules,Dt,Ground);
            OK&=Healthy(S) && S.CrashTime==0;
            WorstSlip=FMath::Max(WorstSlip,FMath::Abs(S.Slip));
            Peak=FMath::Max(Peak,float(S.Pos.Y));
            Roll=FMath::Max(Roll,FMath::Abs(float(S.Rot.Rotator().Roll)));
        }
        Minimum=FMath::Min(Minimum,Peak);
        Residual=FMath::Max(Residual,FMath::Abs(S.Slip));
        Yaw=FMath::Max(Yaw,FMath::Abs(float(S.Rot.Rotator().Yaw)));
        Speed=FMath::Max(Speed,S.Speed);
    }
    OK&=WorstSlip<42 && Residual<8 && Yaw<32 && Minimum>.2f;
    FState Kerb=Spawn(FMath::Min(V.TopSpeed*.94f,82.f));
    Kerb.Pos.X=-Kerb.Vel.X*.63-V.Wheelbase*.5;
    FControls Driver;
    Driver.Gas=.48f;
    float Air=0;
    for (int I=0;I<240;++I)
    {
        Simulate(Kerb,V,Driver,FRules(),Dt,Rumble);
        Air=FMath::Max(Air,Kerb.AirTime);
        OK&=Healthy(Kerb) && Air<.16f && Kerb.CrashTime==0;
    }
    OK&=Kerb.Grounded && std::abs(Kerb.Pos.Y)<.9;
    // Equal-duration keyboard taps at render rates from 30 to 120 Hz.
    // Controller axes, countersteering and parking inputs are direct.
    auto Tap=[&](int Frames)
    {
        FControls C;
        FState S=Kerb;
        const float Step=.2f/Frames;
        float Area=0;
        for (int I=0;I<Frames;++I) { C.SampleTurn(1,0,V,S,1,Step); Area+=C.Turn*Step; }
        C.SampleTurn(0,-.37f,V,S,1,Step); OK&=C.Turn==-.37f;
        S.Slip=12; C.SampleTurn(1,0,V,S,1,Step); OK&=C.Turn==1;
        S.Speed=6; S.Slip=0; C.SampleTurn(-1,0,V,S,1,Step); OK&=C.Turn==-1;
        return Area;
    };
    const float Baseline=Tap(24), Slow=Tap(6), Medium=Tap(12);
    OK&=std::abs(Slow-Baseline)<.002f && std::abs(Medium-Baseline)<.002f;
    // A 100 ms correction under full braking must not develop into a spin
    // as the rear axle unloads, particularly on the short-wheelbase bikes.
    const float Cruise=FMath::Min(77.f,V.TopSpeed*.94f);
    FState Braking=Spawn(Cruise);
    float BrakeYaw=0;
    for (int I=0;I<300;++I)
    {
        FControls C;
        const bool Stop=I>=60 && (I-60)*Dt<FMath::Min(1.4f,Cruise*.049f);
        C.Brake=Stop?1:0;
        C.Gas=Stop?0:.48f;
        C.Turn=Stop && I<72?.2f:0;
        Simulate(Braking,V,C,FRules(),Dt,Ground);
        BrakeYaw=FMath::Max(BrakeYaw,FMath::Abs(float(Braking.Rot.Rotator().Yaw)));
        OK&=Healthy(Braking) && Braking.CrashTime<=0;
    }
    OK&=BrakeYaw<(V.Kind==EKind::Bike?4.f:12.f);
    // Equal half-second keyboard commands while braking hard. ABS must
    // leave enough lateral grip to dodge a stopped car. Two-wheelers
    // should stay upright with the steering aid set to its minimum.
    float Clearance=0;
    for (float Assist:{1.f,.25f})
    {
        FRules Rules;
        Rules.Assist=Assist;
        FState S=Spawn(FMath::Min(56.f,V.TopSpeed*.91f));
        FControls C;
        for (int I=0;I<390;++I)
        {
            Rules.Time=I*Dt;
            C.Gas=I<72?.35f:0.f;
            C.Brake=I>=72?1.f:0.f;
            if (I%2==0) C.SampleTurn(I<72?0.f:I<132?1.f:I<192?-1.f:0.f,0,V,S,Assist,Dt*2.f);
            Simulate(S,V,C,Rules,Dt,Ground);
            OK&=Healthy(S) && S.CrashTime<=0;
            if (I==234 && Assist==1) Clearance=float(S.Pos.Y);
            if (I>72 && S.Speed<.25f) break;
        }
        OK&=std::abs(S.Rot.Rotator().Yaw)<45;
    }
    if (V.TopSpeed>55) OK&=Clearance>FMath::Min(1.f,V.Width);
    if (V.Id==TEXT("apex") || V.Id==TEXT("nova")) OK&=Clearance>2.3f;
    const bool Bogie=V.Ability==TEXT("bogie");
    if (V.Ability==TEXT("tandem") || Bogie)
    {
        // Straddle each end of the kerb with the two right wheels of a
        // paired axle. Each suspension must react independently.
        for (double Edge:{4.,11.})
        {
            FState S=Spawn(18);
            S.Pos.X=Edge+V.Wheelbase*(Bogie?.5:-.5);
            Simulate(S,V,FControls(),FRules(),Dt,Curb);
            const float Split=S.Wheels[Bogie?3:1].Travel-S.Tandem[1].Travel;
            OK&=(Edge<5?Split:-Split)>.025f && S.Tandem[0].Contact;
            OK&=Bogie?S.Tandem[0].Spin>0:S.Tandem[0].Spin>S.Wheels[2].Spin*1.25f;
        }
    }
    if (V.Ability==TEXT("dozer"))
    {
        FState S=Spawn();
        FControls C;
        for (int I=0;I<380;++I)
        {
            C.Special=I<100 || I==210;
            C.Turn=I<120?.7f:0;
            Simulate(S,V,C,FRules(),Dt,Ground);
            if (I==190) OK&=S.Deployed>.99f && S.Rot.GetForwardVector().Y>.35;
        }
        OK&=S.Deployed==0 && S.Speed<.1f;
    }
    if (V.Ability==TEXT("icesail"))
    {
        // Starting toward the wind should yield less speed and a slack
        // sail, even though the auxiliary drive still moves the craft.
        auto Lake=[](const FVector& O,const FVector& D,float Range)
        {
            FGround H=Ground(O,D,Range); H.Surface=ESurface::Ice;
            return H;
        };
        FState Reach=Spawn(),Head=Spawn();
        Head.Rot=FRotator(0,-121,0).Quaternion();
        FRules Wind;
        FControls C;
        C.Gas=1;
        for (int I=0;I<480;I++)
        {
            Wind.Time=I*Dt;
            Simulate(Reach,V,C,Wind,Dt,Lake);
            Simulate(Head,V,C,Wind,Dt,Lake);
        }
        OK&=Head.Speed>1 && Reach.Speed>Head.Speed+3 && Reach.Deployed>.9f && Head.Deployed<.2f;
        OK&=FMath::Abs(Reach.Trim)>1 && Reach.Wheels[0].Spin==0 && Reach.Wheels[2].Spin==0;
    }
    std::printf("%s %-13s speed %4.1f m/s   dodge %4.1f m   slip %4.1f deg   roll %4.1f deg   heading %4.1f deg   recovered %4.1f deg   kerb %.2f s   brake yaw %.1f deg   clearance %.2f m\n",
        OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Speed,Minimum,WorstSlip,Roll,Yaw,Residual,Air,BrakeYaw,Clearance);
    return OK;
}
bool Trick(const FSpec& V)
{
    FState S=Spawn(FMath::Min(V.TopSpeed*.65f,25.f));
    FControls C;
    FTricks T;
    FRules Rules;
    bool OK=true;
    auto Drive=[&](int Steps,bool Hit=false)
    {
        for (int J=0;J<Steps;J++)
        {
            Rules.Time+=Dt;
            Simulate(S,V,C,Rules,Dt,Ground);
            T.Step(S,C,Hit && S.Grounded?16.:0.,Dt);
            OK&=Healthy(S);
        }
    };
    Drive(35);
    // Take off with an impulse or a real special jump. Check a roll, both
    // flips, a spin, a chained roll + flip, and a hard contact after a spin.
    const bool Jump=V.Ability==TEXT("bike") || V.Ability==TEXT("jump");
    for (int I=1;I<=6;++I)
    {
        const int Bank=T.Score;
        if (Jump && I==1) C.Special=true;
        else {S.Pos.Z=.4;S.Vel.Z=I==5?13.9:7.9;}
        Drive(7);
        C.Special=false;
        C.Handbrake=true;
        C.Roll=I==1 || I==5?1:0;
        C.Pitch=I==2?1:I==3?-1:0;
        C.Turn=I==4 || I==6?1:0;
        Drive(28);
        C=FControls();
        if (I==5)
        {
            Drive(147);
            C.Pitch=1;
            C.Handbrake=true;
            Drive(28);
            C=FControls();
        }
        Drive(I==1 || I==5?415:244,I==6);
        const int Count[]={0,T.Rolls,T.Backflips,T.Frontflips,T.Spins,T.Rolls*T.Backflips,T.Spins};
        OK&=Count[I]==1 && (I==6?(T.Landing==-1 && !T.Chain && Bank==T.Score):
            (T.Landing>=1 && T.Score>Bank && T.Chain==I));
    }
    const int Earned=T.Score;
    T.Reset(false);
    OK&=T.Score==Earned && T.Best>0 && !T.Active && !T.Landing && !T.Chain && T.Completed==6;
    std::printf("%s %-13s turns=%d   score=%d   best=%d\n",OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),T.Completed,T.Score,T.Best);
    T.Reset();
    return OK && !T.Score && !T.Completed && !T.Best;
}
bool Setup(const FSpec& Vehicle)
{
    // Isolate each adjustment on the same car. A loaded slalom, an oblique
    // kerb and a braking zone exercise all four corners of the suspension.
    FState Reference;
    bool Safe=true;
    int Changed=0,Tested=0;
    for (int Test=0;Test<=14;++Test)
    {
        FSpec V=Vehicle;
        if (Test==4 && V.Ability==TEXT("trike")) continue; // One central rear tyre.
        if (Test==5 && V.Drive!=EDrive::All) continue;
        if ((Test==11 || Test==12) && V.Aero==0) continue;
        switch (Test)
        {
            case 1: V.CamberFront=-3.5f;break;
            case 2: V.CamberRear=-3.5f;break;
            case 3: V.ToeFront=-.35f;break;
            case 4: V.ToeRear=.35f;break;
            case 5: V.TorqueFront=.23f;break;
            case 6: V.BrakeFront=.41f;break;
            case 7: V.SpringFront=.74f;break;
            case 8: V.SpringRear=1.26f;break;
            case 9: V.DamperFront=1.25f;break;
            case 10: V.DamperRear=.75f;break;
            case 11: V.WingFront=1.4f;break;
            case 12: V.WingRear=.6f;break;
            case 13: case 14:
                V.CamberFront=V.CamberRear=Test==13?-4.f:1.f;
                V.ToeFront=V.ToeRear=Test==13?-.4f:.4f;
                V.TorqueFront=Test==13?.15f:.85f;
                V.BrakeFront=Test==13?.4f:.8f;
                V.SpringFront=V.DamperRear=Test==13?.7f:1.3f;
                V.SpringRear=V.DamperFront=2.f-V.SpringFront;
                V.WingFront=Test==13?1.4f:.6f;
                V.WingRear=2.f-V.WingFront;
                break;
        }
        FRules Rules;
        FState S=Spawn(FMath::Min(58.f,V.TopSpeed*.63f));
        for (int I=0;I<420;I++)
        {
            FControls C;
            C.Gas=I<182 || I>=269?1:0;
            C.Turn=I<63?0:I<135?.37f:I<186?-.51f:0;
            // A full stop on ABS can saturate both axles and conceal a
            // pressure bias. Build pedal pressure through the usable range.
            C.Brake=I>=182 && I<269?.14f+(I-182)*.009f:0.f;
            Rules.Time=I*Dt;
            Simulate(S,V,C,Rules,Dt,Rumble);
            if (!Healthy(S) || S.CrashTime>0) {Safe=false;break;}
        }
        if (!Test) Reference=S;
        else if (Test<=12)
        {
            ++Tested;
            const double Response=FVector::Dist(Reference.Pos,S.Pos)+FVector::Dist(Reference.Vel,S.Vel);
            if (Response>.00001) ++Changed;
            else std::printf("No response from setup %d on %s\n",Test,TCHAR_TO_UTF8(*V.Id));
        }
    }
    Safe&=Changed==Tested;
    // Keep one side on ice and the other on pavement throughout a launch.
    // The locked axle should pull at least as well and either side on ice
    // should produce the same result with the opposite steering correction.
    float Launch[4]={},Yaw=0;
    if (Vehicle.Ability!=TEXT("trike"))
    {
        for (int Test=0;Test<4;++Test)
        {
            FSpec V=Vehicle;
            V.Diff=float(Test/2);
            FState S;
            FRules Rules;
            FControls C;
            C.Gas=1;
            const auto Split=[&](const FVector& O,const FVector& D,float Range)
            {
                FGround H=Ground(O,D,Range);
                const bool Right=FVector::DotProduct(O-S.Pos,S.Rot.GetRightVector())>0;
                if (Right==bool(Test%2)) H.Surface=ESurface::Ice;
                return H;
            };
            for (int I=0;I<240;++I)
            {
                Rules.Time=I*Dt;
                Simulate(S,V,C,Rules,Dt,Split);
                if (!Healthy(S) || S.CrashTime>0) {Safe=false;break;}
                Yaw=FMath::Max(Yaw,float(FMath::Abs(S.Rot.Rotator().Yaw)));
            }
            Launch[Test]=S.Speed;
        }
        Safe&=Yaw<10 && Launch[0]>.5f && Launch[2]>=Launch[0]-.1f &&
            std::abs(Launch[0]-Launch[1])<.02f && std::abs(Launch[2]-Launch[3])<.02f;
    }
    if (Vehicle.Ability==TEXT("wheelbase"))
    {
        // Pins stay latched after release. The short setting must turn
        // tighter in the paddock and remain stable on a fast straight.
        float Bend[2]={};
        for (int Mode=0;Mode<3;++Mode)
        {
            FState S=Spawn(Mode==2?69.f:6.f);
            FRules Rules;
            for (int K=0;K<484;++K)
            {
                FControls C;
                C.Special=Mode && ((K>=7 && K<24) || K>=265);
                C.Turn=Mode<2 && K>=138 && K<256?.53f:0.f;
                C.Gas=Mode==2?.8f:.033f;
                Simulate(S,Vehicle,C,Rules,Dt,Ground);
                Safe&=Healthy(S) && S.CrashTime<=0 && S.Grounded;
                if (K==250)
                {
                    Safe&=Mode?S.Deployed>.99f:S.Deployed<.01f;
                    if (Mode<2) Bend[Mode]=S.Rot.Rotator().Yaw;
                }
            }
            Safe&=S.Deployed==0 && (Mode!=2 || FMath::Abs(S.Pos.Y)<.05);
        }
        Safe&=Bend[1]>Bend[0]+3.f;
        std::printf("wheelbase long %.1f short %.1f degrees\n",Bend[0],Bend[1]);
    }
    std::printf("%s %-12s setup response %d/%d  split open %.2f tight %.2f m/s yaw %.2f\n",
        Safe?"ok ":"BAD",TCHAR_TO_UTF8(*Vehicle.Id),Changed,Tested,Launch[0],Launch[2],Yaw);
    return Safe;
}

bool Gearbox(const FSpec& V)
{
    FState S;
    FControls C;
    C.Manual=true;
    FRules Rules;
    bool OK=true;
    auto Drive=[&](int Steps,int Shift=0)
    {
        for (int I=0;I<Steps;I++)
        {
            C.SampleShift(Shift,Dt);
            Rules.Time+=Dt;
            Simulate(S,V,C,Rules,Dt,Ground);
            OK&=Healthy(S) && S.Manual && S.Clutch>=0 && S.Clutch<=1;
        }
    };
    // A tap between fixed steps, a held shift and a queued second tap.
    Drive(20);
    C.SampleShift(1,.002f);
    C.SampleShift(0,.002f);
    Drive(1);
    OK&=S.Gear==2 && S.Clutch<.1f;
    Drive(36,1);
    OK&=S.Gear==2;
    Drive(1);
    Drive(1,-1);
    Drive(8);
    Drive(1,1);
    OK&=S.Gear==1 && S.ShiftQueue==1;
    Drive(30);
    OK&=S.Gear==2;
    // Downshifting above first gear's safe limit must be rejected.
    const float First=V.TopSpeed/V.Ratio/std::pow(Dynamics::GearStep(V),float(V.Gears-1));
    S=Spawn(First*1.1f);
    S.Gear=2;
    Drive(1);
    Drive(1,-1);
    OK&=S.Gear==2 && S.ShiftDenied>.4f;
    S=Spawn();
    C.Brake=1;
    Drive(84);
    OK&=S.Gear==-1 && S.Vel.X<-.15;
    C.Brake=0;
    C.Gas=1;
    Drive(660);
    const float Limit=S.Speed;
    OK&=S.Gear==1 && Limit>.4f && Limit<First*1.12f;
    Drive(240,1);
    OK&=S.Gear==2 && S.Speed>Limit && S.Clutch>.89f;
    // A legal downshift on ice should not lock a loaded wheel while
    // the driver turns around a hazard with the throttle released.
    auto Ice=[](const FVector& O,const FVector& D,float Range)
    {
        FGround H=Ground(O,D,Range);
        H.Surface=ESurface::Ice;
        return H;
    };
    const int Gear=FMath::Max(2,V.Gears-3);
    FState Slide=Spawn(First*.935f*std::pow(Dynamics::GearStep(V),float(Gear-2)));
    Slide.Gear=Gear;
    C=FControls();
    C.Manual=true;
    for (int I=0;I<320;++I)
    {
        C.Shift=I==47?-1:0;
        C.Turn=I<110?0:I<176?1:I<241?-1:0;
        Simulate(Slide,V,C,Rules,Dt,Ice);
        OK&=Healthy(Slide) && Slide.CrashTime==0;
        if (I>55 && Slide.Speed>5)
            for (const auto& W:Slide.Wheels)
                if (W.Load>.84f*V.Mass) OK&=W.Slip>-.44f;
    }
    OK&=Slide.Gear==Gear-1;
    std::printf("%s %-13s first %5.1f m/s   second %5.1f m/s   clutch %4.2f\n",
                OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Limit,S.Speed,S.Clutch);
    return OK;
}
// Runway and rough-water departures, or a low-speed VTOL conversion.
// The pilot commands air brakes only after establishing a positive climb.
bool Departure(const FSpec& V)
{
    const bool VTOL=V.Ability==TEXT("vtol") || V.Ability==TEXT("gyrojet"), Floats=V.Ability==TEXT("seaplane");
    if ((V.Kind==EKind::Plane || V.Kind==EKind::Jet) && (!Floats || V.Body==TEXT("amphfloat")))
    {
        // Run up the engines against the parking brake, then taxi on the
        // nose wheel. Stopping distance should increase on a wet runway.
        FState Taxi=Spawn();
        FControls C;
        C.Handbrake=true; C.Gas=1; C.Turn=1;
        for (int I=0;I<240;++I) Simulate(Taxi,V,C,FRules(),Dt,Ground);
        if (!Taxi.Grounded || Taxi.Speed>.1f || Taxi.Pos.Size()>.1 || Taxi.Steer<5.f) return false;
        C=FControls();
        C.Brake=1;
        float Dry=0;
        for (float Wet:{0.f,1.f})
        {
            Taxi=Spawn(16);
            FRules Surface;
            Surface.Wet=Wet;
            for (int I=0;I<540;++I) Simulate(Taxi,V,C,Surface,Dt,Ground);
            if (Taxi.Speed>.1f || Taxi.Wheels[0].Spin<=0 || Taxi.Pos.X<=Dry+1.f) return false;
            Dry=float(Taxi.Pos.X);
        }
    }
    FState S=Spawn(0);
    FRules Rules;
    Rules.Damage=true;
    Rules.Wet=Floats?1.f:0.f;
    float Height=0,Drop=0,Brake=0,Before=0,After=0;
    bool Water=false, Extended=false;
    for (int I=0;I<1260;I++)
    {
        FControls C;
        Rules.Time=I*Dt;
        C.Gas=I<960 && (!VTOL || I>660)?1:0;
        C.Lift=VTOL && I<240?1:0;
        C.Special=VTOL?(I==0 || I==600):V.Ability==TEXT("aerobatic") && I<45;
        C.Handbrake=I>=960 && I<1080;
        Simulate(S,V,C,Rules,Dt,Floats?Ocean:Ground);
        if (!Healthy(S)) return false;
        Height=FMath::Max(Height,float(S.Pos.Z));
        if (I>=600 && I<960) Drop=FMath::Max(Drop,Height-float(S.Pos.Z));
        Water|=S.InWater;
        Extended|=S.Deployed>.98f;
        Brake=FMath::Max(Brake,S.Trim);
        if (I==959) Before=S.Speed;
        if (I==1079) After=S.Speed;
    }
    FState Bank=Spawn(V.TopSpeed*.69f,300);
    Bank.Rot=FRotator(0,0,55).Quaternion();
    FControls Hold;
    Hold.HoldRoll=true;
    Hold.Gas=1;
    for (int I=0;I<90;I++) Simulate(Bank,V,Hold,Rules,Dt,Ground);
    const bool OK=FMath::Abs(Bank.Rot.Rotator().Roll-55)<2 && Height>10 && Drop<5 &&
        !S.Grounded && S.Damage==0 && Water==Floats && (!VTOL || (Extended && S.Deployed<.02f)) &&
        Brake>.95f && S.Trim<.05f && After<Before && S.Engaged==(V.Ability==TEXT("aerobatic"));
    std::printf("%s %-12s departure %4.1f m  drop %3.1f  brakes %4.1f to %4.1f m/s\n",
        OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Height,Drop,Before,After);
    return OK;
}

bool Crossing(const FSpec& V)
{
    // Descend a slipway at road speed, cross open water, then climb out on
    // the far side. Repeat with a steep bank and a heavy sea.
    bool OK=true;
    for (int Test=0;Test<2;++Test)
    {
        const double Grade=Test?.31:.12, Width=176.;
        const auto Shore=[&](const FVector& O,const FVector& D,float Range)
        {
            if (O.X>=0 && O.X<=Width) return Ocean(O,D,Range);
            FGround H;
            const double Slope=O.X<0?-Grade:Grade;
            const double Height=(O.X<0?O.X:O.X-Width)*Slope;
            const double Denominator=D.Z-D.X*Slope;
            if (Denominator>=-.01) return H;
            const double Distance=(Height-O.Z)/Denominator;
            H.Hit=Distance>=0 && Distance<=Range;
            H.Point=O+D*Distance;
            H.Normal=FVector(-Slope,0,1).GetSafeNormal();
            return H;
        };
        FRules Rules;
        Rules.Damage=true;
        Rules.Wet=float(Test);
        FState S;
        S.Pos=FVector(-39,0,39*Grade+.05);
        S.Rot=FRotator(-FMath::RadiansToDegrees(std::atan(Grade)),0,0).Quaternion();
        S.Vel=S.Rot.GetForwardVector()*FMath::Min(52.f,V.TopSpeed*.86f);
        bool Wet=false;
        float MinSpeed=100,Air=0,Foil=0;
        for (int I=0;I<2400 && S.Pos.X<Width+38;++I)
        {
            Rules.Time=Dt*I;
            FControls C;
            C.Gas=1;
            C.Special=Test && V.Ability==TEXT("quadboat") && I>=234 && I<320;
            Simulate(S,V,C,Rules,Dt,Shore);
            if (!Healthy(S)) return false;
            Wet|=S.InWater && S.Transition>.85f;
            Foil=FMath::Max(Foil,S.Trim);
            if (S.Pos.X>0 && S.Pos.X<Width) Air=FMath::Max(Air,S.AirTime);
            if (std::abs(S.Pos.X-Width)<12) MinSpeed=FMath::Min(MinSpeed,S.Speed);
        }
        const bool Safe=Wet && S.Grounded && S.Pos.X>Width+30 && S.Transition<.1f &&
            S.Damage<.01f && MinSpeed>V.TopSpeed*.35f && (!Test || V.Ability!=TEXT("quadboat") || Air>.75f) &&
            (V.Ability!=TEXT("hydrocar") || (Foil>.9f && S.Trim<.02f));
        std::printf("%s %-12s crossing %d  minimum exit %.1f m/s  airborne %.2fs  damage %.2f\n",
            Safe?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Test,MinSpeed,Air,S.Damage);
        OK&=Safe;
    }
    return OK;
}

bool RearPedal(const FSpec& V)
{
    FRules Rules;
    Rules.Damage=true;
    FState S=Spawn(FMath::Min(24.f,V.TopSpeed*.77f));
    float Slide=0;
    bool Locked=false;
    for (int I=0;I<420;++I)
    {
        FControls C;
        C.Turn=I<96?1.f:I<132?-.27f:0.f;
        C.Handbrake=I>=16 && I<124;
        C.Gas=I>=124?.53f:0.f;
        Simulate(S,V,C,Rules,Dt,Ground);
        if (!Healthy(S) || S.CrashTime>0) return false;
        Slide=FMath::Max(Slide,FMath::Abs(S.Slip));
        Locked|=S.Speed>3 && S.Wheels[2].Speed<S.Speed*.15f && S.Wheels[0].Speed>S.Speed*.75f;
    }
    const bool Caught=S.Grounded && FMath::Abs(S.Slip)<3 && S.Damage==0;
    S=Spawn(FMath::Min(14.f,V.TopSpeed*.6f));
    bool Lifted=false;
    for (int I=0;I<240;++I)
    {
        FControls C;
        C.Gas=C.Pitch=1;
        C.Handbrake=I>=120;
        Simulate(S,V,C,Rules,Dt,Ground);
        if (!Healthy(S) || S.CrashTime>0) return false;
        Lifted|=I<120 && !S.Wheels[0].Contact && S.Rot.GetForwardVector().Z>.25f;
    }
    const bool OK=Caught && Locked && Slide>8 && Slide<47 && Lifted &&
        S.Wheels[0].Contact && FMath::Abs(S.Rot.Rotator().Pitch)<3 && S.Damage==0;
    std::printf("%s %-12s rear pedal  lock %d  slide %.1f  catch %d  wheelie %d  pitch %.1f\n",
        OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Locked,Slide,Caught,Lifted,S.Rot.Rotator().Pitch);
    return OK;
}

// Demand the manoeuvre as well as the recovery. A bike that never lifts a
// wheel or a plane that can't stall mustn't pass just by staying upright.
bool Recovery(const FSpec& V)
{
    if (V.Kind==EKind::Amphibian) return Crossing(V);
    const bool Bike=V.Kind==EKind::Bike, Heli=V.Kind==EKind::Heli, Sub=V.Kind==EKind::Sub;
    const bool Cushion=V.Kind==EKind::Hover;
    const bool Mono=V.Ability==TEXT("monowheel");
    bool OK=!V.Air() || Heli || V.Ability==TEXT("canopy") || Departure(V);
    if (Bike && !Mono) OK&=RearPedal(V);
    const bool Collective=Heli && V.Ability!=TEXT("airship");
    for (int Test=0;Test<(Bike?6:Collective?3:2);++Test)
    {
        FRules Rules;
        Rules.Damage=true;
        Rules.Wet=(V.Sea() || Cushion) && Test==1?1.f:0.f;
        FState S;
        if (Bike) S=Spawn(Test<3?FMath::Min(22.f,V.TopSpeed*.57f):FMath::Min(24.f,V.TopSpeed*.72f));
        else if (V.Sea())
        {
            S=Spawn(V.TopSpeed*.6f);
            if (!Sub && !Test) S.Rot=FRotator(0,0,103).Quaternion();
        }
        else if (Cushion) S=Spawn(V.TopSpeed*.77f,1.05f);
        else if (Heli) { S=Spawn(0,32); S.Rotor=1; }
        else if (Test) S=Spawn(V.TopSpeed*.54f,75);
        else
        {
            S=Spawn(V.TopSpeed*.071f,187);
            S.Vel.Z=-12;
            S.Rot=FRotator(27,0,19).Quaternion();
        }
        bool Seen=false,Fell=false;
        float Alert=0,Slip=0,Low=float(S.Pos.Z),Lean=0;
        for (int I=0;I<(Bike?840:V.Sea()?1080:1200);++I)
        {
            const float T=Rules.Time=I*Dt;
            FControls C;
            C.Gas=1;
            if (Bike)
            {
                if (Test==0 && T<1.8f && !Mono) C.Pitch=1;
                if (Test==1 && T<1.1f) { C.Gas=0; C.Brake=1; C.Pitch=Mono?0:-1; }
                if (Test==2) C.Turn=T<1?1:T<2?-1:0;
                if (Test>=3)
                {
                    // Graze, recoverable side hit with a 220 ms reaction,
                    // then a much harder broadside that should topple us.
                    C.Gas=.48f;
                    if (I==60)
                    {
                        const FVector Kick(0,Test==3?2.5:Test==4?14.5:22.6,0);
                        S.Vel+=Kick;
                        S.Omega.Z-=Kick.Y*.042;
                        ReactToImpact(S,V,Kick);
                    }
                    if (Test==4 && T>=.72f && T<1.14f) { C.Gas=.15f; C.Turn=.52f; }
                }
            }
            else if (V.Sea())
            {
                if (Sub && !Test) C.Lift=T<3?-1:T<4?0:1;
                if (Test && T<3) { C.Pitch=.5f; C.Turn=1; C.Roll=.6f; C.Boost=true; }
            }
            else if (Cushion)
            {
                // Reverse full trim, then repeat a hard bank on rough water.
                if (!Test) C.Lift=T<3.5f?1:-1;
                else if (T>2 && T<3.7f) { C.Turn=.8f; C.Roll=.4f; }
            }
            else if (Heli) { C.Gas=0; C.Lift=Test?-1:T<3?.7f:0; C.Pitch=Test==2?-1:0; }
            else if (Test && T<1.55f) { C.Turn=1; C.Roll=.51f; C.Pitch=-.35f; }
            Simulate(S,V,C,Rules,Dt,V.Sea() || (Cushion && Test)?Ocean:Bike && Test==2?Curb:Ground);
            if (!Healthy(S)) return false;
            if (Cushion && (S.Grounded || S.Pos.Z>16.15)) return false;
            Low=FMath::Min(Low,float(S.Pos.Z));
            Alert=FMath::Max(Alert,S.PullUp);
            Slip=FMath::Max(Slip,FMath::Abs(S.Slip));
            Lean=FMath::Max(Lean,FMath::Abs(S.Lean));
            if (Bike)
            {
                Fell|=S.CrashTime>0;
                if (Test>=3) Seen|=Test==3?Slip>1:Test==4?Lean>34:Fell;
                else if (Test==2) Seen|=T<.1f && S.Steer<-.01f;
                // A single gyro wheel cannot lift a separate axle. Instead,
                // check fore/aft weight transfer and a synchronized rim.
                else if (Mono) Seen|=T<1 && S.Grounded && S.Wheels[0].Spin==S.Wheels[2].Spin &&
                    (Test?S.Rot.GetForwardVector().Z>.06:S.Rot.GetForwardVector().Z<-.05);
                else Seen|=S.Grounded && !S.Wheels[Test*2].Contact &&
                    (Test?S.Rot.GetForwardVector().Z<-.15:S.Rot.GetForwardVector().Z>.2);
            }
            else if (V.Sea()) Seen|=Test?S.InWater:Sub?S.Pos.Z<-8:S.CrashTime>0;
            else if (Cushion) Seen|=Test?Slip>6:S.Pos.Z>15.8;
            else if (Heli) Seen|=Test?S.Grounded:S.Pos.Z>40;
            else Seen|=Test?S.Pos.Z<73:S.Stalled;
        }
        bool Safe=Seen && S.CrashTime<=0 && S.Rot.GetUpVector().Z>.9;
        if (Bike) Safe&=S.Grounded && FMath::Abs(S.Slip)<8 && (Test!=2 || Lean>15) && Fell==(Test==5);
        else if (V.Sea()) Safe&=S.AirTime<1 && S.Pos.Z>-2 && (!Test || (Slip<45 && S.Damage==0));
        else if (Cushion) Safe&=Slip<35 && FMath::Abs(S.Slip)<2 && S.Damage==0 &&
            (Test || (Low>.35f && S.Pos.Z<=1.05 && std::abs(S.Vel.Z)<.1));
        else if (Heli)
        {
            // Held collective alone should land softly. A simultaneous
            // nose-down command overrides the flare and incurs impact damage.
            Safe&=Test==2?Alert>.1f && S.Damage>0:S.Damage==0;
            Safe&=Test?S.Grounded:std::abs(S.Vel.Z)<.1;
        }
        else
        {
            Safe&=Low>1 && !S.Stalled && S.Damage==0;
            if (Test && V.Kind==EKind::Jet && V.TopSpeed>=200) Safe&=Alert>.1f;
        }
        std::printf("%s %-12s case %d  seen %d  low %6.1f m  slip %4.1f  lean %4.1f  warning %.2f  damage %.2f\n",
            Safe?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Test,int(Seen),Low,Slip,Lean,Alert,S.Damage);
        OK&=Safe;
    }
    if (V.Ability==TEXT("proa"))
    {
        // On this broad reach the wind crosses the deck from port. Shift
        // to windward, then repeat in neutral and with weight to leeward.
        float Run[3]{};
        for (int Side=-1;Side<=1;++Side)
        {
            FRules Sea;
            FState S;
            FControls C;
            for (int K=0;K<1680;++K)
            {
                Sea.Time=K*Dt;
                C.Gas=1;
                C.Roll=float(Side);
                C.Handbrake=K>=1320;
                Simulate(S,V,C,Sea,Dt,Ocean);
                OK&=Healthy(S) && !S.CrashTime;
                if (K==1319)
                {
                    Run[Side+1]=float(S.Pos.X);
                    OK&=S.Deployed>.95f && S.Trim<0 && (Side>0 || S.Transition>.94f);
                }
            }
            OK&=S.Transition<.06f && S.Deployed<.01f;
        }
        OK&=Run[0]>Run[1]+4 && Run[1]>Run[2]+4;
        std::printf("%s %-12s windward %.2f neutral %.2f leeward %.2f m\n",
            OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),Run[0],Run[1],Run[2]);
    }
    return OK;
}

bool Diagnostic(const FSpec& V,const FString& Cmd)
{
    const bool Circle=Cmd==TEXT("loop");
    const bool Brake=Cmd==TEXT("brake");
    const bool Bike=Cmd==TEXT("wheelie");
    const bool Dive=Cmd==TEXT("dive");
    const bool Sea=V.Sea() || Cmd==TEXT("water") || Dive;
    const bool Pivot=Cmd==TEXT("pivot");
    const bool Tack=Cmd==TEXT("tack");
    const bool VTOL=Cmd==TEXT("transition");
    const bool Land=V.Kind==EKind::Car || V.Kind==EKind::Bike;
    const bool Slide=Cmd==TEXT("drift");
    const bool Burn=Cmd==TEXT("burn");
    const bool Hot=Cmd==TEXT("hot");
    const bool Wet=Cmd==TEXT("wet");
    const bool Turn=Cmd==TEXT("turn") || Slide || Hot || Wet;
    const bool Drop=Cmd==TEXT("drop");
    const bool Pull=Cmd==TEXT("pull");
    const float Initial=Circle?47:Brake?27.78f:Hot?V.TopSpeed*.82f:Turn || Drop?29:0;
    FState S=Spawn(Initial,Drop?16.f:Dive?6.f:0.f);
    FControls C;
    FRules Rules;
    auto Probe=Circle?Loop:Sea?Ocean:Ground;
    for (int I=0;I<(Pull?3600:Circle?780:1200);++I)
    {
        const float T=I*Dt;
        Rules.Time=T;
        Rules.Wet=Wet?1.f:0.f;
        C.Gas=Brake || Pivot || Cmd==TEXT("float") || (Turn && !Hot && T<3)?0.f:1.f;
        C.Boost=Cmd==TEXT("boost");
        C.Lift=V.Kind==EKind::Sub || Dive?(T<3?-.5f:T>7?.74f:0.f):V.Kind==EKind::Heli && T<2?.85f:0.f;
        C.Pitch=Bike && T>.8f && T<4?1.f:0.f;
        C.Brake=Brake || (Burn && T<3)?1.f:0.f;
        C.Turn=(Turn || (!Land && !Sea) || Sea || Pivot) && T>.5f && T<2?1.f:0.f;
        if (Tack) C.Turn=T>4 && T<8?.8f:0;
        if (Dive || Cmd==TEXT("float") || Cmd==TEXT("water")) C.Turn=0;
        C.Handbrake=Slide && T>.67f && T<1.44f;
        C.Special=(Cmd==TEXT("special") && T>2) || Dive;
        if (VTOL)
        {
            C.Turn=0;
            C.Special=T<.25f || (T>=4 && T<4.25f);
            C.Lift=T<2?.55f:0;
            C.Gas=T>=4?1.f:0;
        }
        Simulate(S,V,C,Rules,Dt,Probe);
        if (!Healthy(S)) return false;
        const int Interval=Pull?120:(T<=3?12:60);
        if (I%Interval==Interval-1)
        {
            if (Pivot) std::printf("  track L/R=%5.2f/%5.2f  ",S.Wheels[0].Speed,S.Wheels[1].Speed);
            if (Tack) std::printf("  sail=%5.1f deg %3.0f%%  ",S.Trim,S.Deployed*100);
            Trace(S,I);
        }
    }
    return true;
}
bool MotorTest(const FSpec& V)
{
    // Check the steady curve against each engine's own nameplate limits.
    bool OK=true;
    float Peak=0;
    for (int K=0;K<=100;++K)
    {
        const float RPM=V.Redline*(K*.01f);
        const float Torque=Powertrain::TorqueAt(V,RPM);
        const float Power=Torque*RPM*.00010472f;
        Peak=FMath::Max(Peak,Power);
        OK&=Torque>=0 && Torque<=V.Torque+.01f && Power<=V.Power+.1f;
    }
    // Hold a single dynamometer speed, step to full throttle, then vent.
    // Report actual torque after 100 ms alongside the steady-state output.
    FState S;
    FRules Rules;
    FControls C;
    S.Manual=S.Grounded=true;
    S.Gear=V.Gears;
    const float Setpoint=V.Ability==TEXT("sled")?.76f:.57f; // CVT holds its own rpm.
    S.Rpm=V.Redline*Setpoint;
    const float Road=V.TopSpeed*Setpoint/V.Ratio;
    for (auto& W:S.Wheels) W.Speed=Road;
    float Pickup=0,Settled=0,Pressure=0;
    for (int K=1;K<=312;++K)
    {
        C.Gas=K<=240?1.f:0.f;
        Dynamics::Transmission(S,V,C,Rules,Road,0,false,Dt);
        OK&=S.Pressure>=0 && S.Pressure<=1 && S.MotorLoad>=0 && S.MotorLoad<=1;
        if (K==12) Pickup=S.Torque;
        if (K==240) {Settled=S.Torque;Pressure=S.Pressure;}
    }
    OK&=Pickup>0 && Pickup<=Settled+.1f && S.Torque==0 && Settled>0;
    if (V.Engine==EEngineProfile::Turbo)
        OK&=Pressure>.95f && S.Pressure<.05f && Pickup<Settled*.90f;
    else OK&=S.Pressure==0;
    // A continuous speed ramp must not cause hunting between two ratios.
    S=FState();
    S.Grounded=true;
    C.Gas=1;
    for (int K=0;K<1920;++K)
    {
        const float Speed=V.TopSpeed*.98f/V.Ratio*(K/1920.f);
        const int32 Last=S.Gear;
        for (auto& W:S.Wheels) W.Speed=Speed;
        Dynamics::Transmission(S,V,C,Rules,Speed,0,false,Dt);
        OK&=S.Gear>=Last && S.Gear<=V.Gears;
    }
    OK&=S.Gear==V.Gears;
    const int32 Highest=S.Gear;
    if (V.HasGearbox())
    {
        // Releasing W for 200 ms during turn-in must not cause an upshift
        // followed immediately by kickdown when the driver reapplies power.
        const float First=V.TopSpeed/V.Ratio/std::pow(Dynamics::GearStep(V),float(V.Gears-1));
        const float Speed=.72f*First;
        S=FState();
        S.Grounded=true;
        for (auto& W:S.Wheels) W.Speed=Speed;
        for (int K=0;K<120;++K)
        {
            C.Gas=K<36 || K>=60?1.f:0.f;
            S.Lateral=K>=36 && K<85?5.1f:0.f;
            Dynamics::Transmission(S,V,C,Rules,Speed,0,false,Dt);
            OK&=S.Gear==1;
        }
        // A sustained lift after straightening should allow cruising.
        C.Gas=0;
        for (int K=0;K<180;++K) Dynamics::Transmission(S,V,C,Rules,Speed,0,false,Dt);
        OK&=S.Gear>1;
        S=Spawn(.73f*V.TopSpeed/V.Ratio);
        C.Gas=1.f;
        Simulate(S,V,C,Rules,Dt,Ground);
        OK&=S.Gear>=2 && S.ShiftTime==0 && S.Rpm>.45f*V.Redline && S.Rpm<=V.Redline;
    }
    float Release=0, Cut=0, Hottest=20;
    if (V.HasTyres())
    {
        auto Ice=[](const FVector& O,const FVector& D,float Range)
        {
            FGround H=Ground(O,D,Range);
            H.Surface=ESurface::Ice;
            return H;
        };
        S=Spawn(0);
        C.Gas=1;
        for (int K=0;K<96;++K)
        {
            Simulate(S,V,C,Rules,Dt,Ice);
            Cut=FMath::Max(Cut,S.TorqueCut);
            OK&=S.BrakeRelease==0 && Cut<=1;
        }
        S=Spawn(FMath::Min(81.f,.87f*V.TopSpeed));
        C.Gas=0;
        C.Brake=1;
        for (int K=0;K<520;++K)
        {
            Simulate(S,V,C,Rules,Dt,K<72?+Ice:Ground);
            Release=FMath::Max(Release,S.BrakeRelease);
            OK&=Release<=1 && S.TorqueCut==0;
            for (float Heat:S.Disc) Hottest=FMath::Max(Hottest,Heat);
            if (S.Speed<1.6f) break; // Holding the brake after a stop engages reverse.
        }
        OK&=Release>.1f && Hottest>20.05f && Hottest<=1000;
        Rules.ABS=Rules.TC=false;
        C.Brake=0;
        for (int K=0;K<240;++K) Simulate(S,V,C,Rules,Dt,Ground);
        for (float Heat:S.Disc) OK&=Heat<Hottest && Heat>=20;
        OK&=S.BrakeRelease==0 && S.TorqueCut==0;
    }
    std::printf("%s %-12s profile %d  peak %.1f kW  pickup %.1f/%.1f Nm  pressure %.2f  gear %d/%d  ABS %.2f  TC %.2f  disc %.1f C\n",
        OK?"ok ":"BAD",TCHAR_TO_UTF8(*V.Id),int(V.Engine),Peak,Pickup,Settled,Pressure,Highest,V.Gears,Release,Cut,Hottest);
    return OK;
}

bool PedalTest(const FSpec& V)
{
    FRules Rules;
    FTricks Tricks;
    bool OK=true;
    float Height[2]{},Dist[2]{},Energy[2]{};
    for (int I=0;I<2;++I)
    {
        Tricks.Reset();
        FState S=Spawn(8);
        FControls C;
        for (int K=0;K<288;++K)
        {
            C.Special=K>=35 && K<(I?83:39);
            Simulate(S,V,C,Rules,Dt,Ground);
            Tricks.Step(S,C,0,Dt,true);
            Height[I]=FMath::Max(Height[I],float(S.Pos.Z));
            OK=OK && Healthy(S) && !S.CrashTime;
        }
        OK=OK && S.Grounded && !S.HopCharge && Tricks.Hops==1 && Tricks.Last>0 && Tricks.Bunny;
        S=Spawn(7);
        C.Gas=1;
        for (int K=0;K<480;++K)
        {
            C.Boost=!I || K%60<18;
            Simulate(S,V,C,Rules,Dt,Ground);
        }
        Dist[I]=float(S.Pos.X);
        Energy[I]=S.Boost;
    }
    FState S=Spawn(9);
    FControls C;
    Tricks.Reset();
    C.Pitch=1;
    float Balance=0;
    for (int K=0;K<360;++K)
    {
        if (K==240) C.Handbrake=true;
        if (K==255) {C.Pitch=0;C.Handbrake=false;}
        Simulate(S,V,C,Rules,Dt,Ground);
        Tricks.Step(S,C,0,Dt,true);
        Balance=FMath::Max(Balance,S.ManualTime);
        OK=OK && !S.CrashTime;
    }
    OK=OK && Balance>1.f && S.Wheels[0].Contact && !S.ManualTime &&
        Tricks.Manuals==1 && Tricks.LongestManual>1 && Tricks.Last>0 &&
        Height[0]>.32f && Height[1]>Height[0]+.41f && Dist[1]>Dist[0] && Energy[1]>Energy[0];
    // Retain totals after a reset. Roll a second manual directly into a hop.
    Tricks.Reset(false);
    S=Spawn(11);
    for (int K=0;K<420;++K)
    {
        C.Pitch=K<224?1.f:0.f;
        C.Special=K>=170 && K<224;
        Simulate(S,V,C,Rules,Dt,Ground);
        Tricks.Step(S,C,0,Dt,true);
    }
    OK=OK && Tricks.Hops==1 && Tricks.Manuals==2 && Tricks.ManualSeconds>=.75f && Tricks.Bunny;
    std::printf("%s%-13s hop %.2f/%.2f manual %.2f push %.1f/%.1f reserve %.2f/%.2f linked %d+%d score %d\n",
        OK?"":"BAD ",TCHAR_TO_UTF8(*V.Id),Height[0],Height[1],Balance,Dist[0],Dist[1],Energy[0],Energy[1],
        Tricks.Hops,Tricks.Manuals,Tricks.Score);
    return OK;
}

bool TyreTest(const FSpec& V)
{
    bool OK=true;
    float Dry[4],Damp[4],Wet[4];
    FTyreSet Set;
    for (int32 K=0;K<4;++K)
    {
        Set.Fit(uint8(K));
        const float Cold=Set.Grip(0,0);
        OK=OK && Set.Life()==1 && Set.Hottest()==28;
        Set.Heat[0]=Set.Ideal();
        Dry[K]=Set.Grip(0,0);
        Damp[K]=Set.Grip(0,.58f);
        Wet[K]=Set.Grip(0,1);
        Set.Wear[0]=.70f;
        OK=OK && Set.Grip(0,0)>Cold;
        Set.Wear[0]=1;
        OK=OK && !Set.Life() && Set.Grip(0,0)<Cold;
        Set.Wear[0]=0;
        Set.Heat[0]+=55;
        OK=OK && Set.Grip(0,0)<Dry[K] && Set.Grip(1,0)==Cold;
    }
    OK=OK && Dry[1]>Dry[0] && Dry[0]>Dry[2] && Dry[2]>Dry[3];
    for (int32 I=0;I<3;++I) OK=OK && Wet[3]>Wet[I] && Damp[3]>Damp[I];

    FControls C;
    FRules Rules;
    C.Gas=.48f;
    FState S=Spawn(FMath::Min(31.f,.75f*V.TopSpeed));
    // An inactive ruleset must ignore even a completely worn set.
    FState Off=S;
    Off.Tyres.Wear[0]=1.f;
    for (int K=0;K<120;++K)
    {
        Simulate(S,V,C,Rules,Dt,Ground);
        Simulate(Off,V,C,Rules,Dt,Ground);
    }
    OK=OK && Off.Pos.Equals(S.Pos,1e-7) && Off.Tyres.Average()==28 && S.Tyres.Life()==1;
    Rules.TyreRate=1;
    for (int K=0;K<960;++K)
    {
        if (K==720) {C.Gas=0;C.Brake=1;}
        const float Wear=S.Tyres.Worn();
        Simulate(S,V,C,Rules,Dt,Ground);
        OK=OK && Healthy(S) && S.Tyres.Worn()>=Wear && S.Tyres.Worn()<=1;
    }
    const float Heat=S.Tyres.Hottest(), Wear=S.Tyres.Worn();
    S.Tyres.Cool(40.f,1.f,.5f);
    OK=OK && Heat>28 && Wear>0 && S.Tyres.Hottest()<Heat && S.Tyres.Worn()==Wear;
    S.Tyres.Fit(2);
    OK=OK && S.Tyres.Life()==1 && S.Tyres.Hottest()==28 && S.Tyres.Compound==2;
    std::printf("%s%-13s hottest %.1f C tread lost %.2f%%\n",OK?"":"BAD ",TCHAR_TO_UTF8(*V.Id),Heat,100*Wear);
    return OK;
}

bool TerrainTest(const FSpec& V)
{
    FControls C;
    C.Gas=.24f;
    FRules Rules;
    bool OK=true;
    float Gravel=0, Sand=0;
    for (auto Surface:{ESurface::Gravel,ESurface::Sand,ESurface::Ice,ESurface::Asphalt})
    {
        FState S=Spawn(FMath::Min(31.f,.75f*V.TopSpeed));
        const bool Hard=Surface==ESurface::Asphalt || Surface==ESurface::Ice;
        auto Soil=[&](const FVector& O,const FVector& D,float Range)
        {
            FGround H=Ground(O,D,Range);
            H.Surface=Surface;
            return H;
        };
        for (int K=0;K<240;++K)
        {
            Simulate(S,V,C,Rules,Dt,Soil);
            OK=OK && Healthy(S) && !S.CrashTime && S.Roughness>=0 && S.Roughness<=1;
            if (Surface==ESurface::Gravel) Gravel+=S.Roughness/240;
            if (Hard) OK=OK && S.Roughness==0;
            for (const FWheel& W:S.Wheels)
            {
                OK=OK && FMath::Abs(W.Rut)<=.02301f && (!Hard || W.Rut==0);
                if (Surface==ESurface::Sand) Sand=FMath::Max(Sand,W.Rut);
            }
        }
    }
    OK=OK && Gravel>.03f && Sand>.003f;
    std::printf("%s%-13s gravel vibration %.3f sand depth %.2f mm\n",OK?"":"BAD ",TCHAR_TO_UTF8(*V.Id),Gravel,1000*Sand);
    return OK;
}

bool LaunchTest(const FSpec& V)
{
    bool OK=true;
    float PeakSlip=0, OpenSlip=0;
    auto Run=[&](int Type,bool Manual,bool TC)
    {
        FState S=Spawn(0,.14f);
        FRules Rules;
        Rules.TC=TC;
        FControls C;
        C.Manual=Manual;
        const float Sweet=GridLaunch::Sweet(V);
        const float Idle=GridLaunch::Electric(V)?0.f:FMath::Clamp(.12f*V.Redline,290.f,1450.f)/V.Redline;
        C.Gas=Type==0?0.f:Type==1?1.f:(Sweet-Idle)/(.928f-Idle);
        const float Rate=1.36f*FMath::Clamp(FMath::Sqrt(1420.f/V.Mass),.72f,1.39f);
        for (int K=359;K>=0;--K)
        {
            // At 30 Hz a single keyboard sample spans four fixed steps.
            if (Type==3 && K%4==3) C.Gas=(K+1)*Dt<=(Sweet-Idle)/Rate?1.f:0.f;
            GridLaunch::Stage(S,V,C,(K+1)*Dt,Dt);
        }
        OK=OK && S.Pos.Size2D()==0 && S.Vel.IsNearlyZero() && S.Boost==1.f &&
            GridLaunch::Ready(S,V)==(Type>=2) && (S.LaunchTime>0)==(Type>0);
        C.Gas=1;
        for (int K=0;K<180;++K)
        {
            Simulate(S,V,C,Rules,Dt,Ground);
            if (Type && K<120)
                for (const auto& W:S.Wheels)
                {
                    float& Peak=TC?PeakSlip:OpenSlip;
                    Peak=FMath::Max(Peak,FMath::Abs(W.Slip));
                }
        }
        OK=OK && Healthy(S) && S.Pos.X>.18 && S.LaunchTime==0 && S.LaunchCharge==0;
        return float(S.Pos.X);
    };
    const float Normal=Run(0,false,true), Held=Run(1,false,true), Timed=Run(2,false,true);
    const float Manual=Run(2,true,true), Open=Run(1,false,false), Keys=Run(3,false,true);
    OK=OK && Timed>Held && Keys>Held && Timed>Normal && Held>.97f*Normal;
    std::printf("%s%-13s normal %.3f held %.3f timed %.3f manual %.3f noTC %.3f slip %.2f/%.2f keys %.3f\n",
        OK?"":"BAD ",TCHAR_TO_UTF8(*V.Id),Normal,Held,Timed,Manual,Open,PeakSlip,OpenSlip,Keys);
    return OK;
}
bool DamageTest(const FSpec& V)
{
    const float Speed=FMath::Min(37.f,.75f*V.TopSpeed);
    auto Run=[&](int Index,bool Enabled,bool Repaired,FProbe Probe,float Energy=.24f)
    {
        FState S=Spawn(Speed);
        if (Index>=0) S.Impact(V,FVector((Index<2?.5:-.5)*V.Length,(Index&1?.44:-.44)*V.Width,.38*V.Height),Energy);
        if (Repaired) S.Repair();
        FRules R;
        R.Damage=Enabled;
        for (int I=0;I<180;++I) Simulate(S,V,FControls{},R,Dt,Probe);
        return S;
    };
    const FState Sound=Run(-1,true,false,Ground), Left=Run(0,true,false,Ground);
    const FState Right=Run(1,true,false,Ground), Rear=Run(3,true,false,Ground);
    const FState Fixed=Run(0,true,true,Ground), Off=Run(0,false,false,Ground), Bump=Run(1,true,false,Curb);
    const bool Bike=V.Kind==EKind::Bike && V.Ability!=TEXT("sidecar");
    const float Deformed=Bike?.336f:.672f;
    FState Recovered;
    Recovered.CopyDamage(Right,.58f);
    bool OK=Healthy(Left) && Healthy(Right) && Healthy(Rear) && Healthy(Bump) &&
        FMath::Abs(Right.CornerDamage[1]-Deformed)<.0001f && Right.Bend(2)==0 &&
        FMath::Abs(Recovered.CornerDamage[1]-.58f*Deformed)<.0001f &&
        FMath::Abs(Recovered.Damage-.58f*.24f)<.0001f && Right.Grounded && Bump.Grounded &&
        (Off.Pos-Sound.Pos).Size()<.0001 && (Fixed.Pos-Sound.Pos).Size()<.0001 &&
        Fixed.Bend(0)==0 && Fixed.Damage==0 && Fixed.RadiusScale(0)==1;
    // A pose update or full repair at walking speed should leave no latent
    // alignment error that could return with the next minor scratch.
    Recovered.Damage=0;
    Simulate(Recovered,V,FControls{},FRules{},Dt,Ground);
    Recovered.Impact(V,FVector::ZeroVector,.01f);
    OK=OK && Recovered.Bend(1)==0;
    // A new vehicle can inherit engine wear without inheriting a bent
    // wheel. A recovered vehicle keeps its own reduced suspension damage.
    FState Fresh=Spawn(.003f), Restore=Fresh;
    Fresh.Damage=Right.Damage*.58f;
    Restore.CopyDamage(Right,.58f);
    FRules Rules;
    Rules.Damage=true;
    for (int I=0;I<240;++I)
    {
        Simulate(Restore,V,FControls{},Rules,Dt,Ground);
        Simulate(Fresh,V,FControls{},Rules,Dt,Ground);
    }
    OK=OK && Fresh.Bend(1)==0 && Restore.Bend(1)>0 && Restore.Speed<.05f &&
        Fresh.Speed<.05f && Restore.Pos.Size2D()<.02 && Fresh.Pos.Size2D()<.02;
    if (V.HasTyres() && V.Kind!=EKind::Bike)
    {
        // The same weighted contact drives the visual sidewall and physical
        // radius. Exercise progression and copy/repair on each corner.
        float Health[4]={};
        for (int Index=0;Index<4;Index++)
        {
            FState Crash;
            const FVector Point((Index<2?.5:-.5)*V.Wheelbase,(Index&1?.5:-.5)*V.Width,.41*V.Height);
            float LastFlat=0,LastHealth=1;
            for (int Step=1;Step<=41;Step++)
            {
                Crash.Impact(V,Point,.01f);
                const float Flat=Crash.Puncture(Index),Drive=Crash.DriveHealth(V);
                OK=OK && Flat>=LastFlat && Flat<=1 && Drive<=LastHealth && Drive>=.3f &&
                    Crash.Puncture(Index^1)==0 && Crash.Puncture(Index^2)==0;
                LastFlat=Flat;
                LastHealth=Drive;
            }
            Health[Index]=LastHealth;
            FState Replay;
            Replay.CopyDamage(Crash);
            OK=OK && LastFlat==1 && Replay.Puncture(Index)==1 && Replay.DriveHealth(V)==LastHealth &&
                Replay.RadiusScale(Index,true)<.86f && Replay.RadiusScale(Index^1,true)==1;
            Replay.Repair();
            OK=OK && Replay.RadiusScale(Index,true)==1 && Replay.Puncture(Index)==0 && Replay.DriveHealth(V)==1;
        }
        OK=OK && Health[0]==Health[1] && Health[2]==Health[3] && Health[0]<Health[2];
    }
    // Fully compressed, worn quarter on the edge of a wet kerb. Follow
    // it across changing tyre surfaces and check compression hard stops.
    auto Split=[](const FVector& O,const FVector& D,float Range)
    {
        auto H=Curb(O,D,Range);
        H.Surface=O.X>11?ESurface::Gravel:O.Y<0?ESurface::Ice:ESurface::Asphalt;
        return H;
    };
    Rules.Wet=.64f;
    FState Mixed=Spawn(Speed);
    Mixed.Impact(V,FVector(V.Length*.48,V.Width*.45,.2),.79f);
    FControls Driver;
    for (int I=0;I<280;++I)
    {
        Driver.Brake=I>134?.77f:0.f;
        Simulate(Mixed,V,Driver,Rules,Dt,Split);
        OK=OK && Healthy(Mixed) && Mixed.Pos.Z>-.5 && Mixed.Pos.Z<1.55;
        for (const auto& W:Mixed.Wheels)
            OK=OK && W.Load>=0 && W.Compression>=0 && W.Compression<=1 && FMath::Abs(W.Travel)<=.501f*V.Travel;
    }
    if (V.Id==TEXT("apex") || V.Id==TEXT("nova"))
    {
        const FState Blowout=Run(1,true,false,Ground,.41f), Opposite=Run(0,true,false,Ground,.41f);
        const FState Ignored=Run(1,false,false,Ground,.41f),Repaired=Run(1,true,true,Ground,.41f);
        std::printf("  puncture %.3f pull %.3f coast delta %.3f disabled %.5f repaired %.5f\n",
            Blowout.Puncture(1), Blowout.Pos.Y,Sound.Speed-Blowout.Speed,
            (Ignored.Pos-Sound.Pos).Size(),(Repaired.Pos-Sound.Pos).Size());
        // Drag rises on a flat while lateral stiffness falls. The pull must
        // mirror the side struck, even when a bent inflated tyre steers more.
        OK=OK && Healthy(Blowout) && Healthy(Opposite) && Blowout.Puncture(1)==1 &&
            Blowout.Speed<Right.Speed && Blowout.Pos.Y>.15 && FMath::Abs(Blowout.Pos.Y+Opposite.Pos.Y)<.02 &&
            (Ignored.Pos-Sound.Pos).Size()<.0001 &&
            (Repaired.Pos-Sound.Pos).Size()<.0001;
        OK=OK && Left.Pos.Y<-.1 && Right.Pos.Y>.1 && FMath::Abs(Left.Pos.Y+Right.Pos.Y)<.02 &&
            Right.Speed<Sound.Speed && Right.Pos.Y<3;
    }
    std::printf("%s%-13s pull: %6.2f %6.2f rear: %6.2f coast delta: %5.2f sag: %6.3f bump: %6.3f rest: %5.3f mixed: %6.3f\n",
        OK?"":"BAD ",TCHAR_TO_UTF8(*V.Id),Left.Pos.Y,Right.Pos.Y,Rear.Pos.Y,Sound.Speed-Right.Speed,
        Right.Pos.Z-Sound.Pos.Z,Bump.Pos.Z,Restore.Speed,Mixed.Pos.Z);
    return OK;
}
bool Measure(const FSpec& V)
{
    FState S;
    FControls C;
    C.Gas=1;
    FRules R;
    const bool Air=V.Air() || V.Kind==EKind::Hover;
    const bool Sea=V.Sea();
    if (V.Kind==EKind::Heli) C.Lift=.15f;
    float T100=0, V10=0;
    for (int I=0;I<2400;I++)
    {
        R.Time=I*Dt;
        Simulate(S,V,C,R,Dt,Sea?Ocean:Ground);
        if (!Healthy(S)) return false;
        if (!T100 && S.Speed>=27.7778f) T100=R.Time+Dt;
        if (I==1199) V10=S.Speed*3.6f;
    }
    std::printf("%-13s 0-100 %5.2fs  10s:%6.1f  20s:%6.1f km/h   z:%6.2f",
                TCHAR_TO_UTF8(*V.Id),T100,V10,S.Speed*3.6f,S.Pos.Z);
    if (Air || Sea)
    {
        std::puts("");
        return S.Speed>4 && (Sea?std::abs(S.Pos.Z)<4:S.Pos.Z>.5);
    }
    // A bicycle cannot reach 100 km/h on its own.
    S=Spawn(FMath::Min(27.78f,V.TopSpeed));
    C.Gas=0; C.Brake=1;
    for (int I=0;I<1200 && S.Vel.X>.05;I++) Simulate(S,V,C,R,Dt,Ground);
    std::printf("   stop:%5.1fm",S.Pos.X);
    S=Spawn(FMath::Min(30.f,V.TopSpeed));
    C.Brake=0;
    float MaxSlip=0, MaxG=0;
    for (int I=0;I<480;I++)
    {
        C.Turn=I>=36 && I<216?1.f:0.f;
        Simulate(S,V,C,R,Dt,Ground);
        MaxSlip=FMath::Max(MaxSlip,std::abs(S.Slip));
        MaxG=FMath::Max(MaxG,std::abs(S.Lateral)/9.81f);
    }
    std::printf("   turn:%5.2fg   slip:%4.1f deg   recover:%5.1f\n",MaxG,MaxSlip,S.Slip);
    return Healthy(S) && S.Grounded && std::abs(S.Slip)<12 && MaxSlip<55;
}
}
int wmain(int Argc,wchar_t** Argv)
{
    using namespace OD;
    if (Argc<2) return 2;
    std::FILE* File=nullptr;
    if (_wfopen_s(&File,Argv[1],L"rb") || !File) return 2;
    std::fseek(File,0,SEEK_END);
    const long Bytes=std::ftell(File);
    std::rewind(File);
    TArray<char> Data;
    Data.SetNumZeroed(Bytes+1);
    const long Got=long(std::fread(Data.GetData(),1,Bytes,File));
    std::fclose(File);
    if (Got!=Bytes) return 2;
    FString Text=UTF8_TO_TCHAR(Data.GetData());
    TArray<TSharedPtr<FJsonValue>> Entries;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Entries)) return 2;
    FString Cmd=Argc>2?Argv[2]:TEXT("brief");
    FString Filter;
    if (Cmd.Contains(TEXT(":"))) { FString Verb; Cmd.Split(TEXT(":"),&Verb,&Filter); Cmd=Verb; }
    const bool Brief=Cmd==TEXT("brief");
    const bool Control=Cmd==TEXT("inputs");
    const bool Dodge=Cmd==TEXT("evasion");
    const bool Impacts=Cmd==TEXT("contact");
    const bool Damage=Cmd==TEXT("damage");
    const bool Launch=Cmd==TEXT("launch");
    const bool Terrain=Cmd==TEXT("terrain");
    const bool Tyres=Cmd==TEXT("tyres");
    const bool Pedals=Cmd==TEXT("pedals");
    const bool Motor=Cmd==TEXT("motor");
    const bool Haul=Cmd==TEXT("tow");
    const bool Tricks=Cmd==TEXT("trick");
    const bool Manual=Cmd==TEXT("manual");
    const bool Tune=Cmd==TEXT("setup");
    const bool Recover=Cmd==TEXT("recovery");
    int Matched=0, Failed=0;
    for (const auto& Entry:Entries)
    {
        FSpec V=Fleet::Read(*Entry->AsObject());
        if (Filter.IsEmpty() && !Brief && !Control && !Dodge && !Tricks && !Manual && !Tune && !Recover && !Impacts && !Damage && !Launch && !Terrain && !Tyres && !Pedals && !Motor && !Haul && Cmd!=TEXT("fleet")) Filter=TEXT("apex");
        if (!Filter.IsEmpty() && V.Id!=Filter) continue;
        if (Haul && !FTowWorld::Tractor(V) && V.Ability!=TEXT("tow") && V.Ability!=TEXT("grapple")) continue;
        if (Manual && !V.HasGearbox()) continue;
        if (Launch && !GridLaunch::Eligible(V,FState{})) continue;
        if (Tyres && !V.HasTyres()) continue;
        if (Pedals && !V.Pedals()) continue;
        if (Motor && (V.Air() || V.Sea() || V.Kind==EKind::Hover || V.Pedals())) continue;
        if (Tune && ((V.Kind!=EKind::Car && V.Kind!=EKind::Amphibian) || V.Ability==TEXT("tank") ||
            V.Ability==TEXT("dozer") || V.Ability==TEXT("icesail") || V.Ability==TEXT("sled"))) continue;
        if (Recover && !V.Air() && !V.Sea() && V.Kind!=EKind::Hover && V.Kind!=EKind::Amphibian &&
            (V.Kind!=EKind::Bike || V.Ability==TEXT("sidecar"))) continue;
        if ((Control || Dodge || Tricks || Damage || Terrain) && (V.Air() || V.Sea() || V.Kind==EKind::Hover)) continue;
        if (Brief && Filter.IsEmpty() && V.Id!=TEXT("apex") && V.Id!=TEXT("orbit") &&
            V.Id!=TEXT("dart") && V.Id!=TEXT("talon") && V.Id!=TEXT("shrike") && V.Id!=TEXT("surge")) continue;
        Matched++;
        const bool OK=Motor?MotorTest(V):Pedals?PedalTest(V):Tyres?TyreTest(V):Terrain?TerrainTest(V):Launch?LaunchTest(V):Damage?DamageTest(V):Tune?Setup(V):Haul?Towing(V):Impacts?Contact(V):Control?Inputs(V):Dodge?Evasion(V):Tricks?Trick(V):Manual?Gearbox(V):V.Ability==TEXT("canopy")?Glide(V,Cmd==TEXT("glide")):
            Recover?Recovery(V):Brief || Cmd==TEXT("fleet")?Measure(V):Diagnostic(V,Cmd);
        if (!OK) Failed++;
    }
    return Matched==0?2:Failed?1:0;
}
