#include "DriveTowDynamics.h"

namespace OD::Hauling
{
bool Aligned(const FState& S,const FSpec& V,const FState& Trailer)
{
    const FVector Delta=Trailer.Rot.UnrotateVector(Pin(S,V)-Eye(Trailer));
    return S.Grounded && S.Speed<2.4f && FMath::Abs(Delta.X)<1.27 && FMath::Abs(Delta.Y)<.87 &&
        FMath::Abs(Delta.Z)<.68 && (S.Rot.GetForwardVector()|Trailer.Rot.GetForwardVector())>.865;
}

void Snap(FState& Trailer,const FState& Truck,const FSpec& Tractor)
{
    Trailer=FState();
    Trailer.Rot=Truck.Rot;
    Trailer.Pos=Pin(Truck,Tractor)-Truck.Rot.GetUpVector()*PinHeight;
    Trailer.Vel=Truck.Vel;
    Trailer.Grounded=true;
    Trailer.GearDown=0;
}

void Follow(FState& T,const FSpec& Cargo,FState& S,const FSpec& Tractor,const FControls& Input,
            const FRules& Rules,float Dt,FProbe Probe)
{
    // S.Pos is the tractor axle midpoint. T.Pos is the trailer datum under
    // its kingpin, while T.Vel is the velocity of its centre of mass.
    const FVector Z=FVector::UpVector;
    const FVector F=T.Rot.GetForwardVector().GetSafeNormal2D();
    const FVector R=Z^F;
    const FVector Nose=S.Rot.GetForwardVector().GetSafeNormal2D();
    const FVector Hitch=Pin(S,Tractor);
    const double TruckArm=Tractor.Wheelbase*.5;
    const double PinArm=CenterToPin;
    const double Axle=TandemX-PinArm;
    const double InvTruck=1./Tractor.Mass,InvCargo=1./Cargo.Mass;
    const double TruckYaw=.43*12.*InvTruck/(Tractor.Length*Tractor.Length+Tractor.Width*Tractor.Width);
    const double CargoYaw=12.*InvCargo/(Cargo.Length*Cargo.Length+Cargo.Width*Cargo.Width);
    double Rate=T.Omega.Z;
    double Along=T.Vel|F;
    const double Lateral=(T.Vel|R)-Rate*Axle;
    const double Grip=T.Grounded?9.81*Cargo.Grip*(1.-.25*Rules.Wet):0.;
    const double Brake=Input.Handbrake?1.:Input.Brake*(Along>0?1.:0.)+Input.Gas*(Along<0?1.:0.);
    const double Resistance=.068+.00027*Along*Along;
    const double Drag=FMath::Clamp(-Along/Dt,-Resistance-Brake*Grip,Resistance+Brake*Grip);
    const double Corner=FMath::Sqrt(FMath::Max(0.,Grip*Grip-Drag*Drag));
    const double Side=FMath::Clamp(-Lateral*12.,-Corner,Corner);
    T.Vel+=(F*(Drag-9.81*Rules.Gravity*T.Rot.GetForwardVector().Z)+R*Side)*Dt;
    Rate-=Side*Axle*CargoYaw*Cargo.Mass*Dt;

    // Constrain relative velocity at the pin in the ground plane. The two
    // off-centre arms couple yaw into the impulse, including in reverse.
    const FVector A=-(Z^Nose)*TruckArm,B=R*PinArm;
    const FVector Error=S.Vel+A*S.Omega.Z-T.Vel-B*Rate;
    const double Kxx=InvTruck+InvCargo+TruckYaw*A.X*A.X+CargoYaw*B.X*B.X;
    const double Kyy=InvTruck+InvCargo+TruckYaw*A.Y*A.Y+CargoYaw*B.Y*B.Y;
    const double Kxy=TruckYaw*A.X*A.Y+CargoYaw*B.X*B.Y;
    const double Det=Kxx*Kyy-Kxy*Kxy;
    FVector Impulse((Kyy*Error.X-Kxy*Error.Y)/Det,(Kxx*Error.Y-Kxy*Error.X)/Det,0);
    Impulse=Impulse.GetClampedToMaxSize(Tractor.Mass*FMath::Max(.65,38.*Dt));
    S.Vel-=Impulse*InvTruck;
    S.Omega-=S.Support*((A|Impulse)*TruckYaw);
    T.Vel+=Impulse*InvCargo;
    Rate+=(B|Impulse)*CargoYaw;
    const double Delta=FMath::Atan2((Nose^F).Z,Nose|F);
    const double Gap=FMath::Clamp(Delta+Rate*Dt,-1.16,1.16);
    if (FMath::Abs(Gap)>=1.159 && Rate*Gap>0) Rate=0;
    const FVector Heading=FQuat(Z,Gap).RotateVector(Nose);
    T.Omega=Z*Rate;
    T.Slip=FMath::RadiansToDegrees(float(Gap));
    T.GearDown=FMath::Max(0.f,T.GearDown-Dt*1.61f);

    // A second support plane under the tandem lets the cab crest a hill
    // before the payload. Sample the four tyres independently on a bank.
    const FVector SideAxis=Z^Heading;
    const FVector PinBase=Hitch-Z*PinHeight;
    const FVector Bogie=PinBase-Heading*TandemX;
    double Height[4],Average=0;
    int Contacts=0;
    for (int I=0;I<4;++I)
    {
        const FVector Wheel=Bogie+Heading*(I<2?.561:-.561)+SideAxis*(I%2?1.041:-1.041);
        const FGround Hit=Probe(Wheel+Z*3.2,-Z,7.5f);
        const bool Touch=Hit.Hit && Hit.Surface!=ESurface::Water;
        Height[I]=Touch?Hit.Point.Z:Wheel.Z-.85;
        Average+=Height[I]*.25;
        T.Wheels[I].Contact=Touch;
        if (Touch) ++Contacts;
    }
    T.Grounded=Contacts>=2;
    const double Pitch=FMath::Clamp(FMath::Atan2(PinBase.Z-Average,TandemX),-.59,.59);
    const double Bank=FMath::Clamp(FMath::Atan2(Height[0]-Height[1]+Height[2]-Height[3],4.164),-.39,.39);
    const double Roll=FMath::Clamp(Bank-T.Slip*.00027,-.39,.39);
    FRotator Target(FMath::RadiansToDegrees(Pitch),Heading.Rotation().Yaw,FMath::RadiansToDegrees(Roll));
    const FRotator Previous=T.Rot.Rotator();
    Target.Pitch=FMath::Lerp(Previous.Pitch,Target.Pitch,1.-FMath::Exp(-Dt*18.));
    Target.Roll=FMath::Lerp(Previous.Roll,Target.Roll,1.-FMath::Exp(-Dt*14.));
    T.Rot=Target.Quaternion();
    T.Pos=Hitch-T.Rot.GetUpVector()*PinHeight;
    T.Vel.Z=S.Vel.Z;
    T.Speed=float(T.Vel.Size());
    Along=T.Vel|Heading;
    for (int I=0;I<4;++I)
    {
        FWheel& W=T.Wheels[I];
        const double Y=I%2?1.041:-1.041;
        const FVector Base=T.Pos+T.Rot.RotateVector(FVector(-TandemX+(I<2?.561:-.561),Y,0));
        W.Travel=FMath::Clamp(float(Height[I]-Base.Z),-.5f*Cargo.Travel,.5f*Cargo.Travel);
        W.Compression=.5f+W.Travel/Cargo.Travel;
        W.Load=W.Contact?Cargo.Mass*1.45f:0;
        W.Speed=float(Along-Y*Rate);
        W.Spin+=W.Speed*Dt/Cargo.WheelRadius;
    }
}

bool Cable(FState& S,const FSpec& Tractor,FState& Car,const FSpec& Other,float Dt)
{
    const FVector From=Fairlead(S);
    S.Anchor=RecoveryPoint(Car,Other);
    const FVector Delta=S.Anchor-From;
    const double Distance=Delta.Size();
    if (Distance>52. || Distance<.1 || S.CrashTime>0 || Car.CrashTime>0) return false;
    const FVector Axis=Delta/Distance;
    const FVector ArmA=From-S.Pos,ArmB=S.Anchor-Car.Pos;
    const double Separation=(Car.Vel+(Car.Omega^ArmB)-S.Vel-(S.Omega^ArmA))|Axis;
    // The winch takes up slack without pushing. Damping and a reel-speed
    // limit prevent a hard snap as the hook first reaches the bumper.
    S.CableLength=FMath::Max(2.85f,S.CableLength-Dt*5.4f);
    const double Stretch=FMath::Max(0.,Distance-S.CableLength);
    const double Demand=Stretch>0?FMath::Max(0.,Stretch*29.+Separation*7.6):0.;
    const double Reduced=Other.Mass*Tractor.Mass/(Other.Mass+Tractor.Mass);
    const double Tension=FMath::Min(Demand*Reduced,Tractor.Mass*7.4);
    const FVector Pull=Axis*(Tension*Dt);
    S.Trim=FMath::FInterpTo(S.Trim,float(Tension/(Tractor.Mass*7.4)),Dt,9.f);
    S.Vel+=Pull/Tractor.Mass;
    Car.Vel-=Pull/Other.Mass;
    S.Omega+=S.Support*(((ArmA^Pull)|S.Support)*3./(Tractor.Mass*Tractor.Length*Tractor.Length));
    Car.Omega-=Car.Support*(((ArmB^Pull)|Car.Support)*8./(Other.Mass*Other.Length*Other.Length));
    if (Tension>0) Car.Pulled=S.Pulled=true;
    return true;
}
}

