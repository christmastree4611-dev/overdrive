#include "DriveTricks.h"

namespace OD
{
void FTricks::Reset(bool ClearScore)
{
    const int32 Total=Score, Record=Best, Count=Completed;
    const int32 Jumps=Hops, Carves=Returns, Coasts=Manuals;
    const float Longest=LongestManual;
    *this=FTricks();
    if (!ClearScore)
    {
        Score=Total;Best=Record;Completed=Count;
        Hops=Jumps;Returns=Carves;Manuals=Coasts;LongestManual=Longest;
    }
}

void FTricks::Rotate(const FQuat& Q)
{
    const FQuat Delta=Previous.Inverse()*Q;
    const FVector Axis(Delta.X,Delta.Y,Delta.Z);
    const double Length=Axis.Size();
    if (Length<1.e-7) return;
    const double Angle=FMath::RadiansToDegrees(2.*FMath::Atan2(Length,FMath::Abs(Delta.W)));
    // A car swap or warp is discontinuous. No real trick can change its
    // attitude by this much during a 120 Hz step.
    if (Angle>40) return;
    const FVector Step=Axis*((Delta.W<0?-Angle:Angle)/Length);
    const FVector Change(-Step.X,-Step.Y,Step.Z);
    Roll+=float(Change.X); Pitch+=float(Change.Y); Yaw+=float(Change.Z);
    Rotation+=Change;
    // Leave a little room for the pitch change between takeoff and touchdown.
    // Spend a full revolution so repeated turns cannot accumulate that margin.
    auto Count=[](double& Degrees,int32& Positive,int32& Negative)
    {
        if (Degrees>=333.) {Degrees-=360.;++Positive;}
        if (Degrees<=-333.) {Degrees+=360.;++Negative;}
    };
    Count(Rotation.X,Rolls,Rolls);
    Count(Rotation.Y,Backflips,Frontflips);
    Count(Rotation.Z,Spins,Spins);
}

void FTricks::Finish(bool Failed)
{
    Active=false;
    Contact=0;
    if (AirTime<.46f || (!Bowl && Distance<(Bunny?2.5f:4.f) && Rise<2.6f && !Turns()))
    {
        // Clearing the edge of a kerb or the end of a track can unload all
        // four wheels for a moment. A long bicycle can also unweight the
        // rear as the front settles. Resume a manual through that rebound.
        if (Failed || Impact>6.f) Balance=BalanceDistance=FrontDrop=0;
        static_cast<FTrickFlight&>(*this)=Banked;
        return;
    }
    Balance=BalanceDistance=FrontDrop=0;
    if (Failed || Tilt>43 || Slip>62 || Impact>12.f)
    {
        Chain=Last=0;
        Landing=-1;
        Notice=1.35f;
        return;
    }
    const bool Perfect=Tilt<9 && Slip<9 && Impact<2.f;
    const bool Clean=Tilt<22 && Slip<24 && Impact<6.f;
    Landing=Perfect?3:Clean?2:1;
    const int32 Types=int32(Rolls>0)+int32(Spins>0)+int32(Backflips>0)+int32(Frontflips>0);
    const int32 Maneuvers=Rolls*160+(Backflips+Frontflips)*180+Spins*130+FMath::Max(0,Types-1)*70;
    const float Air=FMath::Min(AirTime,9.f)*24.f+FMath::Min(Distance,290.f)*.36f+FMath::Min(Rise,50.f)*2;
    const float Return=Bowl?82.f+FMath::Clamp((LipSpeed-5.f)*6.f,0.f,116.f):0.f;
    Bank(Air+Maneuvers+Return+(Bunny?17.f:0.f),Clean);
}

void FTricks::Bank(float Points,bool Clean)
{
    if (ManualSeconds>0)
    {
        ++Manuals;
        LongestManual=FMath::Max(LongestManual,ManualSeconds);
        Points+=FMath::Min(ManualSeconds,12.f)*33.f+(AirTime>0?47.f:0.f);
    }
    if (Bunny) ++Hops;
    if (Bowl) ++Returns;
    Chain=Clean && ComboTime>0?FMath::Min(6,Chain+1):1;
    ComboTime=Clean?7.f:0.f;
    const float Multiplier=(Landing==3?1.5f:Clean?1.2f:1.f)*(1.f+.16f*(Chain-1));
    Last=FMath::RoundToInt(Points*Multiplier);
    Best=FMath::Max(Best,Last);
    Score+=Last;
    Completed+=Turns();
    Notice=2.9f;
}

void FTricks::Ride(const FState& S,bool Dry,bool Flight,double Collision,float Dt)
{
    // A manual starts with the front tyre raised and ends after it settles.
    // Carry it through a hop if the rider leaves the ground first.
    if (!Dry || Collision>6 || FrontDrop>.67f)
    {
        Balance=BalanceDistance=FrontDrop=0;
        return;
    }
    if (Flight) return;
    if (S.ManualTime>0)
    {
        Balance+=Dt;
        BalanceDistance+=S.Speed*Dt;
        FrontDrop=0;
        return;
    }
    if (Balance<=0) return;
    FrontDrop+=Dt;
    if (FrontDrop<.09f || !S.Wheels[0].Contact || !S.Wheels[2].Contact) return;
    if (Balance>=.75f && BalanceDistance>4.f && FMath::Abs(S.Slip)<35)
    {
        static_cast<FTrickFlight&>(*this)=FTrickFlight();
        ManualSeconds=Balance;
        Distance=BalanceDistance;
        Landing=FMath::Abs(S.Slip)<9?3:2;
        Bank(0,true);
    }
    Balance=BalanceDistance=FrontDrop=0;
}

void FTricks::Step(const FState& S,const FControls& Applied,double Collision,float Dt,bool Bicycle)
{
    if (Dt<=0) return;
    BikeMode=Bicycle;
    Notice=FMath::Max(0.f,Notice-Dt);
    if (!Active)
    {
        ComboTime=FMath::Max(0.f,ComboTime-Dt);
        if (ComboTime<=0 && !Notice) Chain=0;
    }
    // Never count a grid spawn, transformation, reset or arrival from the map.
    const bool Warp=FVector::DistSquared(S.Pos,Position)>FMath::Square(12.+S.Speed*Dt);
    if (Warp || !S.Initialized)
    {
        Active=Ready=false;
        Grace=Contact=ComboTime=0;
        Charge=Balance=BalanceDistance=FrontDrop=0;
        Chain=0;
    }
    const bool Dry=S.CrashTime<=0 && !S.InWater;
    const bool Flight=Dry && !S.Grounded && S.AirTime>0;
    if (Bicycle && !Active && Ready) Ride(S,Dry,Flight,Collision,Dt);
    if (!Active && Ready && Flight)
    {
        Active=true;
        Ready=false;
        Guided=Intent=false;
        Banked=*this;
        static_cast<FTrickFlight&>(*this)=FTrickFlight();
        if (Bicycle)
        {
            Bunny=Charge>0 && !Applied.Special && S.AbilityTime>0;
            Bowl=S.BowlWall>.85f && Velocity.Z>2.8;
            LipSpeed=Bowl?float(Velocity.Size()):0;
            if (Balance>=.75f && BalanceDistance>4.f) ManualSeconds=Balance;
        }
        Launch=Position;
        Rotation=FVector::ZeroVector;
        Rise=Contact=Grace=0;
    }
    if (Active)
    {
        Impact=FMath::Max(Impact,float(Collision));
        if (!Dry) Finish(true);
        else if (Flight && Contact<=0)
        {
            AirTime+=Dt;
            Guided|=S.JumpTime>0;
            Intent|=Applied.Handbrake ||
                FMath::Abs(Applied.Roll)+FMath::Abs(Applied.Pitch)+FMath::Abs(Applied.Turn)>.1f;
            Distance=float(FVector::Dist2D(S.Pos,Launch));
            Rise=FMath::Max(Rise,float(S.Pos.Z-Launch.Z));
            // The automatic carve has a half turn of its own. Only score
            // extra rotations from the rider while that assist is active.
            if (!Bowl || !S.BowlReturn || S.TrickLeft>0) Rotate(S.Rot);
        }
        else if (S.Grounded)
        {
            if (Contact<=0)
            {
                const FVector N=S.Support;
                const FVector F=FVector::VectorPlaneProject(S.Rot.GetForwardVector(),N).GetSafeNormal();
                Tilt=float(FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(S.Rot.GetUpVector()|N,-1.,1.))));
                Slip=Velocity.SizeSquared()<4?0.f:float(FMath::RadiansToDegrees(
                    FMath::Abs(FMath::Atan2(Velocity|(N^F),Velocity|F))));
                if (!Guided) Impact=FMath::Max(Impact,float(-(Velocity|N)-8.5));
                if (Bowl && (S.BowlWall<.43f || Velocity.Z>=0)) Bowl=false;
                if (!Intent) Rolls=Backflips=Frontflips=Spins=0;
            }
            Contact+=Dt;
            // The suspension must stay upright after first contact. A brief
            // rebound is allowed before committing the points.
            if (Contact>=.21f) Finish(S.Rot.GetUpVector().Z<-.1 && !Guided);
        }
        else if ((Grace+=Dt)>.19f) Finish(true);
    }
    if (!Active) Ready=Dry && S.Grounded;
    Charge=Bicycle?S.HopCharge:0.f;
    Previous=S.Rot;
    Position=S.Pos;
    Velocity=S.Vel;
}
}
