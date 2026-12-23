#include "DriveTricks.h"
#include "UObject/WeakObjectPtr.h"
#include "DashShared.h"

namespace OD
{
static FString Maneuver(const FTricks& T)
{
    FString Name;
    auto Add=[&](int32 Number,const TCHAR* Label)
    {
        if (!Number) return;
        if (!Name.IsEmpty()) Name+=TEXT("  +  ");
        if (Number>1) Name+=FString::Printf(TEXT("%dx "),Number);
        Name+=Label;
    };
    Add(T.ManualSeconds>0,TEXT("MANUAL"));
    Add(T.Bowl,TEXT("BOWL RETURN"));
    Add(T.Bunny,TEXT("BUNNY HOP"));
    Add(T.Rolls,TEXT("BARREL ROLL"));
    Add(T.Backflips,TEXT("BACKFLIP"));
    Add(T.Frontflips,TEXT("FRONT FLIP"));
    Add(T.Spins,TEXT("FLAT SPIN"));
    if (!Name.IsEmpty()) return Name;
    if (!T.Active) return TEXT("AIR TIME");
    const float R=FMath::Abs(T.Roll), P=FMath::Abs(T.Pitch), Y=FMath::Abs(T.Yaw);
    if (FMath::Max3(R,P,Y)<35) return TEXT("AIR CONTROL");
    if (R>=P && R>=Y) return TEXT("BARREL ROLL");
    if (P>=Y) return T.Pitch>0?TEXT("BACKFLIP"):TEXT("FRONT FLIP");
    return TEXT("FLAT SPIN");
}

static FString TrickKey(const FSession& Game,FKey Key,FKey Button)
{
    const FKey K=Game.Bound(Game.OnPad?Button:Key);
    if (K==EKeys::Gamepad_FaceButton_Bottom) return TEXT("A");
    if (K==EKeys::Gamepad_FaceButton_Left) return TEXT("X");
    if (K==EKeys::Gamepad_FaceButton_Right) return TEXT("B");
    if (K==EKeys::Gamepad_FaceButton_Top) return TEXT("Y");
    if (K==EKeys::LeftShift) return TEXT("SHIFT");
    if (K==EKeys::SpaceBar) return TEXT("SPACE");
    return K.GetDisplayName(true).ToString().ToUpper();
}

static bool PedalGuide(Dash::FPage& D,const FSession& Game,const FState& S,float X,float Y,float W,bool Result)
{
    using namespace Dash;
    if (!S.Grounded || S.CrashTime>0 || S.InWater) return false;
    const bool Bowl=Game.Race && Game.Route.Tag==TEXT("bowl");
    const bool Wall=S.BowlWall>.05f && S.Vel.Z>.4;
    const bool Hop=S.HopCharge>0;
    const bool Manual=S.ManualTime>.05f;
    if (!Wall && !Hop && !Manual && (Result || S.JumpRange>0)) return false;
    const bool Cycle=Game.Race && Game.Route.Tag==TEXT("cycle");
    const bool Beat=(S.PedalTime<.97f && S.Speed>2) ||
        (Cycle && (Game.Elapsed<7.f || Game.Route.Mode==EMode::Drag));
    if (!Wall && !Hop && !Manual && !Beat && !Bowl && S.Speed>2 && Game.Route.Tag!=TEXT("pedals")) return false;
    const FString Jump=TrickKey(Game,EKeys::F,EKeys::Gamepad_FaceButton_Right);
    const FString Sprint=TrickKey(Game,EKeys::LeftShift,EKeys::Gamepad_FaceButton_Left);
    const FString Lift=Game.OnPad?(Game.InvertPitch?TEXT("LS UP"):TEXT("LS DOWN")):
        Game.Bound(EKeys::Down).GetDisplayName(true).ToString().ToUpper();
    const FString Gas=Game.OnPad?TEXT("RT"):Game.Bound(EKeys::W).GetDisplayName(true).ToString().ToUpper();
    FString Title, Value, Hint;
    float Gauge=-1;
    bool Timing=false;
    if (Hop)
    {
        Title=Manual?TEXT("MANUAL + HOP"):TEXT("BUNNY HOP");
        Gauge=S.HopCharge;
        Value=FString::Printf(TEXT("%.0f%%"),Gauge*100);
        Hint=TEXT("Release ")+Jump+TEXT(" to jump");
    }
    else if (Manual)
    {
        Title=TEXT("MANUAL");
        Value=FString::Printf(TEXT("%.2f s"),S.ManualTime);
        Gauge=S.ManualTime/.75f;
        Hint=Gauge<1?TEXT("Balance for 0.75 s over 4 m"):
            TEXT("Release ")+Lift+TEXT(" to bank or link a hop");
    }
    else if ((Wall || Bowl) && Game.Opt.Assist>0)
    {
        Title=TEXT("BOWL RETURN");
        Gauge=S.BowlWall;
        Value=Wall?TEXT("CARVE"):TEXT("APPROACH");
        Hint=Wall?TEXT("Coast now. Release ")+Gas+TEXT(" and ")+Sprint:
            TEXT("Build speed, then coast up the wall");
    }
    else if (Beat)
    {
        Title=TEXT("SPRINT");
        Timing=true;
        Gauge=S.PedalTime;
        const bool Rest=S.Boost<.085f && !S.Boosting;
        Value=Rest?TEXT("RECOVER"):Gauge>=.32f && Gauge<=.75f?TEXT("TAP ")+Sprint:
            Gauge>.75f?TEXT("READY"):TEXT("WAIT");
        Hint=Rest?TEXT("Ease off sprint to recover"):
            Gauge>.75f?TEXT("Tap ")+Sprint+TEXT(" twice a second"):
            TEXT("Tap ")+Sprint+TEXT(" in the green zone");
    }
    else
    {
        Title=TEXT("BIKE TRICKS");
        Hint=TEXT("Coast + ")+Lift+TEXT(" for a manual");
        Value=TEXT("Hold ")+Jump+TEXT(", then release to hop");
    }
    const float H=Gauge<0?89.f:Timing?104.f:80.f;
    const FLinearColor Accent=Timing || Gauge<1?Mint:Lemon;
    D.Box(X,Y,W,H,Panel);
    D.Box(X,Y,5,H,Accent);
    D.Text(Title,X+19,Y+8,22,White,0,W-135);
    if (Gauge<0)
    {
        D.Text(Value,X+19,Y+35,17,Mint,0,W-36);
    }
    else
    {
        D.Text(Value,X+W-16,Y+10,19,Accent,1,107);
        if (Timing)
        {
            D.Box(X+19,Y+38,W-36,5,Dim(White,.19f));
            D.Box(X+19+(W-36)*.32f,Y+38,(W-36)*.43f,5,Mint);
            if (Gauge<1) D.Box(X+17+(W-36)*Gauge,Y+35,4,11,Lemon);
            D.Text(TEXT("ENERGY"),X+19,Y+53,15,Ash);
            D.Bar(X+94,Y+59,W-111,5,S.Boost,S.Boost<.12f?Hot:Lemon);
        }
        else D.Bar(X+19,Y+38,W-36,5,Gauge,Accent);
    }
    D.Text(Hint,X+19,Y+H-28,17,Ash,0,W-36);
    return true;
}

void DrawTricks(FSession& Game,AODHUD& HUD,UCanvas* Canvas)
{
    using namespace Dash;
    if (!Canvas || Game.Screen!=EScreen::Drive || Game.Racers.IsEmpty() || Game.Count>0 ||
        (Game.Combat && Game.Combat->WheelOpen())) return;
    const auto& R=Game.Me();
    const auto& T=R.Tricks;
    const bool Bike=T.BikeMode && R.V.Pedals();
    const bool Live=T.Active && T.AirTime>.15f;
    const bool Ramp=R.S.Grounded && R.S.JumpRange>0 && R.S.Speed>10.f;
    const bool Result=!T.Active && T.Notice>0 && T.Landing!=0;
    if (!Live && !Result && !Ramp && !Bike) return;
    FPage D(HUD,Canvas);
    const float W=Bike?331.f:309.f, X=D.W-W-45, Y=Bike?192.f:Game.Race?184.f:39.f;
    if (Bike && !Live && PedalGuide(D,Game,R.S,X,Y,W,Result)) return;
    if (!Live && !Result && !Ramp) return;
    const bool Detail=Game.Opt.Telemetry && (Live || Result);
    const float H=(Live?121.f:Result?108.f:66.f)+(Detail?34.f:0.f);
    const FLinearColor Accent=Result?(T.Landing<0?Hot:T.Landing>=3?Lemon:Mint):Mint;
    D.Box(X,Y,W,H,Panel);
    D.Box(X,Y,5,H,Accent);
    if (!Result)
    {
        const FString Hand=TrickKey(Game,EKeys::SpaceBar,EKeys::Gamepad_FaceButton_Bottom);
        D.Text(Hand+(Game.OnPad?TEXT(" + LEFT STICK   /   LB or RB"):TEXT(" + ARROWS   /   A or D")),X+19,Y+H-26,15,Ash,0,W-36);
    }
    if (Live || Result)
    {
        D.Text(Maneuver(T),X+19,Y+9,22,White,0,W-123);
        const float Duration=T.AirTime>0?T.AirTime:T.ManualSeconds;
        D.Text(FString::Printf(TEXT("%.2f s"),Duration),X+W-16,Y+11,19,Accent,1,81);
        if (Live)
        {
            const float Angles[]={T.Roll,T.Pitch,T.Yaw};
            const TCHAR* Labels[]={TEXT("ROLL"),TEXT("FLIP"),TEXT("SPIN")};
            for (int32 I=0;I<3;++I)
            {
                const float At=X+19+I*((W-27)/3);
                const float Angle=FMath::Abs(Angles[I]);
                D.Text(Labels[I],At,Y+38,14,Ash);
                D.Text(FString::Printf(TEXT("%.0f°"),Angle),At,Y+53,23,White,0,83);
                D.Bar(At,Y+83,(W-57)/3,4,FMath::Fmod(Angle,360.f)/360.f,Angle>332?Lemon:Mint);
            }
        }
        else
        {
            const TCHAR* Rating=T.Landing<0?TEXT("BAIL"):T.Landing==3?TEXT("PERFECT"):
                T.Landing==2?TEXT("CLEAN"):TEXT("LANDED");
            D.Text(Rating,X+19,Y+41,26,Accent);
            if (T.Last>0) D.Text(TEXT("+")+Num(T.Last),X+W-16,Y+35,37,Lemon,1,122);
            D.Text(FString::Printf(TEXT("TOTAL  %d      BEST  %d      CHAIN  %d"),T.Score,T.Best,T.Chain),
                X+19,Y+78,15,Ash,0,W-34);
            D.Bar(X+5,Y+H-3,W-5,3,T.Notice/(T.Landing<0?1.35f:2.9f),Accent);
        }
        if (Detail)
        {
            const FString Info=Live?
                FString::Printf(TEXT("%.0f m     TOTAL  %d     TURNS  %d"),T.Distance,T.Score,T.Completed):
                FString::Printf(TEXT("%.0f m     TILT %.0f°     SLIP %.0f°     HIT %.1f"),T.Distance,T.Tilt,T.Slip,T.Impact);
            D.Text(Info,X+19,Y+(Live?96:103),16,Mint,0,W-35);
        }
    }
    else D.Text(TEXT("AIR TRICKS"),X+19,Y+8,24,White);
}
}
