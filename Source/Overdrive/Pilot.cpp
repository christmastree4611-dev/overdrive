#include "UObject/WeakObjectPtr.h"
#include "Session.h"
#include "Airshow.h"
#include "DriveGrip.h"
#include "FreestyleLine.h"

namespace OD {
namespace RacingLine
{
// Relay staging cars occupy visible grid positions but are excluded from
// collisions. Only the two vehicles carrying the baton can block a lane.
static bool Rival(const FSession& Game,const FRacer& Driver,const FRacer& Other)
{
    if (&Driver==&Other || Other.Out || Other.Done) return false;
    return Game.Relay.Racing(int32(&Other-Game.Racers.GetData()));
}

// The checkpoint sphere can change from the approach street to the outbound
// street before a car reaches the junction. Follow one continuous quarter
// circle on both sides of that handoff, with straight tangents at each end.
struct FTurn
{
    FVector Pivot=FVector::ZeroVector, In=FVector::ZeroVector, Out=FVector::ZeroVector;
    float Radius=0, Along=0;
    float Length() const {return UE_HALF_PI*Radius;}
    float Distance(const FVector& Point) const
    {
        const FVector D=Point-Pivot;
        const float X=float(D|In), Y=float(D|Out);
        if (X<0) return X;
        if (Y>0) return Length()+Y;
        return Radius*FMath::Atan2(X,-Y);
    }
    FVector At(float S,FVector& Heading) const
    {
        if (S<0) {Heading=In;return Pivot-Out*Radius+In*S;}
        if (S>Length()) {Heading=Out;return Pivot+In*Radius+Out*(S-Length());}
        float X,Y;
        FMath::SinCos(&X,&Y,S/Radius);
        Heading=In*Y+Out*X;
        return Pivot+(In*X-Out*Y)*Radius;
    }
};
struct FPlan
{
    FVector Centre=FVector::ZeroVector, Aim=FVector::ZeroVector;
    FVector Forward=FVector::ForwardVector, Right=FVector::RightVector;
    FVector AimRight=FVector::RightVector;
    float Speed=0, Lane=0, Limit=5.4f;
    bool KeepLane=false, Beam=false;
    FTurn Turn;
};

static void Reset(FPilotState& AI,const FSession& Game,const FRacer& R,int32 Index)
{
    AI=FPilotState();
    AI.Ready=true;
    AI.Style=DriverStyle(Index);
    AI.Lane=R.Lane;
    // Road events take checkpoints from the world centreline. Recover the
    // original samples for the controller, including the hairpins between gates.
    const auto& Course=Game.CourseFor(R);
    const auto& Gates=Course.Gates;
    if (Course.Tag==TEXT("inversion")) return;
    if (!Course.Tiles.IsEmpty())
    {
        for (const FTile& T:Course.Tiles)
        {
            if (!T.Guard && !T.Gap && T.Guide<=0) AI.HasBeam=true;
            if (T.Style.Material) AI.MixedSurface=true;
        }
        return;
    }
    if (R.V.Air() || R.V.Sea() || Course.Tag==TEXT("rebound")) return;
    const bool Trailhead=Course.Tag==TEXT("trailhead") && R.V.Pedals();
    const int Part=Course.Stage(R.Next);
    const int Begin=Course.StageStarts.IsEmpty()?0:Course.StageStarts[Part];
    const int End=Course.StageEnd(Part);
    for (int32 I=0;I<Game.Island.Roads.Num();++I)
    {
        const auto& Road=Game.Island.Roads[I];
        if (Road.Num()<4 || !Road[0].Equals(Gates[Begin].P,.015) ||
            (!Trailhead && !Road.Last().Equals(Gates[End].P,.015))) continue;
        // A linked road may loop back to the end of the first road. Match
        // all gates in order before committing to this single centreline.
        int32 Matched=Begin+1;
        int32 Nearest=0;
        double Best=DBL_MAX;
        for (int32 J=1;J<Road.Num();++J)
        {
            if (Matched<=End && Road[J].Equals(Gates[Matched].P,.015)) ++Matched;
            const double D=FMath::PointDistToSegmentSquared(R.S.Pos,Road[J-1],Road[J]);
            if (D<Best) {Best=D;Nearest=J-1;}
        }
        // A trailhead event continues beyond the sampled road. Require
        // its exact endpoint and leave the road once that gate is passed.
        const bool EndsHere=Trailhead && Matched>R.Next && Road.Last().Equals(Gates[Matched-1].P,.015);
        if (Matched==End+1 || EndsHere) {AI.Road=I;AI.Node=Nearest;break;}
    }
    AI.Circuit=AI.Road>=0 && Course.Closed && R.V.Kind==EKind::Car &&
        (Course.Group==EEvent::City || Course.Group==EEvent::Challenge) &&
        (Course.Mode==EMode::Race || Course.Mode==EMode::Trial) &&
        Course.Tag!=TEXT("haul") && R.V.TopSpeed>28.f && Game.Island.RoadWidths[AI.Road]>=10.f;
    AI.Rolling=AI.Circuit && Game.Elapsed<.10f && R.S.Speed>4.f;
    if (AI.Rolling || (AI.Circuit && Game.Elapsed>1.f))
    {
        const auto& Road=Game.Island.Roads[AI.Road];
        const FVector Tangent=(Road[AI.Node+1]-Road[AI.Node]).GetSafeNormal2D();
        AI.Lane=float((R.S.Pos-Road[AI.Node])|(FVector::UpVector^Tangent));
    }
}

static float BrakeLimit(float ApexSpeed,float Remaining,float Brake,float Margin)
{
    return FMath::Sqrt(ApexSpeed*ApexSpeed+2.f*Brake*FMath::Max(0.f,Remaining-Margin));
}

// A water gate can hide a spit of land between two buoys. Read the slope
// along the hull's actual travel direction before the wheels touch. A steep
// entry at planing speed would launch past the steering point on the crest.
static float ShoreEntry(const FSession& Game,const FRacer& R,const FVector& Line)
{
    const auto& S=R.S;
    if (S.Speed<31 || S.Engaged) return 500;
    const FVector Direction=S.Vel.GetSafeNormal2D();
    for (float Distance:{9.f,22.f,39.f,59.f})
    {
        FVector Ahead=S.Pos+Direction*Distance;
        Ahead.Z=Game.Rules.Water+13;
        const FGround H=Game.Island.Probe(Ahead,FVector::DownVector,14.f);
        if (!H.Hit || H.Surface==ESurface::Water || H.Normal.Z<.74f) continue;
        const float Grade=-float(Direction|H.Normal)/float(H.Normal.Z);
        const float Height=float(H.Point.Z)-Game.Rules.Water;
        if (Grade<.14f || Height<.01f || Height>Grade*Distance+1.2f) continue;
        const float Speed=FMath::Clamp(9.2f/Grade,30.f,49.f);
        // A bank encountered broadside to the next gate needs room to
        // swing the nose across while the rudder still has authority.
        const float Alignment=FMath::Clamp((float(Direction|Line)-.61f)*3.f,0.f,1.f);
        return FMath::Min(30.f+33.f*Alignment,BrakeLimit(Speed,Distance-Height/Grade,19.f,11.f));
    }
    return 500;
}

static void JumpTrial(FRacer& R,int32 Lane,const FRules& Rules,float Dt)
{
    auto& C=R.Input;
    auto& AI=R.AI;
    const auto& S=R.S;
    const FVector Lip=FJumpPark::Launch(Lane);
    const float Speed=S.Speed;
    const float ToLip=float(Lip.X-S.Pos.X);
    if (ToLip< -3.f && !S.Grounded) return;
    const FVector Heading=S.Rot.GetForwardVector();
    const float Lateral=float(Lip.Y-S.Pos.Y);
    const float Look=FMath::Clamp(6.f+Speed*.73f,12.f,59.f);
    const float HeadingError=FMath::Atan2(Lateral,Look)-float(FMath::Atan2(Heading.Y,Heading.X));
    C.Turn=FMath::Clamp(HeadingError*3.25f-float(S.Omega.Z)*.64f,-1.f,1.f);
    if (ToLip< -5.f)
    {
        C.Gas=1;
        C.Boost=true;
        return;
    }
    // The marked speed and ring positions use a neutral throttle from the
    // foot of the ramp. Reach that speed a little earlier, then coast up.
    const float Run=float(FJumpPark::ApproachX-S.Pos.X)-5.f;
    if (Run<=0) return;
    const float Target=FJumpPark::Speed(Lane)/3.6f*FMath::Sqrt(Rules.Gravity);
    const float Brake=FMath::Clamp(R.V.Grip*4.7f,3.5f,7.2f);
    const float Limit=BrakeLimit(Target,Run,Brake,27.f+1.23f*Speed);
    const float Error=Limit-Speed;
    if (Limit<=Target+.05f && FMath::Abs(Error)<1.f)
        AI.ApproachThrottle=FMath::Clamp(AI.ApproachThrottle+Error*Dt*1.65f,0.f,1.f);
    C.Gas=FMath::Clamp(AI.ApproachThrottle+.98f*Error,0.f,1.f);
    C.Brake=FMath::Clamp(-Error*.69f-C.Gas,0.f,1.f);
    AI.Boost=Error>(AI.Boost?1.45f:4.7f) && FMath::Abs(HeadingError)<.08f;
    C.Boost=AI.Boost;
}

static void FlyParafoil(FRacer& R,const FGate& Gate,const FVector& Exit,float Gravity,float Pace,int32 Index)
{
    const auto& S=R.S;
    auto& C=R.Input;
    const FVector To=Gate.P-S.Pos;
    const float Run=float(To.Size2D());
    const FVector Forward=S.Rot.GetForwardVector().GetSafeNormal2D();
    const FVector Next=Exit.GetSafeNormal2D();
    const float Blend=FMath::Clamp(Gate.Radius+17.f-Run,0.f,17.f);
    const float Spacing=FMath::Min(Gate.Radius*.52f,FMath::Abs(R.Lane)*2.f+(Index/2%3)*6.1f);
    const FVector Aim=To+Next*Blend+(FVector::UpVector^Next)*FMath::Sign(R.Lane)*Spacing;
    const float Angle=float(FMath::Atan2((Forward^Aim).Z,Forward|Aim));
    C.Turn=FMath::Clamp(Angle*2.15f-float(S.Omega.Z)*.86f,-1.f,1.f);
    // The toggles trade glide distance for precision. Aim a little above
    // the gate centre to leave room for the additional sink during turns.
    const float Slope=float(-To.Z-Gate.Radius*(.14f+.086f*(Index/2%3)))/FMath::Max(6.f,Run)/FMath::Sqrt(Gravity);
    const float Trim=FMath::Clamp((Slope-.4f)*10.f,-1.f,.88f);
    C.Gas=FMath::Clamp(-Trim+.36f*Pace,0.f,1.f);
    C.Brake=FMath::Clamp(Trim-.36f*Pace,0.f,1.f);
    C.Boost=Slope<.30f && Run>35.f && S.Boost>.18f && FMath::Abs(Angle)<.22f;
}

// Integrate signed heading change over two overlapping regions of the road.
// Near bends pull the target towards the apex. A later bend first opens up
// the approach. Opposing turns cancel in proportion to their arc, so linked
// corners do not switch the steering aim from one kerb to the other.
struct FCircuitBends
{
    float Near=0, Far=0, TurnSide=0, TurnAhead=500;
    void Add(float Ahead,float Look,float Curvature,float Run)
    {
        const float D=Ahead/Look;
        if (D>4.6f) return;
        const float Angle=Curvature*Run;
        Near+=Angle*FMath::Max(0.f,1.f-FMath::Abs(D-1.03f)*.91f);
        Far+=Angle*FMath::Max(0.f,1.f-FMath::Abs(D-3.06f)*.68f);
        if (TurnSide==0 && FMath::Abs(Curvature)>.00255f)
        {
            TurnSide=FMath::Sign(Curvature);
            TurnAhead=Ahead;
        }
    }
    void Apply(FPilotState& AI,float Width) const
    {
        AI.TurnSide=TurnSide;
        AI.TurnAhead=TurnAhead;
        const float Apex=FMath::Clamp(Near*6.5f,-1.f,1.f);
        const float Setup=FMath::Clamp(Far*4.2f,-1.f,1.f);
        const float Attack=AI.Style==EDriverStyle::Attacker?.76f:AI.Style==EDriverStyle::Defender?.68f:.62f;
        const float Open=AI.Style==EDriverStyle::Precision?.59f:AI.Style==EDriverStyle::Defender?.32f:.46f;
        AI.ApexOffset=Width*(Attack*Apex-Open*Setup*(1.f-FMath::Abs(Apex)));
    }
};

static void FollowRoad(const FSession& Game,FRacer& R,FPlan& P,float Look,float Pace,float Friction,bool Think)
{
    auto& AI=R.AI;
    const auto& Road=Game.Island.Roads[AI.Road];
    const int32 Segments=Road.Num()-1;
    const bool Loop=Road[0].Equals(Road.Last(),.1f);
    const bool Motocross=Game.CourseFor(R).Tag==TEXT("motocross");
    const bool Loose=Game.CourseFor(R).Group==EEvent::Rally || Game.CourseFor(R).Tag==TEXT("trailhead");
    const bool Trail=Loose && R.V.Pedals();
    P.Limit=FMath::Clamp(Game.Island.RoadWidths[AI.Road]*.5f-R.V.Width*.66f-1.f,1.f,6.4f);
    if (AI.Circuit)
    {
        // A soft, low-grip chassis takes longer to set on its outside
        // wheels. Keep a wider strip in reserve at the edge of the track.
        const float Reserve=FMath::Clamp((1.31f-R.V.Grip)*3.75f,0.f,1.f);
        P.Limit*=1.f-.27f*Reserve;
    }
    double Best=DBL_MAX;
    int32 Nearest=AI.Node;
    for (int32 I=AI.Node-4;I<=AI.Node+8;++I)
    {
        const int32 J=Loop?(I+Segments*2)%Segments:I;
        if (J<0 || J>=Segments) continue;
        const FVector A=FMath::ClosestPointOnSegment(R.S.Pos,Road[J],Road[J+1]);
        const double D=FVector::DistSquared(A,R.S.Pos);
        if (D<Best) {Best=D;Nearest=J;P.Centre=A;}
    }
    AI.Node=Nearest;
    P.Forward=(Road[Nearest+1]-Road[Nearest]).GetSafeNormal();
    P.Right=(FVector::UpVector^P.Forward).GetSafeNormal();
    // Leave lateral traction in reserve on loose surfaces. A descending
    // hairpin must be approached on the brakes before the camber changes.
    const float Brake=Loose?
        FMath::Max(2.f,FMath::Min(Friction*4.42f,R.V.Brake*6.f)+float(P.Forward.Z)*9.81f):
        FMath::Max(2.5f,FMath::Min(Friction*6.75f,R.V.Brake*9.25f)+float(P.Forward.Z)*7.4f);
    const float Horizon=FMath::Clamp(50.f+R.S.Speed*R.S.Speed/(2.f*Brake),AI.Circuit?FMath::Max(80.f,Look*4.6f):80.f,780.f);
    float Ahead=0;
    const float Reaction=AI.Circuit?(AI.Style==EDriverStyle::Attacker?.21f:AI.Style==EDriverStyle::Precision?.34f:.26f):.30f;
    const float Margin=Trail?4.5f+.16f*R.S.Speed:Loose?11.f+.48f*R.S.Speed:6.f+Reaction*R.S.Speed;
    const float Commitment=AI.Circuit?FMath::Clamp((Pace-.69f)*6.f,0.f,1.f):0;
    FCircuitBends Bends;
    float Limit=500, ApexOffset=0;
    bool HasAim=false;
    for (int32 Step=0;Step<FMath::Min(100,Segments);++Step)
    {
        int32 I=Nearest+Step;
        if (I>=Segments && !Loop) break;
        I%=Segments;
        const FVector A=Step?Road[I]:P.Centre;
        const FVector B=Road[I+1];
        const float Dist=float((B-A).Size());
        if (!HasAim && Ahead+Dist>=Look)
        {
            P.Aim=A+(B-A).GetSafeNormal()*(Look-Ahead);
            if (AI.Circuit) P.AimRight=(FVector::UpVector^(B-A)).GetSafeNormal();
            HasAim=true;
        }
        Ahead+=Dist;
        if (HasAim && !Think) break;
        if (I+1>=Segments && !Loop) break;
        const FVector C=Road[I+1==Segments?1:I+2];
        const FVector Incoming=B-Road[I], Outgoing=C-B;
        const double Product=Incoming.Size2D()*Outgoing.Size2D()*(C-Road[I]).Size2D();
        const float Curvature=Product>1.e-4?float(2.*(Incoming^Outgoing).Z/Product):0;
        if (AI.Circuit) Bends.Add(Ahead,Look,Curvature,Dist);
        // A convex crest unloads the suspension at v²/r. Reserve that much
        // vertical acceleration before budgeting any grip for a turn.
        const double First=Incoming.Size(), Second=Outgoing.Size();
        float Crest=First>.02 && Second>.02?float(FMath::Max(0.,
            (Incoming.Z/First-Outgoing.Z/Second)*2./(First+Second))):0;
        // A mountain bike can roll through the washboard and jump on a
        // straight. Keep speed in reserve where a crest leads into a turn.
        if (Trail) Crest*=FMath::Clamp((FMath::Abs(Curvature)-.017f)*12.f,0.f,.52f);
        // Carry momentum over the straight tabletop and rhythm jumps.
        // Keep the full crest penalty where steering demands tyre contact.
        if (Motocross && Crest>.0001f && FMath::Abs(Curvature)<.0016f)
        {
            Limit=FMath::Min(Limit,BrakeLimit(34.5f,Ahead,Brake,Margin));
        }
        else if (FMath::Abs(Curvature)+Crest>.0001f)
        {
            // The radius of the three-point circumcircle is an estimate of
            // the available apex. Brake for the tightest reachable bend.
            const float Radius=1.f/(FMath::Abs(Curvature)+Friction*Crest);
            const float Downforce=FMath::Min(.36f,Radius*Friction*R.V.Aero/R.V.Mass);
            const float Ceiling=Trail?.87f:Loose && Radius<84.f?.795f:.868f+.051f*Commitment;
            const float GripUse=Trail?.96f:.89f+.074f*Commitment;
            const float Apex=FMath::Sqrt(9.81f*Friction*Radius/(1.f-Downforce))*FMath::Min(GripUse*Pace,Ceiling);
            Limit=FMath::Min(Limit,BrakeLimit(Apex,Ahead,Brake,Margin));
            if (!AI.Circuit && Ahead<Look*2.4f)
            {
                const float Weight=FMath::Clamp(76.f/Radius,0.f,1.f);
                const float Arc=FMath::Clamp((1.47f-Ahead/Look)*1.4f,-.62f,1.f);
                const float Bias=FMath::Sign(Curvature)*Weight*Arc;
                if (FMath::Abs(Bias)>FMath::Abs(ApexOffset)) ApexOffset=Bias;
            }
        }
        if (Ahead>Horizon) break;
    }
    if (Think)
    {
        AI.SpeedLimit=Limit;
        if (AI.Circuit) Bends.Apply(AI,P.Limit);
        else AI.ApexOffset=ApexOffset*FMath::Min(P.Limit*.46f,Trail?.81f:2.1f);
    }
    if (!HasAim) {P.Aim=Road.Last();P.AimRight=P.Right;}
    P.Lane=R.Lane*.70f+AI.ApexOffset;
    if (AI.Circuit)
    {
        // Keep the grid columns separate until everyone has taken the start.
        const float Grid=FMath::Clamp((Game.Elapsed-(AI.Rolling?.58f:1.25f))*.78f,0.f,1.f);
        P.Lane=FMath::Lerp(Game.Racers.Num()>1?R.Lane:0.f,AI.ApexOffset,Grid);
    }
    P.Speed=FMath::Min(P.Speed,AI.SpeedLimit);
    P.KeepLane=AI.SpeedLimit<R.V.TopSpeed*.79f || FMath::Abs(AI.ApexOffset)>.35f;
    if (AI.Circuit && R.S.Speed>12.f)
    {
        // An outside car in a long, crowded corner may be displaced
        // beyond its passing lane. Leave enough tarmac to catch the car
        // before the lighter inside wheels reach the grass or a barrier.
        const float Y=float((R.S.Pos-P.Centre)|P.Right);
        const float Outward=FMath::Max(0.f,float(R.S.Vel|P.Right)*FMath::Sign(Y));
        const float Space=FMath::Min(P.Limit+1.5f,Game.Island.RoadWidths[AI.Road]*.5f-R.V.Width*.78f);
        const float Runout=FMath::Abs(Y)+Outward*.78f-Space;
        if (Runout>-1.6f && FMath::Abs(Y)>.62f*P.Limit)
        {
            const float Ease=FMath::Clamp((Runout+1.6f)*.35f,0.f,1.f);
            const float Recover=FMath::Max(R.S.Speed-1.f,AI.SpeedLimit*(1.f-.145f*Ease));
            P.Speed=FMath::Min(P.Speed,Recover);
            P.KeepLane=true;
        }
    }
    if (FMath::Abs((R.S.Pos-P.Centre)|P.Right)>Game.Island.RoadWidths[AI.Road]*.43f)
    {
        P.Speed=FMath::Min(P.Speed,29.f);
        P.KeepLane=true;
    }
}

static void Street(const FSession& Game,FRacer& R,FPlan& P,float Look,float Pace,float Friction)
{
    const auto& Route=Game.CourseFor(R);
    const auto& A=Route.Gates[R.Next-1];
    const auto& G=Route.Gates[R.Next];
    const bool Haul=Route.Tag==TEXT("haul");
    const float Length=float((G.P-A.P).Size());
    const float Left=FMath::Clamp(float((G.P-R.S.Pos)|P.Forward),0.f,Length);
    P.Limit=FMath::Clamp(G.Radius*.48f,1.f,5.3f);
    const float Brake=FMath::Min(Friction*6.98f,R.V.Brake*9.2f);
    const float Margin=Haul?14.f+R.S.Speed*.28f:9.f+R.S.Speed*.20f;
    float Remaining=Left;
    FVector In=P.Forward;
    int32 Index=R.Next;
    float Len=Length;
    for (int32 Depth=0;Depth<6;++Depth)
    {
        const int32 Next=Index+1<Route.Gates.Num()?Index+1:Route.Closed?1:0;
        if (!Next) break;
        const FGate& Bend=Route.Gates[Index];
        const FVector Span=Route.Gates[Next].P-Bend.P;
        const FVector Out=Span.GetSafeNormal();
        const double Angle=FMath::Acos(FMath::Clamp(In|Out,-1.,1.));
        // A portal reverses the chassis and momentum on crossing. Its exit
        // lane must stay out of both the steering and braking horizons.
        if (Route.TransferAt(Index)||(Angle>2.7 && Route.Tag==TEXT("rebound")))
        {
            if (!Depth)
            {
                P.Aim=Bend.P+In*(Look-Left);
                P.KeepLane=Left<2.f*Look;
            }
            break;
        }
        if (!Depth && Left<Look) P.Aim=Bend.P+Out*(Look-Left);
        if (Angle>.13)
        {
            float Radius=FMath::Max(8.f,FMath::Min(200.f,Len*.52f)/float(Angle));
            if (Angle>.96) Radius=FMath::Clamp(Bend.Radius*1.09f,10.f,19.f);
            const float Apex=Angle>2.7?6.f:FMath::Sqrt(9.81f*Friction*Radius)*.88f*Pace;
            P.Speed=FMath::Min(P.Speed,BrakeLimit(Apex,Remaining,Brake,Margin));
            if (!Depth)
            {
                const float Side=FMath::Sign(float((In^Out).Z));
                if (Left<64) P.KeepLane=true;
                if (Left<32) P.Lane*=Game.Opt.Collide?.70f:.34f;
                else if (Left<98 && Angle<2.7) P.Lane-=Side*1.12f;
            }
        }
        Index=Next;
        In=Out;
        Len=float(Span.Size());
        Remaining+=Len;
        if (Remaining>R.S.Speed*R.S.Speed/(2.f*Brake)+80) break;
    }
    if (Route.Mode==EMode::Duel || Route.Mode==EMode::Drag || Length<70) return;
    for (int32 I:{R.Next-1,R.Next})
    {
        if (I<1 || !Route.Gates.IsValidIndex(I+1)) continue;
        const auto& G0=Route.Gates[I-1];
        const auto& Bend=Route.Gates[I];
        const auto& G2=Route.Gates[I+1];
        if (FVector::DistSquared2D(R.S.Pos,Bend.P)>4900.) continue;
        const FVector Before=Bend.P-G0.P, After=G2.P-Bend.P;
        if (Before.Size2D()<70. || After.Size2D()<70. || FMath::Abs(Before.Z)+FMath::Abs(After.Z)>1.) continue;
        const FVector Approach=Before.GetSafeNormal2D(), Departure=After.GetSafeNormal2D();
        if (FMath::Abs(Approach|Departure)>.012) continue;
        auto& T=P.Turn;
        T.In=Approach;
        T.Out=Departure;
        T.Radius=FMath::Clamp(Game.GateRadius(Bend)*1.03f,10.f,16.1f);
        T.Pivot=Bend.P+(T.Out-T.In)*T.Radius;
        T.Along=T.Distance(R.S.Pos);
        if (T.Along> T.Length()+11.f) {T.Radius=0;continue;}
        P.Centre=T.At(T.Along,P.Forward);
        P.Right=FVector::UpVector^P.Forward;
        FVector Heading;
        P.Aim=T.At(T.Along+Look,Heading);
        P.Aim+=((FVector::UpVector^Heading)-P.Right)*R.AI.Lane;
        P.Limit=FMath::Min(P.Limit,3.62f);
        P.KeepLane=true;
        P.Lane=R.Lane*.82f;
        // The bogie cuts inside the cab's path. Open the turn on entry and
        // carry a wider line until both trailer axles pass the junction.
        if (Haul)
        {
            P.Lane=R.Lane-FMath::Sign(float((T.In^T.Out).Z))*.93f;
            // At full pace commit to the selected lane before the apex.
            if (Game.Opt.Skill>1)
            {
                P.Limit=FMath::Min(P.Limit,3.15f);
                R.AI.PassTime=0;
            }
        }
        const float Apex=FMath::Sqrt(9.81f*Friction*T.Radius)*.96f*Pace;
        if (T.Along<T.Length()*.76f)
            P.Speed=FMath::Min(P.Speed,BrakeLimit(Apex,-T.Along,Brake,R.S.Speed*.08f));
        break;
    }
}

// A curve immediately before a beam or jump can finish between gates. A chord
// through both gates cuts across the inside of the corner and carries the
// resulting side velocity onto the unguarded part. Follow the actual deck.
static void DeckLine(const FTrack& Track,FRacer& R,FPlan& P,float Look,float Pace,float Wet)
{
    const auto& Tiles=Track.Tiles;
    if (Tiles.Num()<2) return;
    auto& Node=R.AI.Node;
    const FVector Pos=R.S.Pos;
    const bool Search=!Tiles.IsValidIndex(Node) || FVector::DistSquared(Tiles[Node].P,Pos)>900.;
    const int32 Start=Search?0:FMath::Max(0,Node-3);
    const int32 End=Search?Tiles.Num()-1:FMath::Min(Tiles.Num()-1,Node+5);
    double Best=DBL_MAX;
    FVector Centre=Pos;
    for (int32 I=Start;I<End;++I)
    {
        const FVector Point=FMath::ClosestPointOnSegment(Pos,Tiles[I].P,Tiles[I+1].P);
        const double Gap=FVector::DistSquared(Pos,Point);
        if (Gap<Best) {Best=Gap; Node=I; Centre=Point;}
    }
    if (Best>529.) return;
    const bool Mixed=R.AI.MixedSurface;
    const float Horizon=Mixed?FMath::Clamp(R.S.Speed*8.f+41.f,130.f,520.f):
        FMath::Clamp(R.S.Speed*4.6f+26.f,87.f,221.f);
    float Ahead=0, Width=1000, CurveSpeed=500.f;
    float BrakeDistance=0, Surface=1;
    uint8 Material=0;
    const FTyreProfile Tyres(R.V);
    FVector Target=Centre,Right=Tiles[Node].Q.GetRightVector();
    // Hold a little cornering reserve through the exit. Applying full
    // power while the bank unwinds can unload the rear just before the
    // outside rail ends, even with the nose already pointed at the beam.
    const int32 Back=FMath::Max(0,Node-20);
    for (int32 I=Back;I<Tiles.Num()-1 && Ahead<Horizon;++I)
    {
        const auto& T=Tiles[I];
        const auto& B=Tiles[I+1];
        if (T.Gap || T.Guide>0)
        {
            if (I>=Node) break;
            CurveSpeed=500.f;
            continue;
        }
        if (!T.Guard && I>=Node) Width=FMath::Min(Width,T.Half);
        const FVector From=I==Node?Centre:T.P;
        const float Span=float(FVector::Dist(From,B.P));
        const FVector Across=T.Q.GetRightVector();
        const float Bend=float(B.Q.GetForwardVector()|Across);
        // Fit the next bend with the coefficient at its apex, then budget
        // braking on the actual approach. A strip of asphalt before ice
        // is worth a much longer braking zone than the same length of ice.
        if (Material!=T.Style.Material)
        {
            Material=T.Style.Material;
            const ESurface Road=T.Style.Surface();
            Surface=Material?FTyreProfile::Base(Road,Wet,Tyres.Rally)*
                FMath::Min(Tyres.Tread(Road,true),Tyres.Tread(Road,false)):1.f;
        }
        if (FMath::Abs(Bend)>.002f && T.Tube==0 && (Mixed || Ahead<149))
        {
            // On reverse camber some lateral grip is already spent climbing
            // the cross-slope. Brake before entering that section of the bend.
            const float Vertical=FMath::Clamp(float(T.Q.GetUpVector().Z),.1f,1.f);
            const float Bank=float(Across.Z)*FMath::Sign(Bend);
            const float Grip=FMath::Clamp(R.V.Grip, .67f,1.8f);
            // Leave a lean margin for a motorcycle to straighten before the jump.
            const bool Enclosed=!R.AI.HasBeam && T.Guard;
            const float Reserve=R.V.Kind==EKind::Bike && !R.AI.HasBeam?.72f:Enclosed?.97f:.82f;
            const float BankScale=Enclosed?(Material?.72f:.56f):1.f;
            const float Suction=Enclosed && R.V.Ability==TEXT("fan")?R.S.Rotor*R.S.Rotor*.46f:0.f;
            // Preserve lateral authority through an adverse bank. The
            // remaining slip at its exit can carry into the next surface.
            const float Tilt=Material?FMath::Max(Bank,0.f):0.f;
            const float Contact=Surface*(.74f+.26f*Surface)*(1.f-.64f*Tilt);
            const float Accel=FMath::Clamp(9.81f*((Reserve*Vertical+Suction)*Grip*Contact-Bank*BankScale),
                                          Material?1.2f:3.7f,17.f);
            const float Radius=float(FVector::Dist(T.P,B.P))*Vertical/FMath::Abs(Bend);
            const float Speed=FMath::Sqrt(Accel*Radius)*(.8f+.17f*Pace);
            const float Release=FMath::Max(0,Node-I-14)*.64f;
            CurveSpeed=FMath::Min(CurveSpeed,BrakeLimit(Speed+Release,BrakeDistance,Grip*6.f,8.f+R.S.Speed*.21f));
        }
        if (I<Node) continue;
        if (Ahead<Look && Span>.001f)
        {
            const float Blend=FMath::Min(1.f,(Look-Ahead)/Span);
            Target=FMath::Lerp(From,B.P,Blend);
            Right=B.Q.GetRightVector();
        }
        Ahead+=Span;
        BrakeDistance+=Span*Surface;
    }
    if (Width>=1000 && CurveSpeed>=500.f) return;
    P.Speed=FMath::Min(P.Speed,CurveSpeed);
    P.Centre=Centre;
    P.Aim=Target;
    P.Right=Right;
    P.Forward=Tiles[Node].Q.GetForwardVector();
    P.Beam=P.KeepLane=true;
    const float Margin=.53f+FMath::Min(.49f,R.S.Speed*.008f);
    P.Limit=FMath::Clamp(Width-.56f*R.V.Width-Margin,.14f,4.6f);
    // Keep a left and a right file where they fit. Steering both columns
    // onto the centre stripe used to put handlebars into one another.
    const float Lane=FMath::Min(P.Limit,FMath::Max(1.03f,R.V.Width*.67f+.26f));
    P.Lane=R.Lane<0?-Lane:Lane;
}

static void Stunt(const FSession& Game,FRacer& R,FPlan& P,float Look,float Left,float Pace,
                  const FVector& Exit,float Corner)
{
    const auto& Gates=Game.CourseFor(R).Gates;
    const auto& A=Gates[R.Next-1];
    const auto& G=Gates[R.Next];
    P.Right=G.Y();
    P.Limit=FMath::Clamp(G.Radius-R.V.Width*.65f-2.7f,.2f,4.6f);
    // Stunt gate radii extend two metres beyond each edge. Keep separate
    // lines on narrow beams without making an outside pass over open air.
    const float Width=FMath::Min(A.Radius,G.Radius)-2.f;
    if (Width<7.2f)
    {
        P.KeepLane=true;
        P.Limit=FMath::Min(P.Limit,FMath::Max(.35f,Width*.62f-R.V.Width*.5f));
        P.Lane*=.77f;
    }
    P.Aim=Left<Look?G.P+Exit*(Look-Left):G.P-P.Forward*(Left-Look);
    if (A.Fast || G.Fast)
    {
        P.Speed=FMath::Min(P.Speed,71.f*Pace);
        if (R.S.Surface==ESurface::Stunt || R.AI.MixedSurface)
        {
            const FVector Up=R.S.Rot.GetUpVector();
            const FVector Origin=R.S.Pos+Up*1.3;
            const auto H=Game.CourseFor(R).Tag==TEXT("inversion")?
                Game.Island.Probe(Origin,-Up,4.f):Game.Track.Probe(Origin,-Up,4.f);
            if (H.Hit)
            {
                // The chord between gates cuts through a vertical loop. Use
                // the contact frame instead, including on the inverted half.
                P.Forward=H.Tangent;
                P.Right=(H.Normal^H.Tangent).GetSafeNormal();
                P.Centre=R.S.Pos-P.Right*H.Offset;
                P.Aim=P.Centre+P.Forward*Look;
            }
        }
    }
    else if (Corner>.18f)
    {
        const float Radius=FMath::Max(24.f,float((G.P-A.P).Size())/Corner);
        P.Speed=FMath::Min(P.Speed,FMath::Sqrt(12.f*Radius)*.90f*Pace);
    }
    if (P.Limit<2.5f) P.Lane*=.18f;
    if (!A.Fast && !G.Fast)
        DeckLine(Game.Track,R,P,Look,Pace,Game.Rules.Wet);
}

// Project civilian traffic to the predicted meeting time. A crossing car may
// have cleared the road before we arrive, while an approaching one requires a
// much longer sight line than a car travelling in the same direction.
static void WatchTraffic(const FSession& Game,FRacer& R,const FPlan& P)
{
    struct FConflict {float X, Lane, Width, Time, Speed;};
    TArray<FConflict,TInlineAllocator<12>> Threats;
    const float Lane=float((R.S.Pos-P.Centre)|P.Right);
    const float Speed=R.S.Speed;
    auto& AI=R.AI;
    AI.AvoidSpeed=500;
    if (!P.KeepLane)
    {
        // Predict a kerbside collision without disturbing the real vehicle.
        const FVector Aim=P.Aim+P.Right*AI.Lane;
        const FVector Direction=(Aim-R.S.Pos).GetSafeNormal();
        for (float Look:{8.f,16.f,26.f})
        {
            if (Look>Speed*.95f+4.f) break;
            const FVector Test=R.S.Pos+Direction*Look+FVector::UpVector*.4f;
            // Stationary overlap query. Passing a live velocity would kick
            // loose props before the car actually reached them.
            FVector Position=Test, Velocity=FVector::ZeroVector;
            if (Game.Island.Resolve(Position,Velocity,R.V.Width*.56f,R.V.Height)
                && FVector::DistSquared2D(Test,Position)>.003)
            {
                Threats.Add({Look,float((Test-P.Centre)|P.Right),R.V.Width+1.f,Look/(Speed+1),0});
                break;
            }
        }
    }
    if (Game.EventTraffic && Game.CityTraffic)
    {
        Game.VisitTraffic([&](const FRacer& Civilian)
        {
            const FVector Delta=Civilian.S.Pos-R.S.Pos;
            const float X=float(Delta|P.Forward);
            if (X<=1 || X>195 || FMath::Abs(Delta.Z)>2.7f) return;
            const float Lead=float(Civilian.S.Vel|P.Forward);
            const float Meet=X/FMath::Max(1.f,Speed-Lead);
            if (Meet>1.86f && X>11) return;
            const float Y=Lane+float(Delta|P.Right)+float(Civilian.S.Vel|P.Right)*FMath::Min(1.8f,Meet);
            const float Width=.5f*(R.V.Width+Civilian.V.Width)+.24f+
                FMath::Abs(float(Civilian.S.Rot.GetForwardVector()|P.Right))*.36f*Civilian.V.Length;
            if (FMath::Abs(Y)<P.Limit+Width) Threats.Add({X,Y,Width,Meet,Lead});
        });
    }
    if (Threats.IsEmpty()) return;
    bool Danger=false;
    const float Intended=AI.PassTime>0?AI.PassLane:P.Lane;
    for (const auto& T:Threats)
    {
        if (FMath::Min(FMath::Abs(T.Lane-Lane),FMath::Abs(T.Lane-Intended))<T.Width+.3f)
            Danger=true;
    }
    if (!Danger) return;
    float Best=1.e8f;
    for (float Candidate:{0.f,-4.4f,4.4f,Intended,AI.AvoidLane})
    {
        if (FMath::Abs(Candidate)>P.Limit) continue;
        float Cost=FMath::Abs(Candidate-Lane)+.4f*FMath::Abs(Candidate-Intended);
        if (AI.AvoidTime>0) Cost+=FMath::Abs(AI.AvoidLane-Candidate);
        for (const auto& T:Threats)
        {
            const float Clearance=FMath::Abs(T.Lane-Candidate)-T.Width;
            if (Clearance<0) Cost+=60.f/(T.Time+.18f)-Clearance*8;
        }
        for (const FRacer& O:Game.Racers)
        {
            if (!Rival(Game,R,O)) continue;
            const FVector Rel=O.S.Pos-R.S.Pos;
            if (FMath::Abs(Rel|P.Forward)<14 &&
                FMath::Abs(float(Rel|P.Right)+Lane-Candidate)<.53f*(R.V.Width+O.V.Width))
                Cost+=46;
        }
        if (Cost<Best) {Best=Cost;AI.AvoidLane=Candidate;}
    }
    AI.AvoidTime=.65f;
    for (const auto& T:Threats)
    {
        if (T.Speed<0 || FMath::Abs(T.Lane-AI.AvoidLane)>=T.Width) continue;
        AI.AvoidSpeed=FMath::Min(AI.AvoidSpeed,BrakeLimit(T.Speed,T.X,7.f,7.f));
    }
}

// Windmills rotate in the vertical plane. Project the vehicle into the
// blade frame at arrival. Most of the time a car can stay in its lane,
// particularly when the far tip is safely above the roadway.
static void Windmill(const FSession& Game,FRacer& R,const FPlan& P,const FObstacle& H,float Approach)
{
    const FVector Right=H.Base.GetRightVector(), Up=H.Base.GetUpVector();
    const FVector Forward=H.Base.GetForwardVector();
    const float Along=float((H.P-R.S.Pos)|Forward);
    const float Actual=float(R.S.Vel|Forward);
    if (Along<-.75f || Along>R.S.Speed*2.35f+14.f || Actual<4.f) return;
    const float Speed=FMath::Max(6.f,Approach);
    const float Eta=Along/Speed;
    const FVector Base=Game.Track.Tiles[H.Tile].P;
    const float Side=float((R.S.Pos-Base)|Right);
    const float Height=float((Base-H.P)|Up)+R.V.Height*.46f;
    const float Half=R.V.Width*.5f;
    const float Edge=FMath::Max(.25f,H.Width-Half-1.48f);
    const float Aim=FMath::Clamp(P.Lane,-Edge,Edge);
    const float Radius=FMath::Clamp(.47f*R.V.Width,.38f,2.5f);
    const float Span=(float(H.Half.X)+Radius)/Speed+.024f+.046f*Eta;
    const float Want=Radius+.43f;
    auto& AI=R.AI;
    const bool Chosen=AI.TrapTile==H.Tile && AI.AvoidTime>0;
    const float Projected=Side+float(R.S.Vel|Right)*FMath::Min(.34f,Eta*.5f);
    const float Available=FMath::Clamp(Eta*Eta*3.6f,.1f,14.f);
    float Best=1.e6f, Target=Aim;
    for (int32 I=-12;I<=12;++I)
    {
        const float Lane=I==0?Aim:FMath::Clamp(Aim+I*1.16f,-Edge,Edge);
        if (FMath::Abs(Lane-Projected)>Available+1.1f && I!=0) continue;
        float Safety=Want;
        for (int32 K=-2;K<=2;++K)
        {
            float Sine,Cosine;
            FMath::SinCos(&Sine,&Cosine,1.42f*(H.T+Eta+K*Span*.5f)+H.Phase);
            const float Y=FMath::Max(0.f,FMath::Abs(Lane*Cosine+Height*Sine)-float(H.Half.Y));
            const float Z=FMath::Max(0.f,FMath::Abs(Height*Cosine-Lane*Sine)-float(H.Half.Z));
            Safety=FMath::Min(Safety,FMath::Sqrt(Y*Y+Z*Z));
        }
        float Cost=(Want-Safety)*32.f+FMath::Abs(Lane-Aim)+FMath::Abs(Lane-Projected)*.72f;
        if (Chosen) Cost+=FMath::Abs(Lane-AI.AvoidLane)*1.9f;
        if (Lane*Aim<0) Cost+=4.f;
        if (Cost>=Best) continue;
        if (Game.Opt.Collide)
        {
            for (const auto& Other:Game.Racers)
            {
                if (!Rival(Game,R,Other)) continue;
                const FVector Delta=Other.S.Pos-R.S.Pos;
                if (FMath::Abs((Delta|Forward)+Eta*((Other.S.Vel-R.S.Vel)|Forward))>R.V.Length+3.) continue;
                const float Neighbour=Side+float(Delta|Right);
                if (FMath::Abs(Neighbour-Lane)<Half+Other.V.Width*.5f+.35f) Cost+=14.f;
            }
        }
        if (Cost<Best) {Best=Cost; Target=Lane;}
    }
    AI.TrapTile=H.Tile;
    AI.AvoidLane=Chosen && Eta<.39f?AI.AvoidLane:Target;
    AI.AvoidSpeed=500;
    AI.AvoidTime=.14f;
}

// Plan the entry speed before any lane change. Alternating blocks need only
// a small steering arc, whereas a sweeper can travel across the entire deck.
static void WatchObstacles(const FSession& Game,FRacer& R,const FPlan& P)
{
    auto& AI=R.AI;
    const auto& Track=Game.Track;
    const float Speed=R.S.Speed;
    const FObstacle *First=nullptr,*Bridge=nullptr,*Zone=nullptr;
    bool OnBridge=false;
    float Ahead=340.f, Entry=330.f, ZoneDistance=FMath::Clamp(Speed*2.12f+31.f,52.f,184.f);
    const float Half=R.V.Width*.5f;
    AI.TrapSpeed=500;
    for (const FObstacle& H:Track.Obstacles)
    {
        if (H.Kind==ETrap::Gantry) continue;
        if (H.Kind==ETrap::Zone)
        {
            // Painted zones only affect the vehicle inside their footprint.
            // Never let one obscure the next solid obstacle or panel trigger.
            if (H.Prop!=EProp::Jet && H.Prop!=EProp::Boost &&
                !(H.Prop==EProp::Refill && R.S.Boost<.82f) &&
                !(H.Prop==EProp::Repair && R.S.Damage>.12f)) continue;
            const FVector Delta=H.P-R.S.Pos;
            const float D=float(Delta|P.Forward);
            // Start steering toward the next obstacle a fraction before
            // leaving a blower. Tyre force takes time to change the path.
            const float Release=H.Prop==EProp::Jet?.34f*Speed:0.f;
            if (D<Release-H.Half.X || D>ZoneDistance || FMath::Abs(Delta|P.Right)>H.Width*1.7 ||
                FMath::Abs(Delta|H.Base.GetUpVector())>4.5 || !Track.Tiles.IsValidIndex(H.Tile) ||
                (Track.Tiles[H.Tile].Q.GetForwardVector()|P.Forward)<.83) continue;
            ZoneDistance=D;
            Zone=&H;
            continue;
        }
        if (H.Kind==ETrap::Fall)
        {
            // Spot the first panel of a continuous run, even after it fell.
            const FVector Local=H.Base.UnrotateVector(H.Origin-R.S.Pos);
            if (Local.X<H.Half.X && Local.X>-H.Half.X-.5*R.V.Length && FMath::Abs(Local.Y)<H.Width && FMath::Abs(Local.Z)<4)
                OnBridge=true;
            if (H.T<0 || (H.Tile>0 && Track.Tiles[H.Tile-1].Trap==ETrap::Fall)) continue;
            const float Distance=FMath::Sqrt(float(Local.X*Local.X+Local.Z*Local.Z));
            if (Local.X>0 && Distance<Entry && FMath::Abs(Local.Y)<H.Width*2 &&
                FMath::Abs(Local.Z)<H.Width*2+Distance*.42 && (H.Base.GetForwardVector()|P.Forward)>.7)
            {
                Bridge=&H;
                Entry=Distance;
            }
            continue;
        }
        const FVector To=H.P-R.S.Pos;
        const float D=float(To|P.Forward);
        if (D<-.6f || D>Ahead || FMath::Abs(To|H.Base.GetRightVector())>H.Width*1.8 ||
            FMath::Abs(To|H.Base.GetUpVector())>H.Width) continue;
        Ahead=D;
        First=&H;
    }
    if (Bridge && !OnBridge && Entry<Speed*5.f+30.f)
    {
        // A following car needs the next cycle if it cannot stay with the
        // leader. Estimate when the leader will hit the trigger, since waiting
        // for a visible hole leaves too little stopping distance at race pace.
        auto Eta=[](float Distance,float Velocity,float Accel)
        {
            const float Final=FMath::Sqrt(Velocity*Velocity+2*FMath::Clamp(Accel,0.f,9.f)*FMath::Max(0.f,Distance));
            return 2*Distance/(Velocity+Final);
        };
        const float Gap=FMath::Max(.01f,Entry-float(Bridge->Half.X)-1.f);
        const float Arrival=Eta(Gap,FMath::Max(8.f,Speed),R.S.Accel);
        TArray<float,TInlineAllocator<16>> Queue;
        for (const FRacer& Other:Game.Racers)
        {
            if (!Rival(Game,R,Other)) continue;
            const FVector Local=Bridge->Base.UnrotateVector(Bridge->Origin-Other.S.Pos);
            if (Local.X<0 || Local.X>Entry-3 || FMath::Abs(Local.Y)>Bridge->Width*2 ||
                FMath::Abs(Local.Z)>Bridge->Width*2+Entry*.42 || (Other.S.Vel|Bridge->Base.GetForwardVector())<0) continue;
            const float D=FMath::Sqrt(float(Local.X*Local.X+Local.Z*Local.Z));
            const float Time=Eta(FMath::Max(.01f,D-float(Bridge->Half.X)-1),FMath::Max(8.f,Other.S.Speed),Other.S.Accel);
            if (Time<Arrival) Queue.Add(Time);
        }
        // A large field can take several cycles to cross. The deck drops
        // after .76 seconds and returns at 3.11. Leave a wheelbase of margin
        // and account for those who will trigger the next cycle ahead of us.
        Queue.Sort();
        // Beyond the first pair, allow for cars slowing each other down
        // at the entrance. Once past the braking point use the remaining
        // deck time instead of locking up on the first panel.
        const float Margin=.63f-FMath::Clamp((Queue.Num()-2)*.05f,0.f,.18f);
        float Trigger=Bridge->T>0?-Bridge->T:Queue.IsEmpty()?Arrival:Queue[0];
        for (const float Time:Queue)
            if (Time>Trigger+Margin) Trigger=FMath::Max(Trigger+3.29f,Time);
        const bool Committed=Gap<Speed*(Speed*.044f+.16f);
        const float Window=Committed?.72f:Margin;
        const float Wait=Arrival>Trigger+Window?Trigger+3.29f:Trigger;
        if (Wait>Arrival+.03f)
        {
            const float Approach=FMath::Max(.05f,Gap-.45f*R.V.Wheelbase);
            const float Cruise=Approach/Wait;
            // Include the distance spent slowing to cruise at about 8 m/s².
            const float Excess=FMath::Max(0.f,Speed-Cruise);
            const float Delta=Excess*Excess/(16.f*Wait);
            AI.TrapSpeed=FMath::Max(0.f,Cruise-Delta);
        }
    }
    if (Zone && ZoneDistance<Ahead &&
        (Zone->Prop==EProp::Jet || Ahead-ZoneDistance>Speed*.95f+14.f))
    {
        const auto& Tile=Track.Tiles[Zone->Tile];
        const FVector Right=Tile.Q.GetRightVector();
        const float Middle=float((Zone->P-Tile.P)|Right);
        const float Edge=FMath::Max(0.f,Zone->Width-Half-1.7f);
        const float Across=float(Zone->Base.GetRightVector()|Right);
        const float Extent=float(FMath::Abs(Across)*Zone->Half.Y+
            FMath::Abs(Zone->Base.GetForwardVector()|Right)*Zone->Half.X);
        float Target=Middle;
        if (Zone->Prop==EProp::Jet)
        {
            // Take separate edges where space allows. When the whole road
            // is exposed start upwind, leaving room to drift down the deck.
            const float Upwind=Zone->Rate*Across>=0?-1.f:1.f;
            const float Side=R.Lane<0?-1.f:1.f;
            Target+=Side*(Extent+1.27f);
            if (Target*Side>Edge+.38f) Target=Upwind*(Edge-(Side==Upwind?0.f:R.V.Width+1.f));
        }
        else
        {
            // Keep parallel lines through a wide boost or service strip.
            const float Space=FMath::Max(0.f,Extent-.68f);
            Target+=FMath::Clamp(R.Lane,-Space,Space);
        }
        AI.AvoidLane=FMath::Clamp(Target,-Edge,Edge);
        AI.AvoidTime=.21f;
        AI.AvoidSpeed=500;
        AI.TrapTile=-1;
        return;
    }
    if (!First) { AI.TrapTile=-1; return; }
    const float Offset=float((First->P-Track.Tiles[First->Tile].P)|First->Base.GetRightVector());
    const bool Slalom=First->Kind==ETrap::Block && FMath::Abs(Offset)>.1f;
    if (Slalom)
    {
        float Spacing=110;
        for (const FObstacle& H:Track.Obstacles)
        {
            if (H.Kind!=ETrap::Block || &H==First) continue;
            Spacing=FMath::Min(Spacing,float(FVector::Dist(First->P,H.P)));
        }
        const float Arc=FMath::Clamp(Spacing*.51f,10.f,47.f);
        AI.TrapSpeed=FMath::Min(AI.TrapSpeed,BrakeLimit(Arc,Ahead,8.f,14.f));
    }
    const float Approach=Speed+FMath::Clamp(R.S.Accel*.66f,-3.5f,5.2f);
    if (First->Kind==ETrap::Fan)
    {
        Windmill(Game,R,P,*First,Approach);
        return;
    }
    const bool Rotor=First->Kind==ETrap::Rotor;
    const float Rate=1.92f*FMath::Abs(First->Rate);
    const float Reach=First->Width-Half-1.15f;
    const bool Outside=Rotor && FMath::Abs(Offset)+First->Half.Y+Half+.7f<Reach;
    if (Rotor && !Outside && Rate>.05f && Ahead<Speed*2.9f+27.f)
    {
        // Cross while the long arm points along the road. Both halves of
        // a revolution are usable. Reserve a window early enough to coast.
        if (AI.TrapTile!=First->Tile || AI.Crossing<First->T-.2f)
        {
            const float Eta=Ahead/FMath::Max(10.f,Approach);
            const float Spin=Rate*(First->T+Eta)+FMath::Sign(First->Rate)*First->Phase;
            const float Phase=Spin-UE_PI*FMath::FloorToFloat(Spin/UE_PI);
            const float Delay=Phase>1.27f && Phase<1.86f?0.f:FMath::Fmod(1.56f-Phase+UE_PI,UE_PI)/Rate;
            AI.Crossing=First->T+Eta+Delay;
            AI.TrapTile=First->Tile;
        }
        const float Remaining=AI.Crossing-First->T;
        if (Remaining>.09f) AI.TrapSpeed=FMath::Min(AI.TrapSpeed,FMath::Max(8.f,Ahead/Remaining));
    }
    float Escape=Track.Avoid(R.S.Pos,P.Forward,Approach,Half);
    if (FMath::Abs(Escape)<.01f) return;
    if (Slalom)
    {
        const float Clearance=FMath::Max(2.1f,float(First->Half.Y)+Half+1.f-FMath::Abs(Offset));
        const float MinClear=float(First->Half.Y)+Half+1.2f-FMath::Abs(Offset);
        const float Lane=First->Prop==EProp::Count?0.f:FMath::Sign(Escape)*R.Lane*.73f;
        Escape=FMath::Sign(Escape)*FMath::Min(FMath::Max(Clearance+Lane,MinClear),FMath::Abs(Escape));
    }
    else if (Rotor && !Outside)
    {
        // On the trailing half the arm is moving with the car. A late
        // arrival can brush past instead of taking a head-on strike.
        const float Trailing=First->Rate<0?1.f:-1.f;
        const float Lane=R.Lane*Trailing<0?R.V.Width+1.14f:0.f;
        Escape=Trailing*FMath::Max(Half+1.5f,Reach-.76f-Lane);
    }
    else if (First->Kind==ETrap::Block || Rotor)
        Escape=(R.Lane<0?-1.f:1.f)*(Outside?Reach-.96f:FMath::Abs(Escape));
    else if (First->Kind==ETrap::Swing && First->Arm>0)
    {
        const FVector Right=First->Base.GetRightVector();
        const float Pivot=float((First->Origin-Track.Tiles[First->Tile].P)|Right);
        const float Eta=Ahead/FMath::Max(8.f,Approach);
        const double Angle=First->SwingAngle(First->T+Eta);
        const float Sin=float(FMath::Sin(Angle)), Cos=float(FMath::Cos(Angle));
        const float Lateral=Pivot+First->Arm*Sin;
        const float Clear=Half+1.3f+float(First->Half.Y*Cos+First->Half.Z*FMath::Abs(Sin));
        const float Lift=First->Arm*(1.f-Cos)-float(First->Half.Y)*FMath::Abs(Sin);
        if (Lift>R.V.Height+.65f || FMath::Abs(Lateral-R.Lane)>Clear+1.f)
            Escape=R.Lane;
        else
        {
            const float Side=Lateral>0?-1.f:1.f;
            const float Lane=FMath::Clamp(R.Lane,-2.5f,2.5f);
            Escape=Side*FMath::Min(Reach,FMath::Max(Clear+1.7f-FMath::Abs(Lateral),2.1f)+Side*Lane*.71f);
        }
        if (AI.TrapTile==First->Tile && AI.AvoidTime>0 && Eta<.46f) Escape=AI.AvoidLane;
    }
    else if (First->Kind==ETrap::Slide && Game.Opt.Collide && Game.Racers.Num()>1)
    {
        const float Eta=Ahead/FMath::Max(8.f,Approach);
        const float Arm=First->Width-float(First->Half.Y)-1.f;
        const float Projected=Arm*FMath::Sin(1.57f*(First->T+Eta)+First->Phase);
        const float Side=AI.TrapTile==First->Tile && AI.AvoidTime>0 && Eta<1.05f?
            FMath::Sign(AI.AvoidLane):FMath::Sign(Escape);
        Escape=Side*FMath::Clamp(Half+float(First->Half.Y)+Side*Projected+1.86f,2.f,FMath::Max(2.f,Reach));
    }
    else if (AI.TrapTile==First->Tile && AI.AvoidTime>0 && Ahead<Speed*1.06f)
        Escape=AI.AvoidLane;
    // Preserve the two columns through the opening. Both columns should
    // sweep the same distance sideways, even when the safe side alternates.
    if ((Slalom || First->Kind==ETrap::Slide) && First->Prop==EProp::Count &&
        R.Lane*Escape>0 && Game.Opt.Collide && Game.Racers.Num()>1)
        Escape=FMath::Sign(Escape)*FMath::Min(Reach,FMath::Abs(Escape)+R.V.Width+1.4f);
    AI.TrapTile=First->Tile;
    AI.AvoidLane=Escape;
    AI.AvoidTime=.26f;
    AI.AvoidSpeed=500;
}

// Measure a rival in its own section of the road. On a sweeping corner
// the bend itself can put a car one or two apparent lanes to the side
// even while it is heading directly for the same patch of tarmac.
static void ProjectRival(const FSession& Game,const FRacer& R,const FRacer& Other,const FPlan& P,
                         float Lane,FVector& Direction,float& Along,float& Across)
{
    const auto& Road=Game.Island.Roads[R.AI.Road];
    const int32 Count=Road.Num()-1;
    int32 Segment=Other.AI.Node;
    if (Other.AI.Road!=R.AI.Road || Segment<0 || Segment>=Count)
    {
        // A human driver has no planner. Only search the local stretch,
        // so a grid at a crossing does not project onto a different road.
        double Best=DBL_MAX;
        for (int32 I=-10;I<=27;++I)
        {
            const int32 J=(R.AI.Node+I+Count*4)%Count;
            const double Distance=FMath::PointDistToSegmentSquared(Other.S.Pos,Road[J],Road[J+1]);
            if (Distance<Best) {Best=Distance;Segment=J;}
        }
    }
    const FVector Fwd=(Road[Segment+1]-Road[Segment]).GetSafeNormal();
    const float Cos=float(P.Forward|Fwd);
    if (Cos<.15f) return;
    Direction=Fwd;
    const FVector Chord=(P.Forward+Fwd).GetSafeNormal();
    Along=float((Other.S.Pos-R.S.Pos)|Chord)*(1.f+.083f*(1.f-Cos));
    Across=float((Other.S.Pos-Road[Segment])|(FVector::UpVector^Fwd).GetSafeNormal())-Lane;
}

// Predict the space needed by a passing car and the rivals closing on it.
// On a bend two cars can be level when their front wheels are several metres
// apart along the racing line, so preserve the occupied side until clear.
static void Pack(const FSession& Game,FRacer& R,const FPlan& P)
{
    struct FOther
    {
        float X,Y,FutureY,Speed,Length,Width;
    };
    TArray<FOther,TInlineAllocator<16>> Near;
    auto& AI=R.AI;
    AI.FollowingSpeed=500;
    const float Lane=float((R.S.Pos-P.Centre)|P.Right);
    const float Speed=R.S.Speed;
    const float SideSpeed=float(R.S.Vel|P.Right);
    const bool Haul=Game.CourseFor(R).Tag==TEXT("haul");
    const bool Circuit=AI.Circuit;
    const bool Attacker=Circuit && AI.Style==EDriverStyle::Attacker;
    const bool Defender=Circuit && AI.Style==EDriverStyle::Defender;
    const bool Precision=Circuit && AI.Style==EDriverStyle::Precision;
    const bool Launch=Circuit && Game.Elapsed<(AI.Rolling?.80f:1.46f);
    const float Horizon=FMath::Clamp(15.f+Speed*.81f,21.f,89.f)+(Haul?13.f:0.f);
    const bool Reserve=Game.Opt.Skill>0 && R.S.Boost>.32f && Speed>3.5f && P.Speed>Speed+9;
    const bool Sweeping=Circuit?FMath::Abs(Lane)<P.Limit+.85f &&
        P.Limit>3.6f && AI.SpeedLimit>(Attacker?23.f:29.f) && Speed<AI.SpeedLimit+.36f &&
        FMath::Abs(R.S.Slip)<6.f && FMath::Abs(R.S.Lateral)<R.V.Grip*(Attacker?9.2f:8.2f):
        AI.Road>=0 && P.Limit>=4.65f && FMath::Abs(AI.ApexOffset)<.72f && AI.SpeedLimit>31.f && Speed<AI.SpeedLimit+1.f;
    float Lower=-P.Limit, Upper=P.Limit;
    int32 Target=INDEX_NONE;
    float Soonest=Attacker?4.85f:Precision?3.2f:4.f;
    bool Pursued=false, Occupied=false;
    for (const auto& O:Game.Racers)
    {
        if (!Rival(Game,R,O) || O.Grace>0) continue;
        const FVector Delta=O.S.Pos-R.S.Pos;
        if (Delta.SizeSquared()>Horizon*Horizon || FMath::Abs(Delta.Z)>6.) continue;
        float X=float(Delta|P.Forward), Y=float(Delta|P.Right);
        FVector Direction=P.Forward;
        if (Circuit) ProjectRival(Game,R,O,P,Lane,Direction,X,Y);
        else if (P.Turn.Radius>0)
        {
            const float Along=P.Turn.Distance(O.S.Pos);
            X=Along-P.Turn.Along;
            const FVector Other=P.Turn.At(Along,Direction);
            Y=float((O.S.Pos-Other)|(FVector::UpVector^Direction))-Lane;
        }
        if (X<(Circuit?-32.f:-19.f) || FMath::Abs(Y)>P.Limit*2.f+3.f) continue;
        const float Along=float(O.S.Vel|Direction);
        if (Along< -4) continue;
        // Include the full overhang beyond the tractor's rear bumper and
        // extra space for the swinging rear corner during a pass.
        const float TailExtra=Haul?7.76f+(O.V.Wheelbase-O.V.Length)*.5f:0.f;
        const float Length=(R.V.Length+O.V.Length)*.5f+TailExtra;
        const float Width=(R.V.Width+O.V.Width)*.53f+(Haul?.84f:.38f);
        const float Lead=FMath::Max(0.f,Along);
        const float Closing=Speed-Lead;
        const float Lateral=float(O.S.Vel|(FVector::UpVector^Direction));
        const float Projected=FMath::Clamp(Lateral*(Circuit?.29f:P.KeepLane?.17f:.38f),-1.27f,1.27f);
        const float Future=Lane+Y+Projected;
        Near.Add({X,Lane+Y,Future,Lead,Length,Width});
        // No merging across a car alongside or approaching from behind.
        const float Tail=Length+(Circuit?2.66f:1.7f)+FMath::Clamp(-Closing*.82f,0.f,9.f);
        if (Circuit && X< -Tail-2 && X>-(Defender?31.f:23.f) && Closing<(Defender?.7f:-.53f))
            Pursued=true;
        const float Nose=Length+(Circuit?2.7f+FMath::Clamp(Closing*.61f,0.f,5.5f):1.55f);
        if (X> -Tail && X<Nose && FMath::Abs(Y)>.77f)
        {
            Occupied=true;
            // A pair of drivers can simultaneously decide the middle
            // is free. Divide that gap in two and allow for both cars'
            // existing lateral velocity before committing to a merge.
            const float Approach=FMath::Clamp((SideSpeed-Lateral)*FMath::Sign(Y),0.f,8.f);
            const float Clearance=Width+(Circuit?.28f+Approach*.18f:0.f);
            const float Offset=Y-FMath::Sign(Y)*Clearance;
            const float Edge=Lane+Offset*(Circuit && Offset*Y>0?.50f:1.f);
            if (Y>0) Upper=FMath::Min(Upper,Edge);
            else Lower=FMath::Max(Lower,Edge);
        }
        const bool Attack=Closing> -1.4f && X<Length+13.f && (Reserve || P.Speed>Lead+1.35f);
        if (Launch || (P.KeepLane && !Sweeping) || P.Limit<2.7f || X<(Circuit?Length:2.f) ||
            (!Attack && Closing<.32f && X>Length+4.f)) continue;
        if (FMath::Abs(Y)>Width+.68f && FMath::Abs(Future-P.Lane)>Width) continue;
        const float Time=(X-Length)/FMath::Max(2.1f,Closing+2.1f);
        if (Time<Soonest) {Soonest=Time;Target=Near.Num()-1;}
    }
    Lower=FMath::Clamp(Lower,-P.Limit,P.Limit);
    Upper=FMath::Clamp(Upper,-P.Limit,P.Limit);
    if (Lower>Upper) Lower=Upper=FMath::Clamp(Lane,-P.Limit,P.Limit);
    // Cover the inside once on approach. Leave an escape lane and never
    // change course in response to a challenger already within overlap.
    if (Circuit && Pursued && !Occupied && AI.TurnSide!=0 && AI.DefendCooldown<=0 &&
        AI.PassTime<=0 && AI.AvoidTime<=0 && Target==INDEX_NONE && Game.Opt.Skill>0 &&
        P.Limit>=3.55f && Speed>17.f && AI.TurnAhead>Speed*.81f && AI.TurnAhead<Speed*2.4f)
    {
        const float Inside=AI.TurnSide*FMath::Min(P.Limit-R.V.Width-1.f,P.Limit*(Defender?.51f:.32f));
        if (AI.TurnSide*(Inside-Lane)>.68f)
        {
            AI.DefendLane=Inside;
            AI.DefendTime=AI.TurnAhead/Speed+.53f;
            AI.DefendCooldown=AI.DefendTime+(Defender?3.1f:6.4f);
        }
    }
    if (Target!=INDEX_NONE)
    {
        const auto& Lead=Near[Target];
        float Best=1.e6f, Selected=AI.PassLane;
        const float Space=Lead.Width+(Circuit?.68f:.35f);
        // A late switch around the outside consumes the same front tyre
        // reserve that is needed for turn-in. Plan an outside pass closer
        // to the middle, or follow until the exit if there is no space.
        const bool Bend=Circuit && AI.TurnSide!=0 && AI.TurnAhead<Speed*1.72f;
        const float Outside=Bend?FMath::Max(2.35f,P.Limit*.63f):P.Limit;
        for (float Candidate:{Lead.FutureY-Space,Lead.FutureY+Space,
                             AI.PassLane,0.f,-P.Limit,P.Limit})
        {
            if (Bend && AI.TurnSide*Candidate< -Outside) Candidate=-AI.TurnSide*Outside;
            if (Candidate<Lower || Candidate>Upper || FMath::Abs(Candidate-Lead.FutureY)<Lead.Width) continue;
            if (Circuit && AI.PassTime>.45f && AI.PassLane*Candidate<-.45f && FMath::Abs(Lane-Candidate)>3.4f) continue;
            float Cost=FMath::Abs(Lane-Candidate)+.36f*FMath::Abs(P.Lane-Candidate);
            if (Circuit && AI.TurnSide!=0)
                Cost-=AI.TurnSide*Candidate*(Attacker?.41f:Precision?-.12f:.15f);
            if (AI.PassTime>0) Cost+=1.6f*FMath::Abs(Candidate-AI.PassLane);
            for (const auto& O:Near)
            {
                const float Closing=Speed-O.Speed;
                if (O.X-Closing*.94f< -O.Length-1.5f || O.X>Lead.X+O.Length+9) continue;
                const float Now=FMath::Abs(O.Y-Candidate), Later=FMath::Abs(O.FutureY-Candidate);
                if (FMath::Min(Now,Later)<O.Width) {Cost=1.e5f;break;}
            }
            if (Cost<Best) {Best=Cost;Selected=Candidate;}
        }
        if (Best<1.e3f)
        {
            AI.PassLane=Selected;
            AI.PassTime=Attacker?2.04f:1.65f;
            AI.DefendTime=0;
        }
    }
    // A car in the next lane needs lateral room, not braking. If a pass is
    // available, allow closing speed only if the gap lasts through turn-in.
    const float Wanted=AI.PassTime>0?AI.PassLane:AI.DefendTime>0?AI.DefendLane:P.Lane;
    const float Goal=FMath::Clamp(Wanted,Lower,Upper);
    if (FMath::Abs(Goal-Wanted)>.02f)
    {
        AI.PassLane=Goal;
        AI.PassTime=FMath::Max(AI.PassTime,.57f);
        AI.DefendTime=0;
    }
    for (const auto& O:Near)
    {
        if (O.X<1.f || O.X>Horizon) continue;
        const float Now=FMath::Abs(O.Y-Lane);
        const float Future=FMath::Abs(O.FutureY-Goal);
        if (Now>O.Width && Future>O.Width) continue;
        const bool Passing=Future>O.Width && AI.PassTime>0;
        const float Room=O.X-O.Length;
        const float Margin=(Passing?(Circuit?.82f:.45f):1.12f+Speed*(Precision?.061f:.047f))+(Haul?.94f:0.f);
        const float Delta=Room>Margin?(Room-Margin)*(Passing?1.21f:.81f):(Room-Margin)*1.35f;
        const float Limit=O.Speed+FMath::Max(-8.f,Delta);
        if (Limit>=P.Speed || (Room>Margin && Limit>Speed+4.5f)) continue;
        AI.FollowingSpeed=FMath::Min(AI.FollowingSpeed,FMath::Max(0.f,Limit));
    }
}

static void Racecraft(const FSession& Game,FRacer& R,FPlan& P,float Dt,bool Think)
{
    auto& AI=R.AI;
    AI.PassTime=FMath::Max(0.f,AI.PassTime-Dt);
    AI.DefendTime=FMath::Max(0.f,AI.DefendTime-Dt);
    AI.DefendCooldown=FMath::Max(0.f,AI.DefendCooldown-Dt);
    const auto& Course=Game.CourseFor(R);
    const bool Deck=!Course.Tiles.IsEmpty() || Course.Tag==TEXT("inversion");
    const bool LongBody=Deck && R.V.Length>=6.3f && !P.Beam && !Game.Track.Obstacles.IsEmpty();
    if (!Deck && Game.Opt.Collide && R.Grace<=0)
    {
        if (Think) Pack(Game,R,P);
    }
    else if (P.KeepLane || P.Limit<2.8f || LongBody)
    {
        AI.PassTime=0;
        AI.FollowingSpeed=500;
        const bool Stacked=Game.CourseFor(R).Mode==EMode::Freestyle && Game.Racers.Num()>6 &&
            R.S.Grounded && R.S.JumpRange<=0 && R.S.PadTime<=0;
        const bool Guided=R.S.Guide>.5f && R.S.Grounded && R.S.JumpRange<=0 && R.S.PadTime<=0;
        if ((P.Beam || Stacked || LongBody || Guided) && Game.Opt.Collide && R.Grace<=0)
        {
            // Ease out of throttle before closing on a slower rider in
            // the same file. A crowded stunt grid repeats the same lanes
            // for later rows, so keep their space on the downhill run too.
            for (const FRacer& O:Game.Racers)
            {
                if (!Rival(Game,R,O) || O.Grace>0 || (Stacked && !O.S.Grounded)) continue;
                const FVector Delta=O.S.Pos-R.S.Pos;
                const float X=float(Delta|P.Forward);
                if (LongBody && R.Lane*O.Lane<0) continue;
                const float Across=LongBody?10.f:.56f*(O.V.Width+R.V.Width)+.29f;
                if (X<(LongBody?1.f:.05f) || X>34.f || FMath::Abs(Delta|P.Right)>Across ||
                    FMath::Abs(Delta|R.S.Rot.GetUpVector())>5.f) continue;
                const float Headway=LongBody?.095f:Stacked?.106f:.069f;
                const float Room=.5f*(O.V.Length+R.V.Length)+(LongBody?.95f:.85f)+Headway*R.S.Speed;
                const float Closing=float((R.S.Vel-O.S.Vel)|P.Forward);
                const float Target=O.S.Speed+FMath::Clamp((X-Room)*.86f-.26f*Closing,-6.f,12.f);
                const float Floor=Stacked?FMath::Min(37.f,.74f*P.Speed):6.f;
                AI.FollowingSpeed=FMath::Min(AI.FollowingSpeed,FMath::Max(Floor,Target));
            }
        }
    }
    else if (Game.Opt.Collide && R.Grace<=0 && Think)
    {
        AI.FollowingSpeed=500;
        const float Lane=float((R.S.Pos-P.Centre)|P.Right);
        const float Horizon=FMath::Clamp(14.f+.52f*R.S.Speed,19.f,63.f);
        float Closest=Horizon, RivalLane=0, LeadSpeed=500, Clearance=0;
        bool Pursued=false;
        for (const FRacer& O:Game.Racers)
        {
            if (!Rival(Game,R,O) || O.Grace>0) continue;
            const FVector Delta=O.S.Pos-R.S.Pos;
            if (Delta.SizeSquared()>Horizon*Horizon) continue;
            const float X=float(Delta|P.Forward), Y=float(Delta|P.Right);
            const float Gap=.57f*(R.V.Width+O.V.Width)+.53f;
            if (X< -7 && X> -26 && FMath::Abs(Y)<4 && O.S.Speed>R.S.Speed+1) Pursued=true;
            if (X<1.6f || X>=Closest || FMath::Abs(Y)>Gap || (O.S.Speed>R.S.Speed+.5f && X>12)) continue;
            Closest=X;
            RivalLane=Y+Lane;
            LeadSpeed=O.S.Speed;
            Clearance=Gap;
        }
        if (Closest<Horizon)
        {
            float Best=1.e6f;
            float Passing=0;
            for (float Sign:{-1.f,1.f})
            {
                const float Candidate=RivalLane+Sign*(Clearance+.64f);
                if (FMath::Abs(Candidate)>P.Limit) continue;
                float Cost=FMath::Abs(Lane-Candidate)+.32f*FMath::Abs(P.Lane-Candidate);
                if (AI.PassTime>0) Cost+=FMath::Abs(AI.PassLane-Candidate);
                for (const FRacer& O:Game.Racers)
                {
                    if (!Rival(Game,R,O)) continue;
                    const FVector Rel=O.S.Pos-R.S.Pos;
                    const float X=float(Rel|P.Forward);
                    if (X< -10 || X>Closest+14) continue;
                    const float Lateral=float(Rel|P.Right)+Lane;
                    if (FMath::Abs(Lateral-Candidate)<.54f*(R.V.Width+O.V.Width)+.36f)
                        Cost+=1.e4f;
                }
                if (Cost<Best) {Best=Cost;Passing=Candidate;}
            }
            if (Best<1.e3f) {AI.PassLane=Passing;AI.PassTime=1.28f;}
            if (Closest<8 || Best>=1.e3f)
                AI.FollowingSpeed=LeadSpeed+FMath::Max(.3f,(Closest-7)*.32f);
        }
        else if (Pursued && AI.PassTime<=0)
        {
            // Defend the inside line once, leaving a car's width on either side.
            AI.PassLane=P.Lane*.56f;
            AI.PassTime=.75f;
        }
    }
    P.Speed=FMath::Min(P.Speed,AI.FollowingSpeed);
    if (AI.PassTime>0) P.Lane=AI.PassLane;
    else if (AI.DefendTime>0) P.Lane=AI.DefendLane;
    AI.AvoidTime=FMath::Max(0.f,AI.AvoidTime-Dt);
    if (!Game.Track.Obstacles.IsEmpty() && Deck)
    {
        if (Think) WatchObstacles(Game,R,P);
        P.Speed=FMath::Min(P.Speed,AI.TrapSpeed);
        if (AI.AvoidTime>0) AI.PassTime=0;
    }
    if (Think && R.Grace<=0 && !Deck && !R.V.Sea() &&
        R.S.Grounded && Game.Opt.Collide)
        WatchTraffic(Game,R,P);
    if (AI.AvoidTime>0)
    {
        if (Deck && !P.Beam) P.Limit=FMath::Max(P.Limit,FMath::Abs(AI.AvoidLane));
        P.Lane=AI.AvoidLane;
        P.Speed=FMath::Min(P.Speed,AI.AvoidSpeed);
    }
    if (Course.Returns) {
        const int Driver=int(&R-Game.Racers.GetData());
        // On intercept runs a handful of drivers hold a blocking line.
        // They aim early, then commit so a late dodge can beat them.
        const bool Blocker=Course.Returns->Intercept && Driver%4==1;
        if (Game.Opt.Collide && R.Grace<=0 && AI.PassTime<=0) {
            float Ahead=FMath::Clamp(2.4f*R.S.Speed+70.f,95.f,250.f);
            for(const auto& Other:Game.Racers) {
                if(&Other==&R || Other.Done || Other.Out || Other.Grace>0 || (Other.S.Vel|P.Forward)>-5.)continue;
                const auto D=Other.S.Pos-R.S.Pos;
                const float X=float(D|P.Forward);
                if(X<=0 || X>Ahead || FMath::Abs(D.Z)>14.)continue;
                const float Side=float((Other.S.Pos-P.Centre)|P.Right);
                const float Width=(R.V.Width+Other.V.Width)*.5f+.75f;
                if (Blocker) {
                    P.Lane=X>FMath::Max(32.f,R.S.Speed*.76f)?Side:AI.Lane;
                } else if(FMath::Abs(Side-P.Lane)<Width) {
                    P.Lane=Side+((Side>.8f)?-Width:Width);
                }
                Ahead=X;
            }
        }
        if (Course.Returns->Sky==3) {
            const float Avoid=Game.Track.Avoid(R.S.Pos,P.Forward,R.S.Speed,R.V.Width*.5f);
            if(Avoid!=0) {
                P.Limit=FMath::Max(P.Limit,FMath::Abs(Avoid));
                P.Lane=P.Forward.X<0?-Avoid:Avoid;
                AI.AvoidTime=.13f;AI.AvoidLane=P.Lane;AI.AvoidSpeed=500;
            }
        }
    }
    P.Lane=FMath::Clamp(P.Lane,-P.Limit,P.Limit);
    // With the tyres committed to a steady turn, feed in an overtake
    // progressively. Save the fastest response for an immediate hazard.
    const float Spare=AI.Circuit?FMath::Clamp((R.S.Grip*9.81f-FMath::Abs(R.S.Lateral))*.12f,0.f,1.f):1.f;
    const float PassSlew=AI.Circuit?2.67f+1.88f*Spare:5.4f;
    const float Slew=AI.AvoidTime>0?(Deck?13.f:7.7f):AI.PassTime>0?PassSlew:3.1f;
    AI.Lane=FMath::FInterpConstantTo(AI.Lane,P.Lane,Dt,Slew);
    P.Aim+=(AI.Circuit?P.AimRight:P.Right)*AI.Lane;
}

// A slalom can require a bank reversal before the next gate. Reserve
// enough time for both the turn and roll, starting one marker upstream.
static float SlalomSpeed(const FCourse& Course,int32 Gate,float Pace,float Target)
{
    const auto& Line=Course.Gates;
    for (int32 I=Gate;I<Line.Num()-1 && I<=Gate+1;++I)
    {
        const FVector A=Line[I].P-Line[I-1].P, B=Line[I+1].P-Line[I].P;
        const float Angle=float(FMath::Acos(FMath::Clamp(A.GetSafeNormal()|B.GetSafeNormal(),-1.,1.)));
        if (Angle<.08f) continue;
        const float Length=float(FMath::Min(A.Size(),B.Size()));
        const float Roll=Line[I].HasBank() && Line[I+1].HasBank()?
            FMath::Abs(FMath::UnwindDegrees(Line[I+1].BankTarget-Line[I].BankTarget))/150.f:0.f;
        const float Time=.66f+Angle*3.28f+Roll;
        const float Limit=FMath::Clamp(Length/Time,82.f,245.f);
        Target=FMath::Min(Target,Limit*(.73f+.27f*Pace));
    }
    return Target;
}
static void FlyAirshow(FRacer& R,const FCourse& Course,int32 Index,int32 Count,float Pace)
{
    const FGate& G=Course.Gates[R.Next];
    const FState& S=R.S;
    FControls& C=R.Input;
    FVector Target=G.P;
    if (Count>1)
    {
        // Keep the middle free for a human pilot. Pairs occupy alternating
        // levels inside the precision ring, clear of the next pair's wings.
        constexpr float Slots[][2]={{.17f,0},{.15f,.19f},{.15f,-.19f},{.35f,0},
            {.32f,.20f},{.32f,-.20f},{.09f,.36f},{.09f,-.36f}};
        const auto& Slot=Slots[(Index/2)%UE_ARRAY_COUNT(Slots)];
        Target+=(G.Y()*(Index%2?Slot[0]:-Slot[0])+G.Z()*Slot[1])*G.Radius;
    }
    // Use the same roll gesture, rudder and elevator feedback as a player.
    // An inverted gate can be approached from either direction.
    if (G.HasBank())
    {
        C.Roll=FMath::Sign(G.BankTarget);
        if (FMath::Abs(G.BankTarget)>170 && Airshow::Bank(S,G)<0) C.Roll=-1;
    }
    const float Speed=SlalomSpeed(Course,R.Next,Pace,R.V.TopSpeed*FMath::Clamp(Pace,.6f,1.f));
    Airshow::Guide(C,S,R.V,Course,R.Next,Target,Speed);
    C.Gas=FMath::Clamp((Speed-S.Speed)*.1f+.48f,0.f,1.f);
    C.Brake=FMath::Clamp((S.Speed-Speed-3.f)*.04f,0.f,1.f);
    C.Gear=!S.GearRetracted && S.AirTime>.75f && S.Pos.Z>25;
}

static void Freestyle(FRacer& R,int32 Index,int32 Skill)
{
    const FState& S=R.S;
    // Release the controls between gestures. The same airborne controller
    // as the player's finishes each rotation and stabilizes the chassis.
    if (!R.Tricks.Active || S.TrickLeft>0 || S.TrickAxis || S.TrickCatch>.16f) return;
    const int32 Turns=R.Tricks.Turns();
    const float Delay=Skill==0?.14f:Skill==1?.065f:.033f;
    // JumpTime includes a short reserve for finding the receiving tray.
    const float Remaining=S.JumpTime-.28f;
    const float Flight=S.AirTime+Remaining;
    const int32 Timing=(Index+R.Next+R.Lap)%4;
    const int32 Limit=Skill==0?1:Skill==1?(Flight>3.15f+.47f*Timing?2:1):(Flight>4.1f+.43f*Timing?4:3);
    if (Turns>=Limit || S.AirTime<Delay || Remaining<(Skill==0?.86f:Skill==1?.74f:.64f)) return;
    // Vary the move by driver and ramp. A combination changes axis each
    // time, giving the driver a chance to earn a mixed-trick bonus.
    constexpr int8 Pattern[]={1,-2,3,2,-1,-2,-3,2};
    const int32 Move=Pattern[(Index*3+R.Next+Turns)%UE_ARRAY_COUNT(Pattern)];
    const float Direction=Move>0?1.f:-1.f;
    R.Input.Handbrake=true;
    if (FMath::Abs(Move)==1) R.Input.Roll=Direction;
    else if (FMath::Abs(Move)==2) R.Input.Pitch=Direction;
    else R.Input.Turn=Direction;
}
}

void FSession::Pilot(FRacer& R,int32 Index,float Dt)
{
    using namespace RacingLine;
    FControls& C=R.Input;
    C=FControls();
    if (R.Out || R.Done) {C.Brake=1;return;}
    const auto& V=R.V;
    const auto& S=R.S;
    auto& AI=R.AI;
    if (!S.Initialized || !AI.Ready) RacingLine::Reset(AI,*this,R,Index);
    const auto& Course=CourseFor(R);
    if (Course.Mode==EMode::Freestyle && S.JumpTime>0)
    {
        RacingLine::Freestyle(R,Index,Opt.Skill);
        return;
    }
    const auto& A=Course.Gates[R.Next-1];
    const auto& G=Course.Gates[R.Next];
    if (AI.Road>=0 && Course.Tag==TEXT("trailhead") && Island.Roads[AI.Road].Last().Equals(A.P,.015))
    {
        AI.Road=-1;
        AI.SpeedLimit=500;
        AI.ApexOffset=0;
        AI.PlanTime=0;
    }
    const FVector Segment=G.P-A.P;
    const float Length=float(Segment.Size());
    const float Distance=float(FVector::Dist(S.Pos,G.P));
    const bool InvertedRoad=Course.Tag==TEXT("inversion");
    const bool Deck=!Course.Tiles.IsEmpty() || InvertedRoad;
    const bool Afloat=V.Kind==EKind::Amphibian && (S.InWater || (!S.Grounded && S.Transition>.21f));
    const bool Ground=!V.Air() && !V.Sea() && !Afloat;
    const float Speed=S.Speed;
    // A road vehicle below the waterline can be falling fast enough to
    // defeat the normal stopped timer, even after losing all wheel contact.
    // Keep a low transform gate or any genuine amphibious route playable.
    const bool LandVehicle=V.Kind==EKind::Bike ||
        (V.Kind==EKind::Car && !(V.Ability==TEXT("wings") && S.Engaged));
    const bool LostBridge=LandVehicle && G.P.Z>Rules.Water+1.5 && S.JumpTime<=0 &&
        ((S.InWater && !S.Grounded) || S.Pos.Z<Rules.Water-.8 ||
        (!Deck && !S.Grounded && S.AirTime>.6f && S.Pos.Z+12.<FMath::Min(A.P.Z,G.P.Z)));
    if ((Speed<1.1f && R.Grace<=0) || LostBridge) R.Blocked+=Dt;
    else R.Blocked=FMath::Max(0.f,R.Blocked-Dt*.55f);
    if (R.Blocked>2.4f || Elapsed-R.LastGate>FMath::Max(13.f,Length/FMath::Max(6.f,V.TopSpeed*.22f)+7.f))
    {
        Respawn(R);
        R.LastGate=Elapsed;
        R.Blocked=0;
        return;
    }
    if (Course.Tag==TEXT("landing"))
    {
        const int32 Lane=FJumpPark::Lane(Course.Gates.Last().P);
        if (Lane!=INDEX_NONE)
        {
            RacingLine::JumpTrial(R,Lane,Rules,Dt);
            return;
        }
    }
    AI.PlanTime-=Dt;
    const bool Think=AI.PlanTime<=0;
    if (Think) AI.PlanTime=.075f;
    const float BaseSkill=Opt.Skill==0?.68f:Opt.Skill==1?.874f:.99f;
    const float Skill=FMath::Clamp(BaseSkill+FMath::Sin(Index*32.9f)*.055f,.54f,1.12f);
    float Pace=Skill;
    if (Index && Opt.Catchup) Pace+=FMath::Clamp((Me().Distance-R.Distance)*.0006f,-.135f,.095f);
    const bool JetSlalom=V.Kind==EKind::Jet && Course.Group==EEvent::Flight && G.Radius<=38;
    if ((G.HasBank() || JetSlalom) && V.Air() && V.Kind!=EKind::Heli && !S.Grounded)
    {
        RacingLine::FlyAirshow(R,Course,Index,Racers.Num(),Pace);
        return;
    }
    FPlan P;
    P.Forward=Segment.GetSafeNormal();
    P.Right=(FVector::UpVector^P.Forward).GetSafeNormal();
    P.Speed=V.TopSpeed*Pace;
    P.Lane=R.Lane;
    // The street trick course times its own hops and manuals. In a bicycle
    // sprint each rider chooses an opening effort, recovers in the pack
    // and kicks again before the finish. Preserve traffic speed limits.
    const bool Cycle=Ground && V.Pedals() && Course.Tag!=TEXT("pedals");
    const bool Sprint=Cycle && Course.Mode==EMode::Drag;
    bool Push=false;
    float Stroke=.5f;
    if (Sprint && Opt.Skill>0)
    {
        const float RunIn=float(FVector::Dist2D(S.Pos,Course.Gates.Last().P))/V.TopSpeed;
        const float Style=.5f+.5f*FMath::Sin(Index*5.21f);
        const bool Final=RunIn<4.25f+1.22f*Style+(Opt.Skill>1?1.2f:0.f);
        const bool Start=Elapsed<1.85f+.94f*Style+(Opt.Skill>1?1.87f:0.f);
        Push=Final || Start;
        Stroke=Opt.Skill>1?.47f+.045f*Style:.525f+.118f*Style;
        P.Speed=V.TopSpeed*(Push?1.34f:Opt.Skill>1?1.129f:1.008f)*FMath::Clamp(Pace/.92f,.88f,1.045f);
    }
    const float Left=FMath::Clamp(float((G.P-S.Pos)|P.Forward),0.f,Length);
    float Look=FMath::Clamp(Speed*.47f+5.f,6.f,Deck?29.f:40.f);
    P.Centre=G.P-P.Forward*Left;
    P.Aim=P.Centre+P.Forward*Look;
    const int32 Next=R.Next+1<Course.Gates.Num()?R.Next+1:Course.Closed?1:0;
    FVector Exit=Next?(Course.Gates[Next].P-G.P).GetSafeNormal():P.Forward;
    if (Course.TransferAt(R.Next)||(Course.Tag==TEXT("rebound") && (P.Forward|Exit)<FMath::Cos(2.7))) Exit=P.Forward;
    if (V.Ability==TEXT("canopy"))
    {
        FlyParafoil(R,G,Exit,Rules.Gravity,Pace,Index);
        return;
    }
    const float Corner=float(FMath::Acos(FMath::Clamp(P.Forward|Exit,-1.,1.)));
    if (Deck)
    {
        Stunt(*this,R,P,Look,Left,Pace,Exit,Corner);
        // Leave room for a neighbouring car's full rotation. On a wide
        // freestyle deck a steady parallel line is worth more than a pass.
        if (Course.Mode==EMode::Freestyle && FreestyleLine(R,Index,Racers.Num(),A,G,P.Limit,P.Lane))
            P.KeepLane=true;
    }
    else if (Ground)
    {
        const float Available=Rules.TyreRate>0 && V.HasTyres()?V.Grip*S.Tyres.Available(Rules.Wet):V.Grip;
        const float Surface=S.Grounded?FMath::Min(Available,S.Grip):Available;
        const float Friction=FMath::Clamp(Surface*Rules.Gravity,.40f,2.1f)*(Course.Tag==TEXT("haul")?.88f:1.f);
        if (Island.Roads.IsValidIndex(AI.Road)) FollowRoad(*this,R,P,Look,Pace,Friction,Think);
        else Street(*this,R,P,Look,Pace,Friction);
    }
    else
    {
        Look=V.Air()?FMath::Max(40.f,Speed*.85f):
            V.Kind==EKind::Sub?FMath::Max(17.f,Speed*1.24f):FMath::Max(15.f,Speed*(Afloat?.91f:.75f));
        P.Aim=Left<Look?G.P+Exit*(Look-Left):P.Centre+P.Forward*Look;
        if (Corner>.2f) P.Speed*=FMath::Clamp(.65f+Left/400.f-Corner*.12f,.39f,1.f);
        // Give each grid row a separate line inside the gate. Stagger
        // altitude as well, so the rear pair can pass through the same ring
        // without flying up the exhaust of the pair that started ahead.
        const int32 Row=Index/2;
        const float Side=R.Lane<0?-1.f:1.f;
        const float Radius=GateRadius(G);
        if (V.Air())
        {
            const float Spacing=FMath::Min(Radius*.18f,FMath::Max(5.5f,FMath::Max(V.Width*.72f,V.Height*1.6f)));
            P.Lane=Side*FMath::Min(Radius*.40f,Spacing+Radius*.096f*Row);
            float Altitude=(Row==0?0.f:Row==1?1.f:-1.f)*FMath::Min(Radius*.17f,V.Height*2.2f+4.f);
            if (Row>=3)
            {
                // Additional rows occupy unused sectors, keeping large cargo
                // planes clear of both the leaders and the gate rim.
                constexpr float Sectors[][2]={{.44f,.034f},{.10f,-.23f},{.42f,.243f},{.085f,.315f},{.518f,-.19f}};
                const auto& Slot=Sectors[(Row-3)%UE_ARRAY_COUNT(Sectors)];
                P.Lane=Side*Radius*Slot[0];
                Altitude=Radius*Slot[1];
            }
            P.Aim.Z+=FMath::Max(Altitude,float(-G.P.Z*.42));
        }
        else
        {
            P.Limit=Radius*(V.Kind==EKind::Sub?.36f:.47f);
            const float Spacing=FMath::Max(2.7f,V.Width*1.32f);
            P.Lane=Side*FMath::Min(P.Limit,Spacing*(1.f+Row%4));
            if (V.Kind==EKind::Sub) P.Aim.Z-=FMath::Min(5.f,Radius*.21f)*(Row%3-1);
        }
    }
    if (Deck && (A.Fast || G.Fast || S.Guide>0)) P.KeepLane=true;
    if (Afloat)
    {
        // A crest moves out of the probes' range shortly before contact.
        // Ease back onto power instead of launching off the last few metres.
        if (Think) AI.ShoreSpeed=FMath::Min(ShoreEntry(*this,R,P.Forward),AI.ShoreSpeed+.63f);
        P.Speed=FMath::Min(P.Speed,AI.ShoreSpeed);
        if (Corner>.23f)
        {
            const float Approach=V.WaterSpeed(S.Engaged)*FMath::Clamp(.9f-.24f*Corner,.45f,.84f)*(.82f+.18f*Pace);
            P.Speed=FMath::Min(P.Speed,BrakeLimit(Approach,Left,14.f,Speed*.73f));
        }
        // The last open-water gate can be several hull widths wider than
        // the slipway. Leave passing room and line up before the wheel handoff.
        const float Waterline=Rules.Water+1.5f;
        const bool ExitWater=G.P.Z>Waterline || (Next && Course.Gates[Next].P.Z>Waterline && Left<112);
        if (ExitWater)
        {
            P.KeepLane=true;
            P.Limit=FMath::Min(P.Limit,4.6f);
            const float Off=FMath::Abs(float((S.Pos-P.Centre)|P.Right));
            if (Off>7.5f) P.Speed=FMath::Min(P.Speed,37.f);
        }
    }
    else if (V.Kind==EKind::Amphibian) AI.ShoreSpeed=500;
    const float Alignment=float(S.Rot.GetForwardVector()|P.Forward);
    if (Alignment<.72f) P.KeepLane=true;
    if (V.Air()) P.Aim+=P.Right*P.Lane;
    else Racecraft(*this,R,P,Dt,Think);
    // A rear-end hit can push the car past a narrow gate. Reacquire that
    // gate before resuming the racing line, instead of chasing the next lap.
    const float Capture=GateRadius(G);
    if (!Deck && Left<.01f && Distance>Capture)
    {
        P.Aim=G.P;
        AI.Lost+=Dt;
        if (Ground) P.Speed=FMath::Min(P.Speed,15.f);
        if (AI.Lost>2.2f && (Distance>Capture*2.4f || (S.Vel|(S.Pos-G.P))>0))
        {
            Respawn(R);
            R.LastGate=Elapsed;
            R.Blocked=0;
            return;
        }
    }
    else AI.Lost=0;
    const FVector Aim=S.Rot.UnrotateVector(P.Aim-S.Pos);
    const float Yaw=float(FMath::Atan2(Aim.Y,Aim.X));
    const float TurnRadius=Speed*Speed/FMath::Max(6.f,V.Grip*11.f);
    const float Gain=FMath::Clamp(TurnRadius/Look,.84f,5.f);
    const float Rate=float(S.Omega|S.Rot.GetUpVector());
    C.Turn=FMath::Clamp(Yaw*(1.34f+Gain)-Rate*.2f,-1.f,1.f);
    if (Ground && Course.Mode==EMode::Duel && Alignment<.08f)
    {
        // At the end of a head-on course, opposing lanes turn outwards.
        // This prevents an indecisive left/right flip when yaw wraps at PI.
        C.Turn=R.Lane<0?-1.f:1.f;
        P.Speed=FMath::Min(9.f,P.Speed);
    }
    if (V.Air())
    {
        const float PitchError=float(FMath::Atan2(Aim.Z,FMath::Max(Aim.X,1.)));
        C.Pitch=FMath::Clamp(PitchError*1.9f,-1.f,1.f);
        C.Turn=FMath::Clamp(Yaw*1.95f,-1.f,1.f);
        C.Lift=FMath::Clamp(float((P.Aim.Z-S.Pos.Z)*.11-S.Vel.Z*.17),-1.f,1.f);
        C.Gear=V.Kind!=EKind::Heli && !S.GearRetracted && S.AirTime>.75f && S.Pos.Z>25;
        if (V.Ability==TEXT("wingsuit"))
        {
            C.Gear=false;
            // Body steering reacts quickly. Damp the pitch rate and light
            // both jets only when a sustained climb or a long run needs it.
            C.Pitch=FMath::Clamp(PitchError*1.69f+float(S.Omega|S.Rot.GetRightVector())*.19f,-1.f,1.f);
            const bool Climb=Aim.Z>8 && S.Vel.Z<7;
            const bool Straight=FMath::Abs(Yaw)<.42f && Distance>72;
            const bool High=(Climb || Straight) && P.Speed>Speed+(S.Engaged?-1.4f:5.2f);
            C.Special=High!=S.Engaged;
        }
    }
    if (!V.Air() && !Deck && FMath::Abs(Yaw)>.88f) P.Speed=FMath::Min(10.f,P.Speed);
    if (Deck && S.JumpTime>0) C.Turn=0;
    C.Gas=FMath::Clamp((P.Speed-Speed)*.34f+.085f,0.f,1.f);
    C.Brake=FMath::Clamp((Speed-P.Speed)*.23f,0.f,1.f);
    if (V.Ability==TEXT("fan") && S.Grounded && !S.Engaged) C.Special=true;
    if (Ground && S.Grounded && Speed>14 && FMath::Abs(S.Slip)>8)
        C.Gas*=FMath::Clamp(1.42f-.067f*FMath::Abs(S.Slip),.18f,1.f);
    if (InvertedRoad && (S.JumpRange>0 || S.JumpTime>0 || S.PadTime>0 || !S.Grounded))
    {
        // Leave a wall gap on the road tangent. A steering correction at
        // takeoff can rotate the car out of plane before its tyres return.
        C.Gas=1;
        C.Brake=0;
        if (!S.Grounded || S.JumpRange>0) C.Turn=0;
    }
    if (V.Kind==EKind::Heli) C.Gas=FMath::Clamp((P.Speed-Speed)*.10f,.22f,1.f);
    const bool Open=AI.Road>=0 && AI.SpeedLimit>Speed+18 && FMath::Abs(AI.ApexOffset)<.42f;
    const bool Overtake=Ground && AI.PassTime>0 && AI.FollowingSpeed>Speed+8 && !P.KeepLane;
    const bool Boosting=AI.Boost;
    AI.Boost=P.Speed>Speed+(AI.Boost?6:Overtake?9:14) && (Distance>115 || Open) && FMath::Abs(Yaw)<.1f &&
        !Deck && Opt.Skill>0 && AI.AvoidTime<=0 && S.Boost>(AI.Boost?.06f:.32f);
    if (AI.Circuit && Index)
    {
        const bool Sprinter=AI.Style==EDriverStyle::Sprinter;
        const bool Attacker=AI.Style==EDriverStyle::Attacker;
        const float Nerve=.5f+.5f*FMath::Sin(Index*17.37f);
        const float Launch=Elapsed-(Sprinter?.76f:1.f)*
            (Opt.Skill==0?.34f+.15f*Nerve:Opt.Skill==1?.15f+.12f*Nerve:.068f+.08f*Nerve);
        // Keep the rolling throttle live at the lights. Only a standing
        // grid needs a reaction delay and progressive clutch take-up.
        if (!AI.Rolling && Launch<.58f)
        {
            if (Launch<0) {C.Gas=0;C.Handbrake=true;}
            else C.Gas*=FMath::Clamp(.48f+Launch*(Sprinter?3.1f:1.64f),0.f,1.f);
        }
        const bool Green=AI.Rolling?Elapsed>(Sprinter?.23f:.74f):Launch>(Sprinter?.28f:.63f);
        const float Reserve=Attacker && !Overtake?.49f:Sprinter?.24f:.32f;
        const bool Sprinting=Green && Sprinter && Open && FMath::Abs(Yaw)<.084f && P.Speed>Speed+10.f;
        AI.Boost=Green && (AI.Boost || Sprinting) && Opt.Skill>0 &&
            AI.AvoidTime<=0 && S.Boost>(Boosting?.06f:Reserve);
    }
    C.Boost=AI.Boost;
    if (Sprint)
        C.Boost=Push && S.Grounded && C.Gas>.4f && FMath::Abs(Yaw)<.235f && (S.PedalTime>Stroke || S.PedalTime<.13f);
    else if (Cycle && (Course.Group==EEvent::Rally || (Course.Tag==TEXT("trailhead") && AI.Road>=0)) &&
        S.Grounded && Opt.Skill && FMath::Abs(Yaw)<.21f)
        C.Boost=P.Speed>Speed+2.6f && (S.PedalTime>.49f || S.PedalTime<.10f);
    if (Index && Ground && Course.Mode==EMode::Drag)
    {
        // Individual reaction times give a standing start more texture. A
        // rookie feeds the throttle in gradually and leaves boost unused.
        const float Nerve=.5f+.5f*FMath::Sin(Index*17.37f);
        const float Wait=Opt.Skill==0?.52f+.33f*Nerve:Opt.Skill==1?.16f+.18f*Nerve:.05f+.085f*Nerve;
        const float Launch=Elapsed-Wait;
        if (Launch<0)
        {
            C.Gas=0;
            C.Handbrake=true;
        }
        else if (Opt.Skill==0) C.Gas*=FMath::Clamp(.21f+Launch*.32f,.21f,1.f);
        if (Launch<.17f || !Opt.Skill) C.Boost=AI.Boost=false;
    }
    if (V.Kind==EKind::Sub)
    {
        // A long hull carries yaw after the rudder is released. Look farther
        // ahead and damp the turn before crossing a small underwater ring.
        C.Turn=FMath::Clamp(Yaw*3.72f-Rate*.79f,-1.f,1.f);
        C.Lift=FMath::Clamp(float((P.Aim.Z-S.Pos.Z)*.2-S.Vel.Z*.2),-1.f,1.f);
    }
    if (Afloat)
    {
        C.Turn=FMath::Clamp(Yaw*2.84f-Rate*.47f,-1.f,1.f);
        C.Pitch=FMath::Clamp(float((P.Aim.Z-S.Pos.Z)*.09-S.Vel.Z*.08),-.24f,.38f);
    }
    // Back out of a blocked nose before resorting to checkpoint recovery.
    AI.Recovery=FMath::Max(0.f,AI.Recovery-Dt);
    if (Ground && !Deck && !LostBridge && R.Blocked>.74f && AI.Recovery<=0)
    {
        AI.Reverse=.76f;
        AI.Recovery=3.5f;
    }
    if (AI.Reverse>0)
    {
        C=FControls();
        C.Brake=1;
        C.Turn=Yaw>0?-.72f:.72f;
        AI.Reverse-=Dt;
    }
}
} // namespace OD
