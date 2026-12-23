#include "CombatPrivate.h"

namespace OD
{
void FCombatState::Trail(FVector A,FVector B,FColor Color,float Width,float Life,bool Ring)
{
    if (Trails.Num()<256) Trails.Add({A,B,Color,Life,Life,Width,Ring});
}

namespace Arsenal
{
static float Unit(float A) { return FMath::Clamp(A,0.f,1.f); }
static void Cool(float& A,float Dt) { A=FMath::Max(0.f,A-Dt); }
static bool Human(const FSession& Game,int32 I)
{
    return I==Game.ControlSeat() || (Game.Online && Game.Racers[I].NetSlot>=0);
}
static bool Friendly(const FSession& Game,int32 A,int32 B)
{
    return A==B || (Game.Relay.Active&&(!Game.Relay.Racing(B)||Game.Racers[A].Team==Game.Racers[B].Team)) || (Game.Race && Game.Route.Mode==EMode::Teams &&
        (Game.Online?Game.Racers[A].Team==Game.Racers[B].Team:(A&1)==(B&1)));
}
static uint16 NextId(FCombatState& S)
{
    if (++S.Serial==0) ++S.Serial;
    return S.Serial;
}
static FCombatEffect* Relay(FCombatState& S,const FSession& Game,EEffect Kind,FVector P)
{
    if (!Game.Online || !Game.Hosting || S.Fresh.Num()>=78) return nullptr;
    auto& E=S.Fresh.AddDefaulted_GetRef();
    E.Id=NextId(S);
    E.Kind=uint8(Kind);
    E.X=float(P.X); E.Y=float(P.Y); E.Z=float(P.Z);
    return &E;
}
static bool Available(const FRacer& R) { return !R.Done && !R.Out && R.Grace<=0; }
static FVector Up(const FRacer& R) { return R.Foot.Active?FVector::UpVector:R.S.Rot.GetUpVector(); }
static FVector Nose(const FRacer& R)
{
    return R.Foot.Active?FRotator(0,R.Foot.Heading,0).Vector():R.S.Rot.GetForwardVector();
}
static FVector& Motion(FRacer& R) { return R.Foot.Active?R.Foot.Vel:R.S.Vel; }
static const FVector& Motion(const FRacer& R) { return R.Foot.Active?R.Foot.Vel:R.S.Vel; }
static float BodyHeight(const FRacer& R)
{
    return FMath::Clamp(R.V.Height*.49f,.47f,R.V.Sea()?1.4f:3.7f);
}
FVector Centre(const FRacer& R)
{
    if (R.Foot.Active) return R.Foot.Pos+Up(R)*(R.Foot.Swimming?.16:1.32-.36*R.Foot.Crouch);
    return R.S.Pos+Up(R)*BodyHeight(R);
}
FVector Mount(const FRacer& R,const FDriver& D,int32 Side)
{
    if (R.Foot.Active)
        return Carry(R.Foot,D.Slot,FHandFrame::Twin(D.Slot)?Side:1,D.Direction,true).Grip;
    const auto& V=R.V;
    const double W=V.Width,H=V.Height,L=V.Length;
    FVector P(L*.31,W*.29*Side,H*.78);
    if (V.Ability==TEXT("tank")) P=FVector(-.283,0,2*V.WheelRadius+1.481);
    else if (V.Kind==EKind::Heli) P=FVector(L*.174,W*.795*Side,H*.411-.497);
    else if (V.Air()) P=FVector(-L*.03,W*.31*Side,H*.395-.16);
    else if (V.Sea()) P=FVector(L*.255,W*.28*Side,FMath::Clamp(H*.72,1.,1.94));
    else if (V.Kind==EKind::Bike) P=FVector(L*.29,(W*.42+.11)*Side,H*.63);
    else if (D.Slot/Variants==4) P=FVector(.08*L,0,H+.14);
    return R.S.Pos+R.S.Rot.RotateVector(P);
}
FVector Muzzle(const FRacer& R,const FDriver& D)
{
    if (R.Foot.Active)
    {
        const int Side=FHandFrame::Twin(D.Slot) && !(D.Shots%2)?-1:1;
        const FHandFrame H=Carry(R.Foot,D.Slot,Side,D.Direction,true);
        return H.Local(H.Length,0,.072);
    }
    const bool Pair=D.Slot==3 || D.Slot/Variants==6 || R.V.Air();
    const FVector Origin=Mount(R,D,Pair && D.Shots%2?1:-1);
    if (R.V.Ability==TEXT("tank"))
        return Origin+R.S.Rot.RotateVector(FRotator(0,R.S.TurretYaw,0).Vector())*4.563;
    const float Barrel=R.V.Kind==EKind::Bike?.43f:R.V.Air()?1.07f:D.Slot/Variants==4?1.33f:.82f;
    return Origin+D.Direction*Barrel;
}

void Spark(FCombatState& S,FSession& Game,FVector At,FColor Tint,float Radius,bool Strong)
{
    if (auto* E=Relay(S,Game,Strong?EEffect::Blast:EEffect::Impact,At))
    {
        E->A=Tint.R; E->B=Tint.G; E->C=Tint.B;
        E->Value=uint8(FMath::Clamp(FMath::RoundToInt(Radius*8),1,255));
    }
    if (Game.Headless) return;
    const float Size=FMath::Clamp(Radius,.32f,18.f);
    const FVector Normal=FVector::UpVector;
    S.Trail(At,Normal,Tint,Size,Strong?.38f:.14f,true);
    if (Strong) S.Trail(At+Normal*.24,Normal,FColor(255,238,141),Size*.72f,.22f,true);
    Game.BurstAt(At,Normal*(Strong?2.f:.2f),Tint,Strong?31:6,Strong?17.f:4.5f);
    S.Sound(Game,Strong?ECue::Blast:ECue::Impact,At,Strong?1.f:.48f);
}
static void Hit(FCombatState& S,FSession& Game,int32 Who,int32 Driver,const FWeapon& W,
                FVector Push,float Amount)
{
    if (!S.Drivers.IsValidIndex(Who) || Friendly(Game,Who,Driver) || Amount<=0) return;
    auto& R=Game.Racers[Who];
    auto& D=S.Drivers[Who];
    if (!Available(R) || D.Overload>0) return;
    const float Scale=Amount*(D.Cover>0?.18f:1.f)*(Human(Game,Driver)?1.f:.69f);
    const float Power=W.Power*Scale;
    const float Weight=FMath::Clamp(FMath::Sqrt(1550.f/R.V.Mass),.42f,1.39f);
    const bool Ram=W.Style==EStyle::Ram || W.Style==EStyle::Hammer;
    const float Kick=FMath::Min(10.f,Power*.076f+(Ram?6.5f:0.f))*Weight;
    const FVector Dir=Push.GetSafeNormal();
    const FVector Force=Dir-Up(R)*(Dir|Up(R))*.72;
    Motion(R)+=Force*Kick;
    if (!R.Foot.Active)
        R.S.Omega+=Up(R)*(Dir|R.S.Rot.GetRightVector())*FMath::Min(.55f,Kick*.083f);
    if (W.Style==EStyle::Barricade) Motion(R)*=1.-.48*Scale;
    if (W.Style==EStyle::Paint) Motion(R)*=1.-.081*Scale;
    if (W.Style==EStyle::Pulse && D.Cover<=0)
    {
        D.Jam=1.9f;
        if (!R.Foot.Active) R.S.Boost=FMath::Max(0.f,R.S.Boost-.39f);
    }
    D.Shield=FMath::Max(0.f,D.Shield-Power);
    D.Delay=3.7f;
    if (Game.Opt.Damage && !R.Foot.Active)
    {
        const FVector Side=R.S.Rot.UnrotateVector(-Dir);
        const FVector Point(Side.X*R.V.Length*.5,Side.Y*R.V.Width*.5,R.V.Height*(.44+.33*Side.Z));
        const float Before=R.S.Damage;
        R.S.Impact(R.V,Point,Power*.0016f);
        if (!Game.Headless) R.Art.Impact(Point,R.S.Damage-Before);
    }
    auto& Attacker=S.Drivers[Driver];
    ++Attacker.Hits;
    if (Driver==Game.ControlSeat()) S.Confirmation=.17f;
    if (Who==Game.ControlSeat())
    {
        S.Hurt=.24f;
        Game.Shake=FMath::Max(Game.Shake,FMath::Min(.57f,.042f+Kick*.092f));
    }
    if (D.Shield<=0)
    {
        ++Attacker.Breaks;
        D.Overload=1.52f;
        D.Trigger=false;
        Motion(R)*=.61;
        Spark(S,Game,Centre(R),FColor(62,205,255),6.5f,true);
        if (!Game.Headless && Driver==Game.ControlSeat()) Game.Notify(TEXT("SHIELD BREAK   /   ")+R.Name,1.3f);
    }
}

static void Pop(FCombatState& S,FSession& Game,int32 Index)
{
    if (S.Gallery<=0 || !S.Discs.IsValidIndex(Index) || S.Discs[Index].Cleared) return;
    FDisc& Disc=S.Discs[Index];
    Disc.Cleared=true;
    ++S.Cleared;
    S.Confirmation=.23f;
    Spark(S,Game,Disc.P,FColor(212,255,64),3.9f,true);
    Game.Me().S.Boost=Unit(Game.Me().S.Boost+.11f);
    if (S.Cleared==S.Discs.Num())
    {
        S.Report=4;
        S.Gallery=0;
        S.Sound(Game,ECue::Zap,Disc.P,1.f);
    }
}
static void Gallery(FCombatState& S,FSession& Game)
{
    S.Discs.Reset();
    S.Gallery=45.f;
    S.Cleared=0;
    S.Report=0;
    const auto& R=Game.Me();
    // Stagger the targets in height and distance to leave a sight line between
    // them. They hover over the actual roadway, water or airstrip below.
    for (int32 I=0;I<8;++I)
    {
        const FVector Ray=FQuat(Up(R),(I-3.5)*.223).RotateVector(Nose(R));
        const FVector P=Centre(R)+Ray*(I%2?35.:49.);
        const auto Deck=Game.Probe(P+Up(R)*8.,-Up(R),19.f);
        const FVector Anchor=Deck.Hit?Deck.Point:P;
        const FVector Wanted=Anchor+Up(R)*(I%2?2.8:5.7);
        const FVector Clear=Game.Island.ClipCamera(Centre(R),Wanted,.92f);
        S.Discs.Add({Clear.Equals(Wanted,.03)?Wanted:FMath::Lerp(Centre(R),Clear,.79)});
    }
    for (int32 I=0;I<Count;++I)
        S.Drivers[0].Ammo[I]={Rack[I].Capacity,Rack[I].Reserve};
}

static void Blast(FCombatState& S,FSession& Game,int32 Driver,int32 Slot,FVector At)
{
    const auto& W=Rack[Slot];
    const bool Party=W.Style==EStyle::Confetti;
    if (W.Style!=EStyle::Pulse && W.Style!=EStyle::Paint)
        Game.Island.BlastProps(At,W.Radius);
    Spark(S,Game,At,Tints[Slot/Variants],W.Radius,true);
    if (Party && !Game.Headless)
        for (int32 I=0;I<Families;++I) Game.BurstAt(At,FVector(0,0,3),Tints[I],9,11.f);
    for (int32 J=0;J<S.Drivers.Num();++J)
    {
        if (Friendly(Game,Driver,J)) continue;
        const FVector Rel=Centre(Game.Racers[J])-At;
        const float Dist=float(Rel.Size());
        if (Dist>W.Radius) continue;
        const float Falloff=1.f-.74f*Unit((Dist-1.2f)/W.Radius);
        Hit(S,Game,J,Driver,W,Rel,Falloff);
    }
    if (!Driver && S.Gallery>0)
        for (int32 I=0;I<S.Discs.Num();++I)
            if (FVector::DistSquared(At,S.Discs[I].P)<FMath::Square(W.Radius)) Pop(S,Game,I);
}

// Swept projectiles and hitscan shots use the same vehicle capsules. A long
// aircraft gets an extended collision axis without treating its wingspan as
// a sphere at the cockpit.
static bool BodyTrace(FVector A,FVector B,const FRacer& R,FVector& Point)
{
    if (R.Foot.Active)
    {
        const FVector Head=R.Foot.Pos+Up(R)*(R.Foot.Swimming?.25:1.55-.4*R.Foot.Crouch);
        FVector Body;
        FMath::SegmentDistToSegmentSafe(A,B,R.Foot.Pos+Up(R)*.21,Head,Point,Body);
        return FVector::DistSquared(Body,Point)<=.32*.32;
    }
    const float Radius=FMath::Clamp(FMath::Min(R.V.Width*.51f,BodyHeight(R)+.32f),.5f,2.63f);
    const FVector Mid=Centre(R);
    const float Extent=FMath::Max(0.f,R.V.Length*.48f-Radius);
    const FVector Tail=Nose(R)*Extent;
    FVector Body;
    FMath::SegmentDistToSegmentSafe(A,B,Mid-Tail,Mid+Tail,Point,Body);
    return FVector::DistSquared(Body,Point)<=Radius*Radius;
}
static bool WorldTrace(FSession& Game,FVector A,FVector& B,FVector Normal)
{
    const FVector Delta=B-A;
    const int32 CountSteps=FMath::Clamp(FMath::CeilToInt(Delta.Size()/1.3),1,400);
    const FVector Step=Delta/CountSteps;
    for (int32 I=1;I<=CountSteps;++I)
    {
        const FVector P=A+Step*I;
        if (P.Z<270)
        {
            FVector Test=P, Velocity=Step.GetSafeNormal()*12;
            if (Game.Island.Resolve(Test,Velocity,.13f,.21f)) { B=P; return true; }
        }
        if (P.Z>260 && Game.Track.Tiles.IsEmpty()) continue;
        const FGround G=Game.Probe(P+Normal*1.6,-Normal,1.68f);
        if (G.Hit && ((P-G.Point)|Normal)<.065 && (G.Normal|Delta)<.08)
        {
            B=G.Point;
            return true;
        }
    }
    return false;
}
static bool Occluded(const FCombatState& S,FVector A,FVector B)
{
    for (const FShot& Q:S.Shots)
        if (Rack[Q.Slot].Style==EStyle::Smoke && FMath::PointDistToSegmentSquared(Q.P,A,B)<51.) return true;
    return false;
}
static int32 Trace(FCombatState& S,FSession& Game,int32 Driver,FVector A,FVector& B,
                   const FWeapon& W,bool& Wall)
{
    const bool Through=W.Style==EStyle::Rail;
    Wall=Through && WorldTrace(Game,A,B,Up(Game.Racers[Driver]));
    int32 Who=-1;
    for (int32 J=0;J<S.Drivers.Num();++J)
    {
        if (Friendly(Game,Driver,J) || !Available(Game.Racers[J])) continue;
        FVector P;
        if (!BodyTrace(A,B,Game.Racers[J],P)) continue;
        if (Through)
        {
            Hit(S,Game,J,Driver,W,B-A,1.f);
            Spark(S,Game,P,Tints[3],1.75f);
        }
        else { Who=J; B=P; }
    }
    if (S.Gallery>0 && !Driver)
    {
        for (int32 I=0;I<S.Discs.Num();++I)
        {
            const FDisc& Disc=S.Discs[I];
            if (Disc.Cleared) continue;
            const FVector P=FMath::ClosestPointOnSegment(Disc.P,A,B);
            if (FVector::DistSquared(P,Disc.P)>1.68*1.68) continue;
            if (!Through) { B=P; Who=-2-I; }
            else Pop(S,Game,I);
        }
    }
    // Restrict world impacts to the segment before the first body hit. A
    // normal shot cannot knock down a lamp on the far side of a rival.
    if (!Through && WorldTrace(Game,A,B,Up(Game.Racers[Driver]))) { Wall=true; return -1; }
    return Who;
}

FVector View(const FSession& Game,const FRacer& R)
{
    if (R.Foot.Active) return FRotator(R.Foot.Pitch,R.Foot.Heading,0).Vector();
    if (Game.Headless) return Nose(R);
    // Use the driver's view instead of converging on the short camera boom.
    const FQuat Camera=Game.Opt.Camera==1 || Game.Opt.Camera==2?R.S.Rot:Game.CamFollow;
    const FRotator Turn(Game.ViewPitch,Game.ViewYaw+(Game.LookBack?180.f:0.f),0);
    return Camera.RotateVector(Turn.Vector());
}
static bool Aiming(const FCombatState& S,int32 Driver)
{
    return Driver?(S.Drivers[Driver].Received.Buttons&2)!=0:S.Aim;
}
static void Aim(FCombatState& S,const FSession& Game,int32 Driver)
{
    const auto& R=Game.Racers[Driver];
    auto& D=S.Drivers[Driver];
    const FWeapon& W=Rack[D.Slot];
    const bool Guided=W.Style==EStyle::Homing;
    const bool Player=Human(Game,Driver);
    FVector P=Centre(R);
    if (R.Foot.Active)
        P+=((Up(R)^Nose(R))*.485+Up(R)*(.18-.08*R.Foot.Crouch-.13*R.Foot.Landing));
    FVector Axis=Nose(R);
    if (Driver==Game.ControlSeat()) Axis=View(Game,R);
    else if (Player && D.Fresh>0)
    {
        const FCombatCommand& C=D.Received;
        Axis=FRotator(C.Pitch*AngleUnit,C.Yaw*AngleUnit,0).Vector();
    }
    const float Radius=R.Foot.Active && W.Style==EStyle::Bomb?56.f:FMath::Max(12.f,W.Reach);
    double Best=Guided?.895:Player?(Aiming(S,Driver)?.996:.984):.949;
    const bool Pair=D.Slot==3 || D.Slot/Variants==6 || R.V.Air();
    const FVector Start=Mount(R,D,Pair && D.Shots%2?1:-1);
    D.Locked=-1;
    D.Aim=P+Axis*(D.Slot==13?Radius:FMath::Min(115.f,Radius));
    if (R.Foot.Active && (Aiming(S,Driver) || D.Trigger))
    {
        const FVector Sight=Game.Island.ClipCamera(P,D.Aim,.025f);
        if (FVector::DistSquared(Sight,P)>1.) D.Aim=Sight;
    }
    auto Consider=[&](int32 Id,FVector Position,FVector Velocity)
    {
        const FVector Delta=Position-P;
        const double Distance=Delta.Size();
        if (Distance>Radius || Distance<.001) return;
        const double Score=(Axis|Delta)/Distance-.004*Distance/Radius;
        if (Score<Best || Occluded(S,P,Position)) return;
        if (R.Foot.Active && !Game.Island.ClipCamera(P,Position,.025f).Equals(Position,.18)) return;
        Best=Score;
        D.Locked=Id;
        const double Ahead=W.Speed>0?FMath::Min(1.,Distance/W.Speed):0.;
        D.Aim=Position+(Velocity-Motion(R)*.63)*Ahead;
    };
    for (int32 I=0;I<Game.Racers.Num();++I)
    {
        if (Friendly(Game,Driver,I) || !Available(Game.Racers[I]) || S.Drivers[I].Cover>0) continue;
        Consider(I,Centre(Game.Racers[I]),Motion(Game.Racers[I]));
    }
    if (!Driver && S.Gallery>0)
        for (int32 I=0;I<S.Discs.Num();++I)
            if (!S.Discs[I].Cleared) Consider(-2-I,S.Discs[I].P,FVector::ZeroVector);
    D.Direction=(D.Aim-Start-(R.Foot.Active?Up(R)*.072:FVector::ZeroVector)).GetSafeNormal(.0001,Axis);
    auto& Body=Game.Racers[Driver].S;
    if (!R.Foot.Active && R.V.Ability==TEXT("tank"))
    {
        // Turret heading itself is written in Tick. Keep aiming math independent
        // from presentation even on a headless server.
        D.Direction=(D.Aim-Body.Pos-Up(R)*(R.V.WheelRadius*2.f+1.481f)).GetSafeNormal(.0001,Axis);
    }
}

static void AI(FCombatState& S,const FSession& Game,int32 I,float Dt)
{
    auto& D=S.Drivers[I];
    const FRacer& R=Game.Racers[I];
    Cool(D.Rest,Dt);
    Cool(D.Burst,Dt);
    Cool(D.Brain,Dt);
    const int32 Skill=Game.Opt.Skill;
    D.Trigger=D.Burst>0 && (D.Locked!=-1 || D.Slot==22 || D.Slot==28 || D.Slot==29);
    if (D.Brain>0 || !Available(R)) return;
    D.Brain=S.Random.FRandRange(.19f,.46f);
    if ((D.Warning>0 || D.Shield<30) && D.Counter<=0 && S.Random.FRand()<.33f+.22f*Skill)
        D.Defend=true;
    if (D.Rest>0 || D.Burst>0 || D.Jam>0) return;
    bool Pressed=false;
    float Gap=240;
    for (int32 J=0;J<Game.Racers.Num();++J)
    {
        if (Friendly(Game,I,J) || !Available(Game.Racers[J])) continue;
        const FVector X=R.S.Rot.UnrotateVector(Centre(Game.Racers[J])-Centre(R));
        if (FMath::Abs(X.Z)>12) continue;
        if (X.X< -6 && X.X> -47 && FMath::Abs(X.Y)<4) Pressed=true;
        if (X.X>0 && FMath::Abs(X.Y)<3+X.X*.21) Gap=FMath::Min(Gap,float(X.Size()));
    }
    int32 Slot=-1;
    if (Gap<9) Slot=28;
    else if (Gap<195) Slot=Gap>84?26:S.Random.FRand()<.17f?17:24;
    else if (Pressed && R.S.Grounded) Slot=S.Random.FRand()<.46f?22:29;
    if (Slot<0) return;
    if (D.Ammo[Slot].Loaded+D.Ammo[Slot].Spare<=0) Slot=5;
    D.Equip(Slot);
    D.Burst=Slot==24 || Slot==5?.47f+.11f*Skill:.26f;
    D.Rest=S.Random.FRandRange(2.34f,3.91f)-Skill*.41f;
    D.Trigger=true;
}

static void Device(FCombatState& S,const FSession& Game,const FRacer& R,FShot& Q)
{
    Q.Resting=true;
    Q.P=R.S.Pos-Nose(R)*(R.V.Length*.54f+1.3f)+Up(R)*.21f;
    Q.Q=R.S.Rot;
    if (R.Foot.Active)
    {
        Q.Q=FRotator(0,R.Foot.Heading,0).Quaternion();
        Q.P=Game.Island.ClipCamera(Centre(R),Centre(R)+Nose(R)*1.65,.29f);
        const auto Ground=Game.Probe(Q.P,-Up(R),7.f);
        Q.P=Ground.Hit?Ground.Point+Up(R)*.18:R.Foot.Pos+Up(R)*.18;
    }
    Q.Life=Rack[Q.Slot].Style==EStyle::Smoke?4.4f:10.f;
    if (S.Shots.Num()<160) S.Shots.Add(Q);
}

ECue GunCue(const FWeapon& W)
{
    switch (W.Style)
    {
        case EStyle::Pulse: case EStyle::Rail: return ECue::Zap;
        case EStyle::Mine: case EStyle::Barricade: case EStyle::Smoke: return ECue::Load;
        case EStyle::Hammer: case EStyle::Ram: case EStyle::Fan: return ECue::Heavy;
        case EStyle::Shot: case EStyle::Spin:
            return W.Power>30?ECue::Heavy:W.Interval<.15f?ECue::Burst:ECue::Tap;
        default: return ECue::Launch;
    }
}
static void Fire(FCombatState& S,FSession& Game,int32 I)
{
    auto& D=S.Drivers[I];
    auto& R=Game.Racers[I];
    const int32 Slot=D.Slot;
    const FWeapon& W=Rack[Slot];
    const FColor Tint=Tints[Slot/Variants];
    const FVector Tip=Muzzle(R,D);
    const FVector At=R.Foot.Active?Game.Island.ClipCamera(Centre(R),Tip,.22f):Tip;
    const FVector Dir=D.Direction, U=Up(R);
    const auto Style=W.Style;
    const bool Ray=Style==EStyle::Shot || Style==EStyle::Fan || Style==EStyle::Spin || Style==EStyle::Rail;
    // Pilots only return fire in ordinary races. Dedicated combat events start armed.
    if(Human(Game,I))S.Retaliate=12.f;
#if !UE_BUILD_SHIPPING
    if(Game.Test==TEXT("pairarmed")&&Human(Game,I)&&I) {
        const uint32 Bit=1u<<Slot;
        if(!(S.PairSlots&Bit))UE_LOG(LogTemp,Display,TEXT("OD_WEAPON role=host race=%d seat=%d slot=%d"),Game.Race,I,Slot);
        S.PairSlots|=Bit;
    }
#endif
    const bool Trap=Style==EStyle::Mine || Style==EStyle::Barricade || Style==EStyle::Smoke;
    const bool Contact=Style==EStyle::Hammer || Style==EStyle::Ram;
    const bool Heavy=W.Power>30 || Style==EStyle::Fan;
    const float Recoil=Heavy?1.f:.28f;
    if (W.Capacity) --D.Ammo[Slot].Loaded;
    D.FireWait=W.Interval;
    D.Kick=Unit(D.Kick+.29f+Recoil*.68f);
    ++D.Shots;
    if (I==Game.ControlSeat() && !Game.Headless) Game.Shake=FMath::Max(Game.Shake,Recoil*.115f);
    S.Sound(Game,GunCue(W),At);
    if (Style==EStyle::Pulse)
    {
        Blast(S,Game,I,Slot,Centre(R));
        return;
    }
    if (Contact)
    {
        const FVector Front=Nose(R);
        const float Reach=R.Foot.Active?(Style==EStyle::Ram?2.25f:3.12f):W.Reach;
        S.Trail(Centre(R),U,Tint,Reach,.29f,true);
        if (R.Foot.Active)
        {
            Game.Island.BlastProps(Centre(R)+Front*(Reach*.51f),Reach*.77f);
            if (!I && S.Gallery>0)
                for (int32 J=0;J<S.Discs.Num();++J)
                    if (FVector::Dist(Centre(R),S.Discs[J].P)<Reach+1.68) Pop(S,Game,J);
        }
        for (int32 J=0;J<S.Drivers.Num();++J)
        {
            if (Friendly(Game,I,J)) continue;
            const FVector Rel=Centre(Game.Racers[J])-Centre(R);
            if (Rel.Size()>Reach || (Style==EStyle::Ram && (Rel.GetSafeNormal()|Front)<.52)) continue;
            Hit(S,Game,J,I,W,Rel,1);
            Spark(S,Game,Centre(Game.Racers[J]),Tint,1.3f);
        }
        if (Style==EStyle::Ram) Motion(R)+=Front*(R.Foot.Active?5.8f:3.1f);
        return;
    }
    FShot Q;
    Q.Driver=I;
    Q.Slot=Slot;
    if (!Ray) Q.Id=NextId(S);
    if (Trap)
    {
        Device(S,Game,R,Q);
        return;
    }
    Motion(R)-=Dir*FMath::Min(.27f,W.Power*.0031f);
    if (!Game.Headless) Game.BurstAt(At,Motion(R)+Dir*4,Tint,Heavy?8:3,1.82f);
    const float Error=!Human(Game,I)?1.55f-.31f*Game.Opt.Skill:Aiming(S,I==Game.ControlSeat()?0:I)?.38f:1.f;
    const float Scatter=(W.Spread+(Slot==13?0.f:.43f*D.Kick))*Error*.0174533f;
    const FVector Right=FVector::CrossProduct(U,Dir).GetSafeNormal();
    if (Ray)
    {
        for (int32 J=0;J<W.Count;++J)
        {
            const FVector Spread=Style==EStyle::Rail?Right*(J-(W.Count-1)*.5f)*Scatter:S.Random.VRand()*Scatter;
            const FVector Course=(Dir+Spread).GetSafeNormal();
            FVector End=At+Course*W.Reach;
            bool Wall=false;
            const int32 Target=Trace(S,Game,I,At,End,W,Wall);
            const bool Beam=Style==EStyle::Rail;
            // Three representative streaks are sufficient for a pellet fan.
            if (J<3)
                if (auto* E=Relay(S,Game,EEffect::Trace,At))
                {
                    E->Driver=uint8(I); E->Slot=uint8(Slot);
                    const FVector Delta=(End-At)*32.;
                    E->A=int16(Delta.X); E->B=int16(Delta.Y); E->C=int16(Delta.Z);
                }
            if (Target>=0) Hit(S,Game,Target,I,W,Course,1);
            if (Target< -1) Pop(S,Game,-2-Target);
            S.Trail(At,End,Tint,Beam?.081f:.023f,Beam?.22f:.067f);
            if (Wall || Target!=-1) Spark(S,Game,End,Tint,Beam?1.9f:.44f);
        }
        return;
    }
    Q.P=At;
    Q.Life=FMath::Clamp(W.Reach/FMath::Max(1.f,W.Speed),1.2f,5.f);
    Q.Velocity=Motion(R)*.63+(Dir+S.Random.VRand()*Scatter)*W.Speed;
    if (Style==EStyle::Homing) Q.Seeker=D.Locked;
    if (Style==EStyle::Grenade || Style==EStyle::Sticky)
    {
        if (D.Locked!=-1)
        {
            const double Flight=FMath::Clamp(FVector::Dist(At,D.Aim)/W.Speed,.1,3.);
            Q.Velocity.Z+=4.905*Game.Rules.Gravity*Flight;
        }
        else Q.Velocity+=U*(Style==EStyle::Sticky?4.5f:9.6f);
    }
    if (Style==EStyle::Bomb)
    {
        Q.Life=10.f;
        if (R.Foot.Active)
        {
            const double Lift=D.Locked==-1?7.7:4.905*Game.Rules.Gravity*FVector::Dist(At,D.Aim)/22.;
            Q.Velocity=Motion(R)*.63+Dir*22.+U*Lift;
        }
        else
        {
            Q.P=R.S.Pos+U*.78f-Nose(R)*(R.V.Length*.52f);
            Q.Velocity=R.S.Vel*(R.S.Grounded?.34:.92)-U*3-Nose(R)*3;
        }
    }
    if (S.Shots.Num()<160) S.Shots.Add(Q);
}



static bool Detonate(const FCombatState& S,int32 I)
{
    return I?S.Drivers[I].Remote.Detonate:S.Input.Detonate;
}
static bool Advance(FCombatState& S,FSession& Game,FShot& Q,float Dt)
{
    if (!S.Drivers.IsValidIndex(Q.Driver)) return false;
    const FWeapon& W=Rack[Q.Slot];
    const EStyle Style=W.Style;
    const FColor Tint=Tints[Q.Slot/Variants];
    Q.Time+=Dt;
    Q.Life-=Dt;
    if (Q.Resting)
    {
        if (Q.Attached>=0 && Game.Racers.IsValidIndex(Q.Attached))
        {
            const auto& Target=Game.Racers[Q.Attached];
            Q.P=Target.S.Pos+Target.S.Rot.RotateVector(Q.Local);
        }
        if (Style==EStyle::Smoke) return Q.Life>0;
        if (Style==EStyle::Sticky)
        {
            if (Q.Life>0 && !Detonate(S,Q.Driver)) return true;
            Blast(S,Game,Q.Driver,Q.Slot,Q.P);
            return false;
        }
        if (Q.Life<=0) return false;
        if (Q.Time<.21f) return true;
        for (int32 J=0;J<S.Drivers.Num();++J)
        {
            const auto& Target=Game.Racers[J];
            if (Friendly(Game,Q.Driver,J) || !Available(Target)) continue;
            const FVector Delta=Q.Q.UnrotateVector(Centre(Target)-Q.P);
            if (Style==EStyle::Mine && Delta.SizeSquared()<14.4)
            {
                Blast(S,Game,Q.Driver,Q.Slot,Q.P);
                return false;
            }
            if (Style==EStyle::Barricade && FMath::Abs(Delta.X)<2.f &&
                FMath::Abs(Delta.Y)<2.f+Target.V.Width*.5f && FMath::Abs(Delta.Z)<2.5f)
            {
                Hit(S,Game,J,Q.Driver,W,-Target.S.Vel,1.f);
                Spark(S,Game,Q.P,Tint,2.4f,true);
                return false;
            }
        }
        return true;
    }
    if (Style==EStyle::Homing && S.Drivers.IsValidIndex(Q.Seeker))
    {
        auto& Target=S.Drivers[Q.Seeker];
        const auto& R=Game.Racers[Q.Seeker];
        const FVector Delta=Centre(R)-Q.P;
        if (!Available(R) || Target.Cover>0 || Occluded(S,Q.P,Centre(R))) Q.Seeker=-1;
        else
        {
            if (!Q.Seeker && Target.Warning<=0) S.Sound(Game,ECue::Alert,Centre(R));
            Target.Warning=.38f;
            const double Lead=FMath::Min(.55,Delta.Size()/W.Speed);
            const FVector Goal=(Delta+Motion(R)*Lead).GetSafeNormal();
            const double V=FMath::Max(double(W.Speed),Q.Velocity.Size());
            Q.Velocity=FMath::Lerp(Q.Velocity,Goal*V,Dt*6.75f).GetSafeNormal()*V;
        }
    }
    const bool Falling=Style==EStyle::Grenade || Style==EStyle::Sticky || Style==EStyle::Bomb;
    if (Falling) Q.Velocity.Z-=9.81*Game.Rules.Gravity*Dt;
    FVector End=Q.P+Q.Velocity*Dt;
    bool Wall=false;
    const int32 Target=Trace(S,Game,Q.Driver,Q.P,End,W,Wall);
    Q.P=End;
    if (!Wall && Target==-1 && Q.Life>0)
    {
        if (Style==EStyle::Sticky && Detonate(S,Q.Driver)) Q.Life=0;
        else return true;
    }
    if (Target< -1) Pop(S,Game,-2-Target);
    if (Style==EStyle::Sticky && (Target>=0 || Wall) && Q.Life>0)
    {
        Q.Resting=true;
        Q.Life=14.f;
        Q.Attached=Target;
        if (Target>=0)
        {
            const auto& R=Game.Racers[Target];
            Q.Local=R.S.Rot.UnrotateVector(End-R.S.Pos);
        }
        Spark(S,Game,Q.P,Tint,.62f);
        return true;
    }
    Blast(S,Game,Q.Driver,Q.Slot,Q.P);
    return false;
}

static void AdvanceDriver(FCombatState& S,FSession& Game,int32 I,float Dt)
{
    auto& R=Game.Racers[I];
    auto& D=S.Drivers[I];
    if (R.Done || R.Out || !Game.Relay.Racing(I)) return;
    Cool(D.Counter,Dt);
    Cool(D.Cover,Dt);
    Cool(D.FireWait,Dt);
    Cool(D.Jam,Dt);
    Cool(D.Warning,Dt);
    Cool(D.Delay,Dt);
    Cool(D.Kick,Dt*4.6f);
    if (D.LastPenalty!=R.Penalty)
    {
        D.Shield=100;
        D.LastPenalty=R.Penalty;
        D.Jam=D.Overload=0;
        D.Cover=1.4f;
    }
    if (D.Overload>0)
    {
        Cool(D.Overload,Dt);
        if (D.Overload<=0) D.Shield=80;
    }
    else if (D.Delay<=0) D.Shield=FMath::Min(100.f,D.Shield+12.f*Dt);
    if (D.Jam>0 || D.Overload>0) Motion(R)*=1.-Dt*.3;
    const bool Local=I==Game.ControlSeat();
    const FCommands& Input=Local?S.Input:D.Remote;
    if (Human(Game,I))
    {
        Cool(D.Fresh,Dt);
        if (Input.Select>=0 && Input.Select<Count)
        {
            D.Equip(Input.Select);
            if (Local) S.Selection[D.Slot/Variants]=D.Slot%Variants;
        }
        D.Trigger=(Input.Fire || Input.Press) && (Local?!S.Wheel:D.Fresh>0);
        D.Defend=Input.Defense;
    }
    else if (S.Retaliate>0 || (Game.Race && Game.Route.Mode==EMode::Armed)) AI(S,Game,I,Dt);
    else {D.Trigger=false;D.Locked=-1;return;}
    if (D.Defend && D.Counter<=0)
    {
        D.Counter=CounterPeriod;
        D.Cover=2.23f;
        D.Jam=D.Warning=0;
        Spark(S,Game,Centre(R),FColor(35,245,226),4.33f);
        S.Sound(Game,ECue::Zap,Centre(R),.7f);
    }
    D.Defend=false;
    const FWeapon& W=Rack[D.Slot];
    auto& Ammo=D.Ammo[D.Slot];
    if (D.Reload>0)
    {
        Cool(D.Reload,Dt);
        if (D.Reload<=0)
        {
            const int32 Moved=FMath::Min(Ammo.Spare,W.Capacity-Ammo.Loaded);
            Ammo.Loaded+=Moved;
            Ammo.Spare-=Moved;
            S.Sound(Game,ECue::Click,Centre(R),.6f);
        }
    }
    if (W.Capacity>0 && Ammo.Loaded<W.Capacity && Ammo.Spare>0 && D.Reload<=0 &&
        (Input.Load || (!Ammo.Loaded && D.FireWait<=0)))
    {
        D.Reload=W.Reload;
        S.Sound(Game,ECue::Load,Centre(R),.81f);
    }
    if (R.Foot.Active && R.Foot.Swimming) D.Trigger=false;
    D.Spin=Unit(D.Spin+Dt*(D.Trigger?2.56f:-1.73f));
    Aim(S,Game,I);
    if (R.Foot.Active)
    {
        auto& Hands=R.Foot.Hands;
        Hands.Slot=R.Foot.Swimming?-1:D.Slot;
        Hands.Direction=D.Direction;
        Hands.Aim=Aiming(S,I) && !R.Foot.Swimming;
        Hands.Trigger=D.Trigger;
        Hands.Kick=D.Kick;
        Hands.Spin=D.Spin;
        Hands.Reload=W.Reload>0?FMath::Sin(UE_PI*D.Reload/W.Reload):0;
        const float Lift=Hands.Aim || Hands.Trigger || D.Kick>.08f?1.f:0.f;
        Hands.Raised=FMath::FInterpTo(Hands.Raised,Lift,Dt,Lift>0?25.f:6.f);
    }
    else if (R.V.Ability==TEXT("tank"))
    {
        const float Yaw=float(R.S.Rot.UnrotateVector(D.Direction).Rotation().Yaw);
        R.S.TurretYaw=FMath::UnwindDegrees(R.S.TurretYaw+FMath::Clamp(FMath::UnwindDegrees(Yaw-R.S.TurretYaw),-213.f*Dt,213.f*Dt));
    }
    if (!D.Trigger || D.FireWait>0 || D.Jam>0 || D.Overload>0 || D.Reload>0 ||
        (W.Capacity && Ammo.Loaded<=0) || (W.Style==EStyle::Spin && D.Spin<.89f)) return;
    Fire(S,Game,I);
}

static void Fade(FCombatState& S,float Dt)
{
    Cool(S.Hurt,Dt);
    Cool(S.Readout,Dt);
    Cool(S.Retaliate,Dt);
    Cool(S.Confirmation,Dt);
    Cool(S.Report,Dt);
    for (int32 I=S.Trails.Num()-1;I>=0;--I)
    {
        auto& F=S.Trails[I];
        F.Time-=Dt;
        if (F.Time<=0) S.Trails.RemoveAtSwap(I,1,EAllowShrinking::No);
    }
}
void Preview(FCombatState& S,FSession& Game,float Dt)
{
    // A client can move its reticle and draw interpolated projectiles. Only
    // the host resolves collisions, spends ammunition and changes vehicles.
    Fade(S,Dt);
    Aim(S,Game,0);
    for (auto& D:S.Drivers)
    {
        Cool(D.Reload,Dt);
        Cool(D.FireWait,Dt);
        Cool(D.Counter,Dt);
        Cool(D.Kick,Dt*4.6f);
    }
    for (int32 I=S.Shots.Num()-1;I>=0;--I)
    {
        auto& Q=S.Shots[I];
        Q.Silence+=Dt;
        Q.Time+=Dt;
        Q.Life-=Dt;
        if (!Q.Resting && Q.Silence<.17f) Q.P+=Q.Velocity*Dt;
        if (Q.Silence>.52f || Q.Life<=0)
            S.Shots.RemoveAtSwap(I,1,EAllowShrinking::No);
    }
}
void Tick(FCombatState& S,FSession& Game,float Dt)
{
    Fade(S,Dt);
    if (S.Input.Practice && !Game.Race && !Game.Online) Gallery(S,Game);
    if (S.Gallery>0)
    {
        Cool(S.Gallery,Dt);
        if (S.Gallery<=0) S.Report=4;
    }
    for (int32 I=0;I<S.Drivers.Num();++I) AdvanceDriver(S,Game,I,Dt);
    for (int32 I=S.Shots.Num()-1;I>=0;--I)
    {
        auto& Q=S.Shots[I];
        if (Advance(S,Game,Q,Dt)) continue;
        if (auto* E=Relay(S,Game,EEffect::Remove,Q.P)) E->Id=Q.Id;
        S.Shots.RemoveAtSwap(I,1,EAllowShrinking::No);
    }
    if (Game.Online)
        for (auto& D:S.Drivers)
        {
            const bool Held=D.Remote.Fire && D.Fresh>0;
            D.Remote=FCommands();
            D.Remote.Fire=Held;
        }
}
} // namespace Arsenal
} // namespace OD
