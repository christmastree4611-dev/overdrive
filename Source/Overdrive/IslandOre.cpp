#include "IslandPrivate.h"

namespace OD
{
using namespace Aurora;

bool FIsland::QuarryActive() const { return Data&&Data->Quarry.Enabled; }
int32 FIsland::QuarryScore() const { return Data?Data->Quarry.Score:0; }
bool FIsland::QuarryDelivered(int32 Index) const
{
    return QuarryActive()&&Index>=0&&Index<FQuarry::Count&&Data->Quarry.Loads[Index].Delivered;
}
FVector FIsland::QuarryRock(int32 Index) const
{
    return QuarryActive()&&Index>=0&&Index<FQuarry::Count?Data->Quarry.Loads[Index].P:FQuarry::Goal();
}

void FIsland::ResetQuarry(int32 Seed,bool Active)
{
    if(!Data) return;
    FSortYard& Y=Data->Quarry;
    Y.Enabled=Active;
    Y.Dirty=true;
    Y.LastLift=0.f;
    Y.Score=0;
    if(!Active) return;
    FRandomStream Scatter(Seed);
    // Alternate the two loading rows. Even at the extremes of jitter each
    // stone has a clear approach and every vehicle can turn along the west.
    constexpr double Lanes[]={-25.5,-16.,-9.6,-3.2,3.2,9.6,16.,25.5};
    for(int32 I=0;I<FQuarry::Count;++I)
    {
        FOre& O=Y.Loads[I];
        O.Delivered=false;
        O.Age=0.;
        O.Radius=Scatter.FRandRange(.74f,.96f);
        O.Mass=735.*O.Radius*O.Radius*O.Radius;
        const double X=(I%2?6.:-21.)+Scatter.FRandRange(-4.f,4.f);
        const double Across=Lanes[I]+Scatter.FRandRange(-.66f,.66f);
        O.P=FQuarry::Center()+FVector(X,Across,O.Radius);
        O.Q=FQuat(FVector::UpVector,Scatter.FRandRange(-3.14f,3.14f));
        O.V=FVector::ZeroVector;
    }
}

namespace
{
void BucketContact(const FSpec& Spec,FState& Vehicle,FOre& Ore,double LiftSpeed)
{
    const FVector From=Ore.P-Vehicle.Pos;
    if(From.Z>Spec.Height+Ore.Radius||From.Z< -Ore.Radius||
       From.SizeSquared2D()>FMath::Square(double(Spec.Length)+2.)) return;
    const bool Arm=Spec.Ability==TEXT("dozer");
    const bool Blade=Arm||Spec.Body==TEXT("crawler")||Spec.Body==TEXT("loader")||Spec.Body==TEXT("snowplow");
    const FVector F=Vehicle.Rot.GetForwardVector().GetSafeNormal2D();
    if(F.IsNearlyZero()) return;
    const FVector R=Right(F);
    const double X=From|F,Y=From|R;
    const double Reach=Spec.Length*(Arm?.50-.137*Ramp(.21,.79,Vehicle.Deployed):.5);
    const double Half=Spec.Width*(Blade?.504:.48);
    const double DX=FMath::Clamp(X,-.5*Spec.Length,Reach);
    const double DY=FMath::Clamp(Y,-Half,Half);
    FVector N=F*(X-DX)+R*(Y-DY);
    const double Depth=Ore.Radius-N.Size();
    if(Depth<=0.) return;
    // A raised scoop leaves the chassis as the first contact. With the
    // bucket down the broad face keeps the stone in front through steering.
    const bool Scoop=Blade&&X>Reach-.02&&FMath::Abs(Y)<Half+.12&&(!Arm||Vehicle.Deployed<.49f);
    if(N.IsNearlyZero()) N=X>0.?F:-F;
    else N=N.GetSafeNormal();
    Ore.P+=N*(Depth+.0002);
    const FVector Offset=F*DX+R*DY;
    const FVector PointVelocity=Vehicle.Vel+(Vehicle.Omega^Offset);
    const double Closing=(PointVelocity-Ore.V)|N;
    if(Closing>0.)
    {
        const double InvMass=1./FMath::Max(90.,double(Spec.Mass));
        const double InvInertia=InvMass*9./FMath::Max(1.,double(Spec.Width*Spec.Width+Spec.Length*Spec.Length));
        const double Lever=(Offset^N).Z;
        const double Inverse=1./Ore.Mass+InvMass+Lever*Lever*InvInertia;
        const double Bounce=Scoop?.028:Closing>2.?.19:.044;
        const double Push=(1.+Bounce)*Closing/Inverse;
        const FVector Tangent=Right(N);
        const double Sliding=(PointVelocity-Ore.V)|Tangent;
        const double Limit=(Scoop?.73:.24)*Push;
        const double Drag=FMath::Clamp(Sliding/Inverse,-Limit,Limit);
        const FVector Impulse=N*Push+Tangent*Drag;
        Ore.V+=Impulse/Ore.Mass;
        Vehicle.Vel-=Impulse*InvMass;
        Vehicle.Omega.Z-=(Offset^Impulse).Z*InvInertia;
        if(Scoop&&LiftSpeed>0.)
            Ore.V.Z=FMath::Max(Ore.V.Z,FMath::Min(2.25,LiftSpeed*2.7));
    }
}

void Strike(FOre& A,FOre& B)
{
    const FVector Gap=B.P-A.P;
    const double Sum=A.Radius+B.Radius;
    if(Gap.SizeSquared()>=Sum*Sum) return;
    const double Len=Gap.Size();
    const FVector N=Len>.001?Gap/Len:FVector::ForwardVector;
    const double Share=B.Mass/(A.Mass+B.Mass);
    const FVector Push=N*(Sum-Len+.0002);
    A.P-=Push*Share;
    B.P+=Push*(1.-Share);
    const double Closing=(A.V-B.V)|N;
    if(Closing>0.)
    {
        const FVector Kick=N*(1.19*Closing);
        A.V-=Kick*Share;
        B.V+=Kick*(1.-Share);
    }
}

void ReturnEdge(FOre& Rock,FVector In,double Penetration)
{
    if(Penetration<=0.) return;
    Rock.P+=In*Penetration;
    const double Speed=Rock.V|In;
    if(Speed<0.) Rock.V+=In*(FMath::Max(3.25,-.39*Speed)-Speed);
}

void RollOre(FOre& O,double Dt)
{
    const double Bottom=FQuarry::Level+O.Radius;
    O.V.Z-=9.81*Dt;
    O.P+=O.V*Dt;
    if(O.P.Z<=Bottom)
    {
        O.P.Z=Bottom;
        O.V.Z=O.V.Z< -1.67?-.23*O.V.Z:0.;
        const double Speed=O.V.Size2D();
        if(Speed>.0001)
        {
            const double Ratio=FMath::Max(0.,1.-Dt*(.29+2.42/Speed));
            O.V.X*=Ratio;
            O.V.Y*=Ratio;
            const FVector Axis=Right(O.V).GetSafeNormal2D();
            if(Ratio>0.&&Speed>.04)
                O.Q=(FQuat(Axis,Speed*Dt/O.Radius)*O.Q).GetNormalized();
        }
    }
    // Angled kick plates keep missed shots reachable. There is another
    // vehicle-length of concrete outside these plates all the way round.
    const FVector P=O.P-FQuarry::Center();
    const double Sign=P.Y<0.?1.:-1.;
    ReturnEdge(O,FVector::ForwardVector,-60.-P.X);
    ReturnEdge(O,FVector::RightVector*Sign,FMath::Abs(P.Y)-40.);
    const double Y=FMath::Abs(P.Y)-22.;
    const FVector In=Y>0.?FVector(-1.,Sign*.62,0.).GetSafeNormal():-FVector::ForwardVector;
    ReturnEdge(O,In,(P.X-61.+FMath::Max(0.,Y)*.62)*-In.X);
}
}

void FIsland::PushQuarry(const FSpec& V,FState& S,float Dt)
{
    if(!QuarryActive()||Dt<=0.f) return;
    FSortYard& Y=Data->Quarry;
    const double Lift=(S.Deployed-Y.LastLift)/Dt;
    Y.LastLift=S.Deployed;
    const double Duration=FMath::Min(.1,double(Dt));
    const int32 N=FMath::Max(1,FMath::CeilToInt(Duration*120.-.00001));
    const double Step=Duration/N;
    for(int32 K=0;K<N;++K)
        for(int32 I=0;I<FQuarry::Count;++I)
        {
            FOre& O=Y.Loads[I];
            if(O.Delivered)
            {
                O.Age+=Step;
                continue;
            }
            BucketContact(V,S,O,Lift);
            for(int32 J=0;J<I;++J)
            {
                FOre& Other=Y.Loads[J];
                if(!Other.Delivered) Strike(Other,O);
            }
            RollOre(O,Step);
            const FVector ToGoal=O.P-FQuarry::Goal();
            if(FMath::Abs(ToGoal.X)<=FQuarry::GoalHalf().X &&
               FMath::Abs(ToGoal.Y)<=FQuarry::GoalHalf().Y)
            {
                O.Delivered=true;
                O.V=FVector::ZeroVector;
                ++Y.Score;
            }
        }
    Y.Dirty=true;
}

void FSortYard::Render()
{
    if(!Dirty) return;
    Dirty=false;
    for(FOre& O:Loads)
    {
        if(!O.Mesh.IsValid()) continue;
        const bool Show=Enabled&&(!O.Delivered||O.Age<.84);
        if(O.Mesh->IsVisible()!=Show) O.Mesh->SetVisibility(Show);
        if(!Show) continue;
        const double In=Ramp(0.,.84,O.Age);
        const FVector P=O.P+FVector(5.*In,0.,-2.38*In*In);
        O.Mesh->SetWorldScale3D(FVector(O.Radius*(1.-.8*In)));
        O.Mesh->SetWorldLocationAndRotation(P*100.,O.Q);
    }
}
}
