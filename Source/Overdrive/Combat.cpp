#include "Combat.h"
#include "CombatPrivate.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace OD
{
namespace Arsenal
{
const TCHAR* const FamiliesText[Families]={
    TEXT("SIDEARMS"),TEXT("RAPID"),TEXT("CLOSE"),TEXT("PRECISION"),
    TEXT("HEAVY"),TEXT("DEVICES"),TEXT("MOUNTED"),TEXT("SPECIAL")
};
const FColor Tints[Families]={
    FColor(255,223,123),FColor(255,135,50),FColor(255,75,38),FColor(54,225,255),
    FColor(255,91,65),FColor(229,255,62),FColor(70,255,182),FColor(199,105,255)
};

// Arcade tuning values. Damage is expressed in points against a 100-point shield.
// Inventory order also defines the sectors of the wheel and the direct keys.
const FWeapon Rack[Count]={
    {TEXT("PIP"),TEXT("Pistol"),EStyle::Shot,14,140,.21f,1.08f,12,.81f,118},
    {TEXT("OXIDE"),TEXT("Heavy pistol"),EStyle::Shot,8,72,.39f,1.36f,23,.55f,162},
    {TEXT("SIX O'CLOCK"),TEXT("Revolver"),EStyle::Shot,6,60,.56f,1.61f,34,.39f,185},
    {TEXT("TWINS"),TEXT("Paired pistols"),EStyle::Shot,24,144,.15f,1.53f,9,1.35f,97},
    {TEXT("FLICKER"),TEXT("Submachine gun"),EStyle::Shot,36,252,.072f,1.47f,6,1.73f,113},
    {TEXT("CATWALK"),TEXT("Carbine"),EStyle::Shot,25,200,.128f,1.36f,10,.53f,235},
    {TEXT("SERRATE"),TEXT("Assault rifle"),EStyle::Shot,30,210,.104f,1.63f,9,.78f,176},
    {TEXT("TURNPIKE"),TEXT("Light machine gun"),EStyle::Shot,80,320,.092f,2.54f,8,1.2f,201},
    {TEXT("BROADWAY"),TEXT("Shotgun"),EStyle::Fan,8,48,.71f,1.53f,7,4.8f,65,0,0,8},
    {TEXT("CROSSFIRE"),TEXT("Automatic shotgun"),EStyle::Fan,12,60,.31f,1.81f,5,3.1f,53,0,0,6},
    {TEXT("BUMPER"),TEXT("Melee  /  front ram"),EStyle::Ram,0,0,.78f,0,32,0,6},
    {TEXT("MERRY GO"),TEXT("Melee  /  side sweep"),EStyle::Hammer,0,0,1.46f,0,28,0,7},
    {TEXT("LOOKOUT"),TEXT("Marksman rifle"),EStyle::Shot,10,60,.51f,1.42f,29,.21f,330},
    {TEXT("ECLIPSE SNIPER"),TEXT("Precision rifle   /   Hold aim to scope"),EStyle::Shot,4,24,1.18f,2.03f,67,.04f,525},
    {TEXT("BLUE SHIFT"),TEXT("Piercing rail beam"),EStyle::Rail,3,18,1.45f,2.61f,73,0,418},
    {TEXT("PRISM"),TEXT("Three-way beam"),EStyle::Rail,5,35,.96f,2.12f,31,2.7f,220,0,0,3},
    {TEXT("LUNAR"),TEXT("Grenade launcher"),EStyle::Grenade,5,25,.65f,2.04f,46,.86f,140,48,9},
    {TEXT("SIGNAL RPG"),TEXT("Rocket launcher"),EStyle::Rocket,2,18,.91f,1.98f,61,.45f,311,108,12},
    {TEXT("WAYFINDER"),TEXT("Homing launcher"),EStyle::Homing,2,14,1.36f,2.35f,55,.35f,342,93,10},
    {TEXT("BREAKWATER"),TEXT("Turret cannon"),EStyle::Cannon,5,35,1.02f,2.56f,68,.23f,368,184,8},
    {TEXT("FIREFLY"),TEXT("Throwable spark bomb"),EStyle::Grenade,4,24,.78f,1.42f,51,1,71,25,10},
    {TEXT("CLING"),TEXT("Sticky charge  /  H detonates"),EStyle::Sticky,4,20,.65f,1.81f,69,.4f,89,38,12},
    {TEXT("TRIPWIRE MINE"),TEXT("Rear proximity mine"),EStyle::Mine,3,18,1.22f,2.16f,61,0,0,0,9},
    {TEXT("ROADBLOCK"),TEXT("Deployable barrier"),EStyle::Barricade,2,12,2.16f,2.7f,36,0,0,0,4},
    {TEXT("TWIN FIN"),TEXT("Mounted machine guns"),EStyle::Shot,60,420,.095f,1.79f,7,.97f,201},
    {TEXT("CAROUSEL"),TEXT("Rotary minigun"),EStyle::Spin,130,520,.046f,2.82f,5,1.76f,167},
    {TEXT("SWALLOW"),TEXT("Guided missiles"),EStyle::Homing,6,30,.55f,2.76f,39,.32f,277,124,8},
    {TEXT("SUNDROP"),TEXT("Gravity bombs"),EStyle::Bomb,5,30,.64f,2.39f,64,0,0,0,13},
    {TEXT("BLACKOUT"),TEXT("EMP pulse"),EStyle::Pulse,2,10,2.81f,2.33f,11,0,32,0,32},
    {TEXT("HAZE"),TEXT("Smoke screen"),EStyle::Smoke,3,18,1.88f,1.91f,0,0,0,0,8},
    {TEXT("PARTY POP"),TEXT("Confetti cannon"),EStyle::Confetti,10,70,.36f,1.03f,14,2.1f,92,54,6},
    {TEXT("SQUISH"),TEXT("Sticky paint  /  slows rivals"),EStyle::Paint,14,84,.23f,1.54f,9,1.12f,116,77,4}
};

void FDriver::Start(const FRacer& R)
{
    Slot=R.V.Ability==TEXT("tank")?19:R.V.Kind==EKind::Jet?26:R.V.Kind==EKind::Bike?4:24;
    Direction=R.S.Rot.GetForwardVector();
    LastPenalty=R.Penalty;
    for (int32 I=0;I<Count;++I) Ammo[I]={Rack[I].Capacity,Rack[I].Reserve};
}
void FDriver::Equip(int32 Id)
{
    if (Id==Slot || Id<0 || Id>=Count) return;
    Slot=Id;
    Reload=Spin=0;
    FireWait=FMath::Max(FireWait,.12f);
}
}

void FCombatState::Ensure(const FSession& Game)
{
    const int32 Old=Drivers.Num();
    Drivers.SetNum(Game.Racers.Num());
    for (int32 I=Old;I<Game.Racers.Num();++I)
    {
        Drivers[I].Start(Game.Racers[I]);
        Drivers[I].Rest=1.6f+Random.FRandRange(0.f,2.f);
    }
    for (int32 I=0;I<Drivers.Num();++I)
    {
        auto& D=Drivers[I];
        const bool Portable=Game.Racers[I].Foot.Active;
        const bool Changed=D.Carrying!=Portable;
        if (Changed)
        {
            (Portable?D.RoadSlot:D.HandSlot)=D.Slot;
            D.Equip(Portable?D.HandSlot:D.RoadSlot);
            D.Carrying=Portable;
            D.Kick=D.Spin=0;
            D.Trigger=false;
            if (!I) Input=Arsenal::FCommands();
        }
        if (!I && (I>=Old || Changed))
        {
            Focus=Drivers[I].Slot/Arsenal::Variants;
            Selection[Focus]=Drivers[I].Slot%Arsenal::Variants;
        }
    }
}

bool FCombat::Showing() const
{
    return State && (bAim || bWheel || State->Readout>0 || State->Gallery>0 || State->Report>0);
}

void FCombat::Read(FSession& Game)
{
    if (Game.Racers.IsEmpty() || Game.Screen!=EScreen::Drive || !Game.PC) return;
    if (!State) State=MakeShared<FCombatState>();
    auto& S=*State;
    S.Ensure(Game);
    const auto& D=S.Drivers[Game.ControlSeat()];
    const bool Foot=D.Carrying;
    const bool Swimming=Foot && Game.Me().Foot.Swimming;
    auto Held=[&](FKey Key){return Game.PC->IsInputKeyDown(Game.Bound(Key));};
    auto Tap=[&](FKey Key){return Game.PC->WasInputKeyJustPressed(Game.Bound(Key));};
    auto Axis=[&](FKey Key){return Game.PC->GetInputAnalogKeyState(Key);};
    const bool PadFire=!Held(EKeys::Gamepad_Special_Left);
    const bool Wheel=Held(EKeys::LeftAlt) || (PadFire&&Held(EKeys::Gamepad_DPad_Up));
    const int32 Scroll=int32(Tap(EKeys::MouseScrollUp))-int32(Tap(EKeys::MouseScrollDown));
    if (Wheel && !bWheel)
    {
        S.Stick=FVector2D::ZeroVector;
        S.Focus=D.Slot/Arsenal::Variants;
        S.Selection[S.Focus]=D.Slot%Arsenal::Variants;
        S.Controller=Held(EKeys::Gamepad_DPad_Up);
    }
    if (Wheel)
    {
        float X=0,Y=0;
        Game.PC->GetInputMouseDelta(X,Y);
        const FVector2D Pad(Axis(EKeys::Gamepad_RightX),-Axis(EKeys::Gamepad_RightY));
        if (Pad.SizeSquared()>.105) S.Stick=Pad*144.;
        else S.Stick+=FVector2D(X,-Y)*1.3;
        if (S.Stick.SizeSquared()>144.*144.) S.Stick=S.Stick.GetSafeNormal()*144.;
        const int32 Before=S.Focus;
        if (S.Stick.SizeSquared()>20.*20.)
        {
            const double Sector=FMath::Atan2(S.Stick.X,-S.Stick.Y)*Arsenal::Families/UE_DOUBLE_TWO_PI;
            S.Focus=(FMath::RoundToInt(Sector)+Arsenal::Families)%Arsenal::Families;
        }
        const int32 Change=Scroll+int32(Tap(EKeys::Gamepad_RightShoulder))-int32(Tap(EKeys::Gamepad_LeftShoulder));
        auto& Variant=S.Selection[S.Focus];
        Variant=(Variant+Change+Arsenal::Variants)%Arsenal::Variants;
        if (Change || Before!=S.Focus) S.Sound(Game,Arsenal::ECue::Click,Arsenal::Centre(Game.Me()),.46f);
    }
    else if (bWheel) S.Input.Select=S.Focus*Arsenal::Variants+S.Selection[S.Focus];
    else
    {
        if (Scroll) S.Input.Select=(D.Slot+Scroll+Arsenal::Count)%Arsenal::Count;
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight};
        for (int32 I=0;I<Arsenal::Families;++I)
        {
            if (!Tap(Keys[I])) continue;
            const int32 Variant=D.Slot/Arsenal::Variants==I?(D.Slot+1)%Arsenal::Variants:S.Selection[I];
            S.Input.Select=I*Arsenal::Variants+Variant;
        }
        if(Tap(EKeys::K))S.Input.Select=D.Slot==13?17:D.Slot==17?22:13;
        S.Input.Load|=Tap(EKeys::U) || (PadFire&&Tap(EKeys::Gamepad_DPad_Down));
        S.Input.Defense|=Tap(EKeys::Z) || (PadFire&&Tap(EKeys::Gamepad_DPad_Right));
        S.Input.Detonate|=Tap(EKeys::H) || (PadFire&&D.Slot==21 && Tap(EKeys::Gamepad_DPad_Down));
        const bool Range=Foot && Tap(EKeys::Gamepad_RightShoulder) && Game.GallerySlot()<0;
        S.Input.Practice|=(Tap(EKeys::Y) || Range) && !Game.Race && !Game.Online && !Swimming;
    }
    const bool Ready=!Wheel && !Swimming;
    bAim=Ready && ((!Foot && D.Slot==13 && Held(EKeys::Gamepad_RightShoulder)) || Held(EKeys::RightMouseButton) || (Foot && Axis(EKeys::Gamepad_LeftTriggerAxis)>.19f));
    bWheel=Wheel;
    S.Input.Fire=Ready && (Held(EKeys::LeftMouseButton) || (PadFire&&Held(EKeys::Gamepad_DPad_Left)) ||
        (Foot && Axis(EKeys::Gamepad_RightTriggerAxis)>.19f));
    S.Input.Press|=Ready && (Tap(EKeys::LeftMouseButton) || (PadFire&&Tap(EKeys::Gamepad_DPad_Left)) ||
        (Foot && Tap(EKeys::Gamepad_RightTrigger)));
#if !UE_BUILD_SHIPPING
    if(Game.Bench&&Game.Test==TEXT("scope")){S.Input.Select=13;bAim=true;}
    if (Game.Bench && Game.Test==TEXT("wheel")) { bWheel=true; S.Focus=4; S.Selection[4]=2; }
    if (Game.Bench && Game.Test==TEXT("arsenal"))
    {
        S.Input.Select=(24+int32(Game.Total/2))%Arsenal::Count;
        S.Input.Fire=true;
        if (Game.Total<.25f && !Game.Race && S.Discs.IsEmpty()) S.Input.Practice=true;
    }
    if (Game.Bench && Game.Test==TEXT("footarmed") && Foot)
    {
        bAim=true;
        S.Input.Select=7;
        S.Input.Practice=Game.Total>.25f && Game.Total<.5f && S.Discs.IsEmpty();
        S.Input.Fire=Game.Total>.52f && Game.Total<6.62f;
    }
#endif
    bSniper=D.Slot==13;
    if(bAim||S.Input.Select>=0||S.Input.Fire||S.Input.Defense||S.Input.Load||S.Input.Detonate)
        S.Readout=3.3f;
    S.Wheel=bWheel;
    S.Aim=bAim;
    if (Game.Online && !Game.Hosting)
    {
        auto& Next=S.Outgoing;
        if (S.Input.Select>=0)
        {
            Next.Slot=uint8(S.Input.Select);
            ++Next.Equip;
            S.Drivers[0].Equip(Next.Slot);
            S.Selection[Next.Slot/Arsenal::Variants]=Next.Slot%Arsenal::Variants;
        }
        Next.Fire+=uint8(S.Input.Press);
        Next.Reload+=uint8(S.Input.Load);
        Next.Flares+=uint8(S.Input.Defense);
        Next.Detonate+=uint8(S.Input.Detonate);
        Next.Buttons=(S.Input.Fire?1:0)|(S.Aim?2:0);
        S.Input=Arsenal::FCommands();
    }
}

void FCombat::Step(FSession& Game,float Dt)
{
    if (State && Game.Screen!=EScreen::Drive)
    {
        State->Input=Arsenal::FCommands();
        State->Outgoing.Buttons=0;
        bAim=bWheel=State->Aim=State->Wheel=false;
    }
    if (Game.Racers.IsEmpty() || Game.Finished || Game.Count>0 || Dt<=0) return;
    if (!State) State=MakeShared<FCombatState>();
    State->Ensure(Game);
    if (Game.Online && !Game.Hosting)
    {
        Arsenal::Preview(*State,Game,Dt);
        return;
    }
#if !UE_BUILD_SHIPPING
    if (Game.Online && Game.Test==TEXT("pairarmed"))
    {
        State->Input.Select=Game.Race?24:13;
        State->Input.Fire=Game.Screen==EScreen::Drive && (Game.Race?(Game.Elapsed>.28f && Game.Elapsed<1.5f):Game.Total>2.4f);
    }
#endif
    Arsenal::Tick(*State,Game,Dt);
#if !UE_BUILD_SHIPPING
    if (Game.Bench && Game.Test==TEXT("footarmed") && Game.Total>6.65f && !State->PairReported)
    {
        const auto& D=State->Drivers[0];
        UE_LOG(LogTemp,Display,TEXT("OD_FOOT_ARMS carrying=%d slot=%d shots=%d ammo=%d gallery=%d parked=%.3f"),
            int32(D.Carrying),D.Slot,D.Shots,D.Ammo[D.Slot].Loaded,State->Cleared,Game.Me().S.Vel.Size());
        State->PairReported=true;
    }
    if (Game.Online && Game.Test==TEXT("pairarmed") && !State->PairReported)
        for (int32 I=1;I<State->Drivers.Num();++I)
        {
            const auto& D=State->Drivers[I];
            if (Game.Racers[I].NetSlot<0 || !D.Shots) continue;
            UE_LOG(LogTemp,Display,TEXT("OD_COMBAT_PAIR role=host from=%d slot=%d shots=%d ammo=%d"),
                I,D.Slot,D.Shots,D.Ammo[D.Slot].Loaded);
            State->PairReported=true;
            break;
        }
#endif
    const bool Firing=State->Input.Fire;
    State->Input=Arsenal::FCommands();
    State->Input.Fire=Firing;
}

void FCombat::Render(FSession& Game,float Dt)
{
    if (!State || Game.Headless || !Game.Scene || !Game.Driver) return;
    Arsenal::Illustrate(*State,Game,Dt);
}

void FCombat::ForgetDriver(int32 Leaving)
{
    if (!State || !State->Drivers.IsValidIndex(Leaving)) return;
    // Free drive compacts the host roster on departure. Keep ammo and all
    // existing homing/attached projectiles paired with the original drivers.
    State->Drivers.RemoveAt(Leaving);
    const auto Remap=[Leaving](int32 Id){return Id==Leaving?-1:Id>Leaving?Id-1:Id;};
    for (auto& D:State->Drivers) D.Locked=Remap(D.Locked);
    State->Shots.RemoveAll([Leaving](const auto& S){return S.Driver==Leaving || S.Attached==Leaving;});
    for (auto& S:State->Shots)
    {
        S.Driver=Remap(S.Driver);
        S.Seeker=Remap(S.Seeker);
        S.Attached=Remap(S.Attached);
    }
    State->Fresh.Reset();
    State->Repeat.Reset();
}

void FCombat::Clear(FSession& Game)
{
    if (State) Arsenal::Silence(*State);
    for (FRacer& R:Game.Racers)
    {
        R.S.TurretYaw=0;
        R.Foot.Hands=FCarried();
    }
    State.Reset();
    bWheel=bAim=bSniper=false;
}
}
