#include "DriveContact.h"

namespace OD::VehicleContact
{
// Rounded boxes carry the bumpers, sills and corners at their real spacing.
// The core is inset by Radius. Each support plane then expands by Radius.
struct FBox
{
    FVector Center, Axis[3], Extent;
    double Radius;

    double Span(const FVector& N) const
    {
        return Radius+Extent.X*FMath::Abs(Axis[0]|N)+Extent.Y*FMath::Abs(Axis[1]|N)
            +Extent.Z*FMath::Abs(Axis[2]|N);
    }

    // Interval occupied by the contact face, projected onto a tangent.
    // Near-parallel panels share a short patch before pivoting on a corner.
    void Face(const FVector& N,const FVector& Tangent,double& Min,double& Max) const
    {
        double Middle=Center|Tangent, Half=0;
        for (int I=0;I<3;++I)
        {
            const double Facing=Axis[I]|N;
            const double Share=FMath::Clamp((FMath::Abs(Facing)*Extent[I]-.017)/.073,0.,1.);
            const double Along=(Axis[I]|Tangent)*Extent[I];
            Middle+=FMath::Sign(Facing)*Share*Along;
            Half+=(1.-Share)*FMath::Abs(Along);
        }
        Min=Middle-Half;
        Max=Middle+Half;
    }
};

struct FShell
{
    FBox Boxes[2];
    int Count=0;
    FVector Com;
    double InvMass;

    FShell(const FState& S,const FSpec& V,const FVector& Support)
    {
        const double L=V.Length,W=V.Width,H=V.Height;
        const bool Bike=V.Kind==EKind::Bike;
        const bool Floating=V.Sea() || (V.Kind==EKind::Amphibian && S.InWater);
        const bool Flying=V.Air() || (V.Ability==TEXT("wings") && S.Engaged);
        const bool Hover=V.Kind==EKind::Hover;
        const FVector Z=Support.IsZero()?S.Rot.GetUpVector():Support;
        const FVector X=Support.IsZero()?S.Rot.GetForwardVector():
            FVector::VectorPlaneProject(S.Rot.GetForwardVector(),Z).GetSafeNormal(1.e-8,S.Rot.GetRightVector());
        const FVector Y=Z^X;
        const FVector Datum=S.Pos+Y*(Bike?.16*FMath::Sin(FMath::DegreesToRadians(S.Lean)):0.);
        auto Add=[&](double Mid,double Length,double Width,double Height,double Round)
        {
            const double Radius=FMath::Min(Round,.48*FMath::Min3(Length,Width,Height));
            Boxes[Count++]={Datum+Z*Mid,{X,Y,Z},FVector(Length,Width,Height)*.5-FVector(Radius),Radius};
        };
        if (Flying)
        {
            const bool Balloon=V.Ability==TEXT("airship");
            const bool Rotor=V.Kind==EKind::Heli;
            const bool Fabric=V.Ability==TEXT("canopy") || V.Ability==TEXT("paramotor");
            const double Cabin=Balloon?W*.87:Fabric?1.1:Rotor?FMath::Min(W*.92,H*.79):
                FMath::Min(W*.85,FMath::Max(1.04,FMath::Min(H*.8,L*.195)));
            Add(H*(Balloon?.56:Fabric?.19:.45),L*(Fabric?.73:.93),Cabin,H*(Fabric?.34:Balloon?.80:.66),Cabin*.34);
            if (!Rotor && W>Cabin*1.4)
                Add(H*(Fabric?.92:.45),L*(Fabric?.61:.19),W*.95,FMath::Max(.28,H*.115),.28);
        }
        else if (Floating) Add(H*.21,L*.96,W*.94,H*.76,W*.23);
        else if (Hover) Add(H*.26-.21,L*.96,W*.97,H*.84,W*.18);
        else if (V.Ability==TEXT("combine"))
        {
            // The reel is wider than the hopper. Another vehicle can run
            // alongside the rear tyres until it reaches the cutting head.
            Add(1.81,6.92,3.42,3.46,.39);
            Boxes[0].Center-=X*.53;
            const double Lift=.361*(1.-S.Deployed);
            const double Fore=1.794+1.84*FMath::Cos(Lift)+.12*FMath::Sin(Lift);
            const double Level=.879+1.84*FMath::Sin(Lift)-.12*FMath::Cos(Lift);
            Add(Level,2.04,W*.993,1.38,.14);
            Boxes[1].Center+=X*Fore;
        }
        else if (V.Ability==TEXT("hinge"))
        {
            // Follow both rigid halves around the articulation pin.
            for (int End:{1,-1})
            {
                Add(H*.45,L*.53,W*.986,H*.84,W*.157);
                FBox& Part=Boxes[Count-1];
                const FQuat Bend(Z,FMath::DegreesToRadians(double(S.Steer)*End));
                Part.Axis[0]=Bend.RotateVector(X);
                Part.Axis[1]=Bend.RotateVector(Y);
                Part.Center+=Part.Axis[0]*(End*L*.23);
            }
        }
        else Add(H*.455,L*.985,W*(Bike?.89:.987),H*.85,W*(Bike?.34:.155));

        Com=Flying || Floating || Hover?Boxes[0].Center:
            Datum+X*(V.Wheelbase*(V.Bias-.5))+Z*FMath::Clamp(double(V.ComHeight),H*.23,H*.58);
        if (V.Ability==TEXT("hinge"))
            Com+=Y*(.5*V.Wheelbase*FMath::Sin(FMath::DegreesToRadians(double(S.Steer))));
        InvMass=1./FMath::Max(1.f,V.Mass);
    }
};

struct FPatch
{
    FVector Normal, Point, Tangent;
    double Depth=0, Half=0, Time=2;
};

// Swept separating axes. At 120 Hz crossing jets and a narrow bike can
// already be on the other side of the shallowest plane in one fixed step.
static bool Intersect(const FBox& A,const FBox& B,const FVector& Travel,bool Planar,FPatch& Best)
{
    const FVector D=B.Center-A.Center;
    double Enter=0, Exit=1, Depth=1.e20;
    FVector Now=FVector::ZeroVector, First=FVector::ZeroVector;
    auto Plane=[&](const FVector& N)
    {
        const double Extent=A.Span(N)+B.Span(N);
        const double End=D|N, Delta=Travel|N, Start=End+Delta;
        const double Pen=Extent-FMath::Abs(End);
        if (Pen<=0 && FMath::Abs(Start)>=Extent && Start*End>=0) return false;
        if (FMath::Abs(Delta)>1.e-9)
        {
            const double Crossing=FMath::Sign(Delta)*Extent;
            const double In=(Start-Crossing)/Delta, Out=(Start+Crossing)/Delta;
            if (In>Enter)
            {
                Enter=In;
                First=Delta>0?N:-N;
            }
            Exit=FMath::Min(Exit,Out);
            if (Exit<Enter) return false;
        }
        if (Pen<Depth-1.e-6)
        {
            Depth=Pen;
            Now=(End>0 || (End==0 && Delta>=0))?N:-N;
        }
        return true;
    };
    if (Planar && FMath::Abs(D|A.Axis[2])>=A.Span(A.Axis[2])+B.Span(A.Axis[2])) return false;
    if (!Plane(A.Axis[0]) || !Plane(B.Axis[0]) || !Plane(A.Axis[1]) || !Plane(B.Axis[1]) ||
        (!Planar && !Plane(A.Axis[2]))) return false;
    if (!Planar)
    {
        if (!Plane(B.Axis[2])) return false;
        for (const FVector& U:A.Axis)
            for (const FVector& V:B.Axis)
            {
                FVector N=U^V;
                if (N.Normalize(1.e-7) && !Plane(N)) return false;
            }
    }

    // A rounded corner can still miss another corner when all the face
    // projections overlap. Include the closest core vertex/edge directions.
    auto Corners=[&](const FBox& P,const FBox& Q,const FVector& Offset)
    {
        for (int I=0;I<(Planar?4:8);++I)
        {
            const FVector V=Offset+P.Axis[0]*(I&1?P.Extent.X:-P.Extent.X)+P.Axis[1]*(I&2?P.Extent.Y:-P.Extent.Y)
                +P.Axis[2]*(Planar?0.:I&4?P.Extent.Z:-P.Extent.Z);
            FVector N=V;
            for (int K=0;K<3;++K)
            {
                const double T=V|Q.Axis[K];
                N-=Q.Axis[K]*((Planar && K==2)?T:FMath::Clamp(T,-Q.Extent[K],Q.Extent[K]));
            }
            if (N.Normalize(1.e-8) && !Plane(N)) return false;
        }
        return true;
    };
    const FVector Offset=D+Travel*(Enter>0?1.-Enter:0.);
    if (!Corners(A,B,-Offset) || !Corners(B,A,Offset)) return false;
    if (Enter>0)
    {
        Now=First;
        Depth=A.Span(Now)+B.Span(Now)-(D|Now);
    }
    if (Depth<=0 || Enter>Best.Time || (Enter==Best.Time && Depth<=Best.Depth)) return false;

    FVector T=A.Axis[2]^Now;
    if (!T.Normalize(1.e-5)) T=(A.Axis[0]^Now).GetSafeNormal();
    const FVector Up=Now^T;
    auto Overlap=[&](const FVector& Axis,double* Half)
    {
        double AMin,AMax,BMin,BMax;
        A.Face(Now,Axis,AMin,AMax);
        B.Face(-Now,Axis,BMin,BMax);
        const double Start=FMath::Max(AMin,BMin), End=FMath::Min(AMax,BMax);
        if (Half) *Half=FMath::Max(0.,(End-Start)*.5);
        return (Start+End)*.5;
    };
    Best.Normal=Now;
    Best.Time=Enter;
    Best.Depth=Depth;
    Best.Point=Now*((A.Center|Now)+A.Span(Now)-.5*Depth)+T*Overlap(T,&Best.Half)+Up*Overlap(Up,nullptr);
    Best.Tangent=T;
    return true;
}

// Inverse inertia of a chassis in its own frame. Suspension resists roll
// and dive. Blending toward a larger effective inertia at very high closing
// speeds avoids spinning a light vehicle several turns in one collision.
struct FInertia
{
    const FBox& Box;
    FVector Inverse;
    FInertia(const FShell& Shell,const FSpec& V,double Speed,bool Grounded):Box(Shell.Boxes[0])
    {
        const double L=V.Length,W=V.Width,H=V.Height;
        auto Axis=[&](double Area,double Support,double Limit)
        {
            const double Physical=12.*Support/Area;
            const double Safe=2.*Limit/(FMath::Max(1.,Speed)*FMath::Sqrt(Area));
            return Shell.InvMass*FMath::Min(Physical,Safe);
        };
        Inverse=FVector(Axis(W*W+H*H,Grounded?.24:.83,2.65),Axis(L*L+H*H,Grounded?.28:.87,2.3),
            Axis(L*L+W*W,.95,3.85));
    }
    FVector Apply(const FVector& Torque) const
    {
        return Box.Axis[0]*((Torque|Box.Axis[0])*Inverse.X)+Box.Axis[1]*((Torque|Box.Axis[1])*Inverse.Y)
            +Box.Axis[2]*((Torque|Box.Axis[2])*Inverse.Z);
    }
};

struct FImpulse
{
    FVector Direction, SpinA, SpinB;
    double Mass=0, Total=0;

    void Init(const FVector& Axis,const FVector& LeverA,const FVector& LeverB,const FInertia& IA,
        const FInertia& IB,double InvMass)
    {
        Direction=Axis;
        const FVector TorqueA=LeverA^Axis,TorqueB=LeverB^Axis;
        SpinA=IA.Apply(TorqueA);
        SpinB=IB.Apply(TorqueB);
        Mass=1./(InvMass+(TorqueA|SpinA)+(TorqueB|SpinB));
    }
};

struct FSample
{
    FVector LeverA, LeverB;
    FImpulse Push, Rub, Lift;
    double Closing=0, Rebound=0;

    FVector Relative(const FState& A,const FState& B) const
    {
        return A.Vel-B.Vel+(A.Omega^LeverA)-(B.Omega^LeverB);
    }
};
}

namespace OD
{
bool ResolveContact(FState& A,const FSpec& VA,FState& B,const FSpec& VB,float Dt,FVehicleContact& Out)
{
    using namespace VehicleContact;
    if (Dt<=0) return false;
    const FVector Travel=(A.Vel-B.Vel)*Dt;
    const auto RangeSq=[](const FSpec& V)
    {
        return FMath::Square(V.Length*.5)+FMath::Square(V.Width*.5+.17)+FMath::Square(V.Height+.15);
    };
    const FVector Closest=FMath::ClosestPointOnSegment(A.Pos,B.Pos,B.Pos+Travel);
    if (FVector::DistSquared(A.Pos,Closest)>2.*(RangeSq(VA)+RangeSq(VB))) return false;

    // Parked and riding vehicles share a road normal. This keeps parallel
    // doors sliding along each other even through camber and dive changes.
    const FVector Shared=A.Support+B.Support;
    const bool Planar=A.Grounded && B.Grounded && A.CrashTime<=0 && B.CrashTime<=0 &&
        (A.Support|B.Support)>.80 && FMath::Abs((A.Pos-B.Pos)|Shared)<FMath::Min(VA.Height,VB.Height)*1.32;
    const FVector Up=Planar?Shared.GetSafeNormal():FVector::ZeroVector;
    const FShell SA(A,VA,Up), SB(B,VB,Up);
    FPatch Patch;
    for (int I=0;I<SA.Count;++I)
        for (int J=0;J<SB.Count;++J)
            Intersect(SA.Boxes[I],SB.Boxes[J],Travel,Planar,Patch);
    if (Patch.Depth<=0) return false;

    const FVector N=Patch.Normal,T=Patch.Tangent,Q=N^T;
    const double InvMass=SA.InvMass+SB.InvMass;
    const double Ratio=SA.InvMass/InvMass;
    // Split position repair from velocity response. Stack correction is
    // mass weighted and never adds kinetic energy to a resting pair.
    const double Move=FMath::Min(Patch.Depth,Patch.Time>0?Patch.Depth:.65);
    const FVector ShiftA=-N*(Move*Ratio), ShiftB=N*(Move*(1.-Ratio));
    A.Pos+=ShiftA;
    B.Pos+=ShiftB;
    Out.Normal=N;
    Out.PointA=Patch.Point+N*(Patch.Depth*.5)+ShiftA;
    Out.PointB=Patch.Point-N*(Patch.Depth*.5)+ShiftB;
    Out.Ratio=Ratio;
    Out.Hit=0;
    const int Count=Patch.Half>.22?2:1;
    FSample Samples[2];
    for (int I=0;I<Count;++I)
    {
        FSample& Sample=Samples[I];
        const FVector Offset=T*(Count==1?0.:I==0?-.82*Patch.Half:.82*Patch.Half);
        Sample.LeverA=Out.PointA+Offset-(SA.Com+ShiftA);
        Sample.LeverB=Out.PointB+Offset-(SB.Com+ShiftB);
        Sample.Closing=Sample.Relative(A,B)|N;
        Out.Hit=FMath::Max(Out.Hit,Sample.Closing);
    }
    if (Out.Hit<=1.e-5) return false;

    const FInertia IA(SA,VA,Out.Hit*Ratio,A.Grounded),IB(SB,VB,Out.Hit*(1.-Ratio),B.Grounded);
    const double Bounce=.185*FMath::Clamp((Out.Hit-.7)*.3,0.,1.)/(1.+Out.Hit*.018);
    const double Slip=FMath::Abs((A.Vel-B.Vel)|T);
    const double Friction=(VA.Sea() && VB.Sea()?.18:.115)+.14/(1.+Slip);
    for (int I=0;I<Count;++I)
    {
        FSample& Sample=Samples[I];
        Sample.Push.Init(N,Sample.LeverA,Sample.LeverB,IA,IB,InvMass);
        Sample.Rub.Init(T,Sample.LeverA,Sample.LeverB,IA,IB,InvMass);
        if (!Planar) Sample.Lift.Init(Q,Sample.LeverA,Sample.LeverB,IA,IB,InvMass);
        Sample.Rebound=FMath::Max(0.,Sample.Closing*Bounce);
    }

    const FVector BeforeA=A.Vel,BeforeB=B.Vel;
    auto Apply=[&](FImpulse& Axis,double Total)
    {
        const double Change=Total-Axis.Total;
        Axis.Total=Total;
        A.Vel-=Axis.Direction*(Change*SA.InvMass);
        B.Vel+=Axis.Direction*(Change*SB.InvMass);
        A.Omega-=Axis.SpinA*Change;
        B.Omega+=Axis.SpinB*Change;
    };
    // Solve the two normal forces together. This avoids a spurious yaw
    // impulse on square hits, including a very light car hitting a truck.
    const double Coupling=Count==2?InvMass+(Samples[0].Push.SpinA|(Samples[1].LeverA^N))
        +(Samples[0].Push.SpinB|(Samples[1].LeverB^N)):0.;
    for (int Pass=0;Pass<3;++Pass)
    {
        FSample& Left=Samples[0];
        const double K11=1./Left.Push.Mass;
        const double AimLeft=(Left.Relative(A,B)|N)+Left.Rebound+K11*Left.Push.Total;
        if (Count==1) Apply(Left.Push,FMath::Max(0.,AimLeft/K11));
        else
        {
            FSample& Right=Samples[1];
            const double K22=1./Right.Push.Mass;
            const double L=AimLeft+Coupling*Right.Push.Total;
            const double R=(Right.Relative(A,B)|N)+Right.Rebound+K22*Right.Push.Total+Coupling*Left.Push.Total;
            const double Det=FMath::Max(1.e-15,K11*K22-Coupling*Coupling);
            double J1=(L*K22-R*Coupling)/Det, J2=(R*K11-L*Coupling)/Det;
            // Contact is unilateral. Let a departing edge release, then
            // recalculate the remaining impulse about the loaded corner.
            if (J1<0) { J1=0; J2=FMath::Max(0.,R/K22); }
            else if (J2<0) { J2=0; J1=FMath::Max(0.,L/K11); }
            Apply(Left.Push,J1);
            Apply(Right.Push,J2);
        }
        for (int I=0;I<Count;++I)
        {
            FSample& Sample=Samples[I];
            auto Slide=[&](FImpulse& Axis,double Limit)
            {
                const double Step=(Sample.Relative(A,B)|Axis.Direction)*Axis.Mass;
                Apply(Axis,FMath::Clamp(Axis.Total+Step,-Limit,Limit));
            };
            const double Limit=Friction*Sample.Push.Total;
            Slide(Sample.Rub,Limit);
            if (!Planar)
            {
                const double Remaining=FMath::Sqrt(FMath::Max(0.,Limit*Limit-Sample.Rub.Total*Sample.Rub.Total));
                Slide(Sample.Lift,Remaining);
            }
        }
    }
    ReactToImpact(A,VA,A.Vel-BeforeA);
    ReactToImpact(B,VB,B.Vel-BeforeB);
    return true;
}
}

