#include "Foot.h"
#include "UObject/WeakObjectPtr.h"
#include "Session.h"
#include "Combat.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace OD
{
namespace Walking
{
constexpr float Radius=.31f;
constexpr float Height=1.81f;
constexpr float StepUp=.37f;
static float Blend(float Rate,float Dt) {return 1.f-FMath::Exp(-Rate*Dt);}
static FVector Forward(float Yaw) {return FRotator(0,Yaw,0).Vector();}
static FVector Size(const FRacer& R)
{
    // Measure the fuselage rather than blocking a pedestrian several metres
    // from the cockpit with the projected width of the wing or rotor.
    const double Across=R.V.Air()?FMath::Min(1.74,R.V.Width*.22):R.V.Width*.49;
    return FVector(R.V.Length*.49,FMath::Max(.33,Across),R.V.Height);
}
static FVector LocalPoint(const FRacer& R,FVector Point)
{
    return FRotator(0,R.S.Rot.Rotator().Yaw,0).UnrotateVector(Point-R.S.Pos);
}
static void Avoid(const FRacer& R,FVector& Point,FVector& Velocity)
{
    const FVector Bounds=Size(R);
    if (FVector::DistSquared2D(Point,R.S.Pos)>FMath::Square(Bounds.X+Bounds.Y+1.)) return;
    const FVector Local=LocalPoint(R,Point);
    if (Local.Z>Bounds.Z || Local.Z<-Height) return;
    const float X=float(Bounds.X+Radius-FMath::Abs(Local.X));
    const float Y=float(Bounds.Y+Radius-FMath::Abs(Local.Y));
    if (X<=0 || Y<=0) return;
    const FVector Axis=Forward(float(R.S.Rot.Rotator().Yaw));
    const FVector N=X<Y?Axis*(Local.X<0?-1.:1.):(FVector::UpVector^Axis)*(Local.Y<0?-1.:1.);
    Point+=N*FMath::Min(X,Y);
    const double Into=(Velocity-R.S.Vel)|N;
    if (Into<0) Velocity+=N*FMath::Min(9.,-Into);
}
static bool SeaFloor(const FGround& Hit)
{
    return Hit.Hit && Hit.Surface==ESurface::Water;
}
}

void FFoot::Park(FRacer& Driver) const
{
    Driver.Input=FControls();
    Driver.Input.Handbrake=true;
}

bool FFoot::CanEnter(const FRacer& Driver) const
{
    if (!Active || Driver.S.Speed>4.3f) return false;
    const FVector P=Walking::LocalPoint(Driver,Pos);
    const FVector Bounds=Walking::Size(Driver);
    const float X=FMath::Max(0.f,float(FMath::Abs(P.X)-Bounds.X));
    const float Y=FMath::Max(0.f,float(FMath::Abs(P.Y)-Bounds.Y));
    return X*X+Y*Y<3.24f && P.Z>-2.32 && P.Z<Bounds.Z+1.1;
}

bool FFoot::Exit(FSession& Game,FRacer& Driver)
{
    using namespace Walking;
    if (Active || Game.Race) return false;
    const FState& S=Driver.S;
    if (S.Speed>3.4f || S.CrashTime>0 || S.Rot.GetUpVector().Z<.64)
    {
        Game.Notify(TEXT("Stop before stepping out"));
        return false;
    }
    const FVector Bounds=Size(Driver);
    const FVector ForwardDir=S.Rot.GetForwardVector().GetSafeNormal2D();
    const FVector Right=FVector::UpVector^ForwardDir;
    for (int32 I=0;I<8;++I)
    {
        const double Sign=I%2?-1.:1.;
        const double Offset=I<2?0.:I<4?-.64:.64;
        const FVector Away=I<6?Right*(-Sign*(Bounds.Y+.88))+ForwardDir*(Bounds.X*Offset):
            ForwardDir*(Sign*(Bounds.X+.86));
        const FVector Want=S.Pos+Away;
        const FGround Floor=Game.Probe(Want+FVector::UpVector*1.42,FVector::DownVector,4.1f);
        if (!Floor.Hit || Floor.Normal.Z<.66 || FMath::Abs(Floor.Point.Z-S.Pos.Z)>1.82) continue;
        const bool Water=SeaFloor(Floor);
        FVector Target=Floor.Point;
        FVector Test=FVector::ZeroVector;
        Game.Island.Resolve(Target,Test,Radius,Height,true);
        if (FVector::DistSquared(Target,Floor.Point)>.04) continue;
        Game.VisitTraffic([&](const FRacer& Other){Avoid(Other,Target,Test);});
        if (FVector::DistSquared(Target,Floor.Point)>.04) continue;
        Pos=Target;
        Vel=FVector::ZeroVector;
        Yaw=Heading=float(S.Rot.Rotator().Yaw);
        Pitch=-9.f;
        Grounded=!Water;
        Swimming=Water;
        if (Swimming) Pos.Z=Game.Rules.Water+Wave(Pos,Game.SimTime,Game.Rules.Wet);
        Active=true;
        Support=Floor.Normal;
        ViewY=float(Pos.Z);
        Park(Driver);
        Game.Cut=true;
        Game.LookBack=false;
        Game.ViewPitch=Game.ViewYaw=0;
        return true;
    }
    Game.Notify(TEXT("Find a level place to step out"));
    return false;
}

bool FFoot::Enter(FSession& Game,FRacer& Driver)
{
    if (!CanEnter(Driver))
    {
        Game.Notify(TEXT("Move closer to ")+Driver.V.Name);
        return false;
    }
    Driver.Input=FControls();
    Game.Cut=true;
    Game.ViewYaw=Game.ViewPitch=0;
    Game.LookBack=false;
    Clear();
    return true;
}

bool FFoot::Read(FSession& Game,float Dt)
{
    if (Game.Online || Game.Race || !Game.PC || Game.Screen!=EScreen::Drive) return false;
    auto& Driver=Game.Me();
    auto Tap=[&](FKey Key){return Game.PC->WasInputKeyJustPressed(Game.Bound(Key));};
    auto Held=[&](FKey Key){return Game.PC->IsInputKeyDown(Game.Bound(Key));};
    auto Axis=[&](FKey Key)
    {
        const float A=Game.PC->GetInputAnalogKeyState(Key);
        const float Zone=FMath::Clamp(.01f*Game.DeadZone,.03f,.63f);
        return FMath::Sign(A)*FMath::Max(0.f,(FMath::Abs(A)-Zone)/(1-Zone));
    };
    const bool Loop=Game.Bench && Game.Test==TEXT("footloop");
    const bool Range=Game.Bench && Game.Test==TEXT("footarmed");
    const bool Auto=Loop || Range || (Game.Bench && (Game.Test==TEXT("foot") || Game.Test==TEXT("swim")));
    const bool PadDown=Held(EKeys::Gamepad_LeftThumbstick);
    if (!PadDown) Hold=0;
    else if (Hold>=0) Hold+=Dt;
    const bool PadUse=Hold>.42f;
    if (PadUse) Hold=-1;
    if (Tap(EKeys::J) || PadUse)
    {
        if (Active) Enter(Game,Driver);
        else Exit(Game,Driver);
        Hold=PadUse?-1.f:0.f;
        return true;
    }
    if (Auto && !Active)
    {
        Driver.Input=FControls();
        if (Game.Total>.15f && Game.Total<.65f) Exit(Game,Driver);
        return true;
    }
    if (!Active) return false;
    Park(Driver);
    const float MoveX=Axis(EKeys::Gamepad_LeftX), MoveY=Axis(EKeys::Gamepad_LeftY);
    const float LookX=Axis(EKeys::Gamepad_RightX), LookY=Axis(EKeys::Gamepad_RightY);
    Ahead=FMath::Clamp(Held(EKeys::W)-Held(EKeys::S)+MoveY,-1.f,1.f);
    Side=FMath::Clamp(Held(EKeys::D)-Held(EKeys::A)+MoveX,-1.f,1.f);
    Fast=Held(EKeys::LeftShift) || Held(EKeys::Gamepad_FaceButton_Left);
    Duck=Held(EKeys::LeftControl) || Held(EKeys::Gamepad_RightThumbstick);
    const bool Armed=Game.Armed() && Game.Combat;
    const bool Wheel=Armed && Game.Combat->WheelOpen();
    Walk=Armed?Game.Combat->Aiming():Held(EKeys::LeftAlt) || Held(EKeys::Gamepad_LeftTrigger);
    const bool Leap=Tap(EKeys::SpaceBar) || Tap(EKeys::Gamepad_FaceButton_Bottom);
    if (Leap) Jump=.15f;
    float X=0,Y=0;
    Game.PC->GetInputMouseDelta(X,Y);
    if (FMath::Abs(MoveX)+FMath::Abs(MoveY)+FMath::Abs(LookX)+FMath::Abs(LookY)>.05f ||
        Held(EKeys::Gamepad_RightTrigger) || Held(EKeys::Gamepad_LeftTrigger)) Pad=true;
    if (FMath::Abs(X)+FMath::Abs(Y)>.05f || Held(EKeys::W) || Tap(EKeys::SpaceBar) || Tap(EKeys::LeftMouseButton)) Pad=false;
    const float Scale=Wheel?0.f:Armed && Walk?.57f:1.f;
    Heading=FMath::UnwindDegrees(Heading+(X*.17f+LookX*Dt*163.f)*Scale);
    Pitch=FMath::Clamp(Pitch+(-Y*.16f+LookY*Dt*119.f)*(Game.LegacyLook?Scale:-Scale),-64.f,56.f);
    if (Range)
    {
        const float T=Game.Total;
        Heading=T<.51f?0.f:FMath::Clamp(-48.f+(T-.52f)*16.f,-48.f,48.f);
        Pitch=3.25f;
        Ahead=Side=0;
        return true;
    }
    if (Auto)
    {
        const float T=Game.Total;
        Side=0;
        Ahead=Loop?(T<.6f?0:T<2.5f?1:T<3.f?0:T<4.9f?-1:0):T>.56f && T<6.f?1:0;
        Fast=!Loop && T>1.3f && T<4.7f;
        Duck=!Loop && T>6.55f && T<7.5f;
        if (!Loop && T>=2.2f && T<2.3f) Jump=.15f;
        if (!Loop && T>3.3f && T<7.f) Heading+=Dt*23.f;
        if (Loop && T>5.54f) Enter(Game,Driver);
    }
    return true;
}

void FFoot::Step(FSession& Game,FRacer& Driver,float Dt)
{
    using namespace Walking;
    if (!Active || Dt<=0) return;
    Park(Driver);
    const FVector Up=FVector::UpVector, F=Forward(Heading);
    const FVector Move=(F*Ahead+(Up^F)*Side).GetClampedToMaxSize(1.);
    const float Amount=float(Move.Size2D());
    const bool Moving=Amount>.025f;
    const bool Focus=!Swimming && (Hands.Aim || Hands.Trigger || Hands.Raised>.3f);
    if (Moving || Focus)
    {
        const float Face=Focus?Heading:float(Move.Rotation().Yaw);
        const float Turn=FMath::FindDeltaAngleDegrees(Yaw,Face);
        Yaw=FMath::UnwindDegrees(Yaw+FMath::Clamp(Turn*Walking::Blend(Swimming?6.f:Focus?21.f:12.f,Dt),-650.f*Dt,650.f*Dt));
    }
    const bool WasGrounded=Grounded;
    const bool WasSwimming=Swimming;
    const float Gravity=9.81f*FMath::Clamp(Game.Rules.Gravity,.22f,2.f);
    Grace=Grounded?.11f:FMath::Max(0.f,Grace-Dt);
    Landing=FMath::Max(0.f,Landing-Dt*3.f);
    Recovery=FMath::Max(0.f,Recovery-Dt);
    Crouch=FMath::FInterpTo(Crouch,Duck && Grounded?1.f:0.f,Dt,12.f);
    Tired=Stamina<=.01f || (Tired && Stamina<.26f);
    Sprint=Moving && Fast && !Walk && !Duck && !Tired && !Focus && Recovery<=0;
    const bool Effort=Sprint && (Grounded || Swimming) && Vel.SizeSquared2D()>1.;
    Stamina=FMath::Clamp(Stamina+Dt*(Effort?-.095f:Moving?.087f:.15f),0.f,1.f);
    const float Speed=Swimming?(Sprint?4.55f:2.7f):Duck?1.68f:Walk?2.14f:Sprint?8.15f:4.47f;
    const FVector Horizontal=FVector(Vel.X,Vel.Y,0);
    const float Grip=Swimming?8.8f:Grounded?(Moving?26.f:32.f):6.4f;
    const FVector Change=(Move*Speed-Horizontal).GetClampedToMaxSize(Grip*Dt);
    Vel+=Change;
    if (Jump>0 && Grace>0 && Recovery<=0 && !Swimming)
    {
        Vel.Z=(Duck?3.1:5.18)*FMath::Sqrt(Gravity/9.81f);
        Jump=Grace=0;
        Grounded=false;
    }
    Jump=FMath::Max(0.f,Jump-Dt);
    if (Grounded) Vel.Z=0;
    else if (!Swimming) Vel.Z=FMath::Max(-48.,Vel.Z-Gravity*Dt);
    const FVector Old=Pos;
    const double Fall=Vel.Z;
    Pos+=Vel*Dt;
    // Keep the leading edge clear on small curbs. A rise above boot height
    // blocks the capsule unless the player actually jumps over it.
    const double Reach=StepUp+FMath::Max(0.,Old.Z-Pos.Z);
    auto FloorAt=[&](const FVector& P)
    {
        // Keep the origin above water while wading so the next probe can
        // still see the surface after the boots sink past the shoreline.
        const double Raise=FMath::Max(Reach,Game.Rules.Water+.92-P.Z);
        return Game.Probe(P+Up*Raise,-Up,float(Raise+1.45));
    };
    FGround Floor=FloorAt(Pos);
    const bool Cliff=Floor.Hit && !SeaFloor(Floor) &&
        ((Floor.Normal.Z<.57 && (Vel|Floor.Normal)<0.) || Floor.Point.Z-Old.Z>StepUp);
    if (Grounded && (Cliff || (!Floor.Hit && Game.Island.Terrain(Pos.X,Pos.Y)>Old.Z+StepUp)))
    {
        Pos=Old;
        Vel=FVector::ZeroVector;
        Floor=FloorAt(Pos);
    }
    if (Game.Island.Resolve(Pos,Vel,Radius,Height-.55f*Crouch,true))
    {
        if (Grounded && Pos.Z-Old.Z>StepUp) {Pos=Old;Vel=FVector::ZeroVector;}
    }
    Avoid(Driver,Pos,Vel);
    Game.VisitTraffic([&](const FRacer& Other){Avoid(Other,Pos,Vel);});
    Floor=FloorAt(Pos);
    const bool Water=SeaFloor(Floor);
    const double Surface=Game.Rules.Water+(Water?Wave(Pos,Game.SimTime,Game.Rules.Wet):0.);
    const double Bed=Water?Game.Island.Terrain(Pos.X,Pos.Y):Floor.Point.Z;
    Swimming=Water && Bed<Game.Rules.Water-(WasSwimming?.59:.89) && Pos.Z<Surface+(WasSwimming?.92:.21);
    Grounded=false;
    if (Swimming)
    {
        Pos.Z=WasSwimming?FMath::Lerp(Pos.Z,Surface,double(Blend(10,Dt))):Surface;
        Vel.Z=0;
        Air=Grace=0;
        Support=Up;
        if (!WasSwimming && Fall<-1.2 && !Game.Headless)
            Game.BurstAt(Pos,Up,FColor(146,234,250),15,3.4f);
    }
    else if (Floor.Hit && Fall<=0 && Pos.Z<=Bed+(WasGrounded?.34:.025))
    {
        if (Air>.17f && Fall<-2.5)
        {
            Landing=FMath::Clamp(float(-Fall*.11),.18f,1.f);
            if (Fall<-10.) Recovery=.26f;
        }
        Pos.Z=Bed;
        Vel.Z=0;
        Support=Floor.Normal;
        Grounded=true;
        Air=0;
    }
    else Air+=Dt;
    if (Pos.ContainsNaN() || Vel.ContainsNaN() || Pos.Z<-65 || Pos.SizeSquared2D()>FMath::Square(18000.))
    {
        Clear();
        Game.Cut=true;
        return;
    }
    const float Pace=float(Vel.Size2D());
    Stride=FMath::FInterpTo(Stride,FMath::Clamp(Pace/3.8f,0.f,1.f),Dt,14.f);
    if (Grounded || Swimming)
    {
        const float Rate=Swimming?.55f+.147f*Pace:.78f+.172f*Pace;
        Phase=FMath::Fmod(Phase+UE_TWO_PI*Dt*Rate*(Swimming?1.f:FMath::Min(1.f,.63f*Pace)),UE_TWO_PI);
    }
    Idle+=Dt;
}

void FFoot::Camera(FSession& Game,float Dt)
{
    using namespace Walking;
    if (!Active) return;
    const FVector Up=FVector::UpVector;
    const FQuat Look=FRotator(Pitch,Heading,0).Quaternion();
    const bool Far=Game.Opt.Camera==3 || Game.Opt.Camera==4;
    const float Aim=Hands.Aim?Hands.Raised:0.f;
    const float Target=FMath::Lerp(Far?6.05f:Game.Opt.Camera==1?3.05f:4.1f,1.82f,Aim);
    const float Body=Swimming?.55f:1.39f-Crouch*.44f-Landing*.13f+.112f*Aim;
    const float Gain=Game.Cut?1.f:Blend(Swimming?7.f:14.f,Dt);
    const float HeightTarget=float(Pos.Z)+Body;
    ViewY=FMath::Lerp(ViewY,HeightTarget,Gain);
    Bob=FMath::Lerp(Bob,(Grounded?.016f:0.f)*Stride*FMath::Sin(2*Phase),Blend(25.f,Dt));
    const FVector Focus=FVector(Pos.X,Pos.Y,ViewY+Bob)+Look.GetRightVector()*(.38+.105*Aim);
    const FVector Ray=-Look.GetForwardVector();
    const FVector Goal=Focus+Ray*(Target+(Sprint?.47f:0.f));
    const FVector Clipped=Game.Island.ClipCamera(Focus,Goal,.21f);
    const float Allowed=float(FVector::Distance(Clipped,Focus));
    Distance=Game.Cut || Allowed<Distance?Allowed:FMath::Lerp(Distance,Allowed,Blend(8.f,Dt));
    Game.CamPos=Focus+Ray*Distance;
    auto Floor=Game.Probe(Game.CamPos+Up*1.4,-Up,2.6f);
    if (Floor.Hit) Game.CamPos.Z=FMath::Max(Game.CamPos.Z,Floor.Point.Z+.23);
    Game.CamRot=(Focus+Look.GetForwardVector()*2.8-Game.CamPos).ToOrientationQuat();
    Game.CamFollow=Look;
    const float Standard=FMath::Clamp(Game.Opt.FOV-5.f,62.f,98.f)+(Sprint?3.5f:0.f);
    const float Zoom=Hands.Slot==13?.37f:Hands.Slot/4==3?.57f:.78f;
    Game.CamFov=Standard*FMath::Lerp(1.f,Zoom,Aim);
    if (Game.Dome) Game.Dome->SetWorldLocation(Game.CamPos*100);
    Game.Cut=false;
}
}
