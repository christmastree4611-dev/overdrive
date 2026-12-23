#pragma once

#include "DriveTypes.h"
#include "VehicleGeometry.h"

namespace OD::Coachwork {
// The hub, bar and seat live in the chassis frame. The same pair of rigid limb
// lengths is used for the rest mesh and for the moving two-link leg/arm solver.
struct FBikeRig
{
    enum ELink { SleeveL,SleeveR,CuffL,CuffR,ThighL,ThighR,CalfL,CalfR,Body,Helmet,Hands,Bars,Count };
    struct FSpan { P Start=O,End=O; } Rest[Body];
    FTransform Motion[Count];
    P Hip=O,Head=O,Pin=O;
    double Scale=0.,Tuck=0.,Lift=0.,Weight=0.,Look=0.;
    double Advance=0.,Release=0.,PriorCharge=0.;
    bool Sport=false,Trail=false,Pedal=false,Quad=false;
    double WheelRatio=0.;

    static FTransform Frame(P Start,P End)
    {
        const P Delta=End-Start;
        return FTransform(Delta.ToOrientationQuat(),Start*100.,P(FMath::Max(.01,Delta.Size()),1,1));
    }
    static FTransform Pivot(P Anchor,FQuat Turn,P Slide=O)
    {
        return FTransform(Turn,(Anchor+Slide-Turn.RotateVector(Anchor))*100.);
    }
    void Bend(int First,int Last,P A,P B,P Pole)
    {
        const FSpan& Upper=Rest[First];
        const FSpan& Lower=Rest[Last];
        const double L1=(Upper.End-Upper.Start).Size(),L2=(Lower.End-Lower.Start).Size();
        const P Span=B-A;
        const double Reach=FMath::Max(.071,Span.Size());
        const P Along=Span/Reach;
        const P Swing=(Pole-Along*(Pole|Along)).GetSafeNormal();
        const double Slide=FMath::Clamp(.5*(Reach+(L1*L1-L2*L2)/Reach),Reach*.087,Reach*.913);
        // A small soft limit preserves flex at full lock. Any excess reach is
        // distributed along the two local X axes rather than opening the elbow.
        const double Offset=FMath::Sqrt(FMath::Max(.001225,L1*L1-Slide*Slide));
        const P Mid=A+Along*Slide+Swing*Offset;
        Motion[First]=Frame(A,Mid);
        Motion[Last]=Frame(Mid,B);
    }
    P Pelvis(P Seat) const
    {
        return Motion[Body].TransformPosition(Seat*100.)*.01;
    }
    P HeadMotion() const
    {
        return Motion[Helmet].TransformPosition(Head*100.)*.01-Head;
    }
    FQuat WheelAngle(double Steering) const
    {
        return FQuat(X,FMath::Clamp(-Steering*WheelRatio,-1.573,1.573));
    }
    void Drive(const FState& S,double StepSize,P Shift)
    {
        // Harnesses restrain the hips. Deceleration loads the shoulders,
        // lateral force leans the driver and the helmet turns into the bend.
        const double Yaw=S.Rot.UnrotateVector(S.Omega).Z;
        const double Angle=FMath::DegreesToRadians(double(S.Steer));
        const double SideForce=FMath::Clamp(S.Lateral*.059,-1.,1.);
        const double Force=FMath::Clamp(-S.Accel*.081,-1.,1.);
        const double Glance=FMath::Clamp(Angle*.461+Yaw*.154,-.583,.583);
        const double Brake=Force>0.?Force*.087:Force*.043;
        const double Lateral=.067*SideForce-.022*Glance;
        Tuck=Lerp(Tuck,Brake,StepSize);
        Weight=Lerp(Weight,Lateral,StepSize);
        Look=Lerp(Look,Glance,StepSize);
        const FQuat Lean=FQuat(X,Weight)*FQuat(Y,Tuck);
        const FQuat Orientation=FQuat(Z,Look)*FQuat(X,Weight*.44-Angle*.213)*FQuat(Y,Tuck*.46);
        Motion[Body]=Pivot(Hip,Lean,Shift);
        const P Neck=Head-P(.027,0,.139)*Scale;
        Motion[Helmet]=Pivot(Neck,Orientation,Pelvis(Neck)-Neck);
        Motion[Hands]=Pivot(Pin,WheelAngle(S.Steer),Shift);
        for (int Side=0;Side<2;Side++)
        {
            const double Sign=Side?1.:-1.;
            const P Shoulder=Pelvis(Rest[SleeveL+Side].Start);
            const P Palm=Motion[Hands].TransformPosition(Rest[CuffL+Side].End*100.)*.01;
            const P Pole(-.046,Sign*(.071+.041*FMath::Abs(Angle)),-.138);
            Bend(SleeveL+Side,CuffL+Side,Shoulder,Palm,Pole);
        }
    }
    void Step(const FState& S,double Dt,double Crank=0.,P SeatShift=O)
    {
        const double StepSize=1.-FMath::Exp(-FMath::Max(0.,Dt)*13.);
        if (WheelRatio>0.)
        {
            Drive(S,StepSize,SeatShift);
            return;
        }
        const double Roll=FMath::Clamp(S.Lean/52.,-1.,1.);
        const double Limit=Sport?.086:Pedal?.109:.171;
        const double Fast=Sat((S.Speed-7.)/(Pedal?9.:29.));
        const double Pull=FMath::Clamp(S.Accel*.096,-1.,1.);
        const double Turn=FMath::DegreesToRadians(FMath::Clamp(double(S.Steer),-47.,47.));
        const double Rise=FMath::Max(0.,.5*(S.Wheels[0].Travel+S.Wheels[2].Travel));
        double TuckTarget=Fast*Limit+Pull*(Sport?.039:.074);
        double LeanTarget=(Quad?-.29:Trail?.113:Sport?-.291:-.138)*(Quad?Sat(S.Speed*.083)*Turn*2.:Roll);
        const double Unload=Trail&&!S.Grounded?Sat(S.Speed*.107):0.;
        double LiftTarget=FMath::Min(.134,Rise*(Trail?.571:.193)+.093*Unload);
        double SlideTarget=-LiftTarget*.437;
        if (Pedal)
        {
            const bool Reclined=Head.X<Hip.X;
            const bool LowBars=Head.X-Hip.X>.404;
            const double Charge=Sat(S.HopCharge);
            const double Manual=Ease(S.ManualTime*5.);
            const double Effort=Sat(S.Sprint)*(1.-Charge);
            const double Stroke=Effort*FMath::Sin(Crank);
            const double Pump=Effort*(1.-Ease(S.PedalTime*3.68));
            // Releasing the preloaded hop extends the rider off the saddle.
            // The arms and legs then flex again as both wheels touch down.
            if (!S.Grounded&&PriorCharge>Charge+.04) Release=FMath::Max(Release,PriorCharge);
            PriorCharge=Charge;
            Release=FMath::Max(0.,Release-FMath::Max(0.,Dt)*(S.Grounded?9.:2.81));
            if (Reclined)
            {
                // The recumbent shell and headrest constrain hip travel.
                LiftTarget=SlideTarget=0.;
                TuckTarget=.019*Fast+.053*Effort+.031*Pump;
                LeanTarget=.027*Stroke;
            }
            else
            {
                const double Height=LowBars?.524:1.;
                LiftTarget=(.076*Effort+.018*Pump+.132*Release+.031*Manual)*Height-.022*Charge;
                SlideTarget=.093*Charge+.083*Effort-.126*Manual-.033*Release;
                TuckTarget+=Height*(.262*Charge+.119*Effort+.052*Pump-.103*Release-.064*Manual);
                LeanTarget+=Stroke*.084;
            }
        }
        Tuck=Lerp(Tuck,TuckTarget,StepSize);
        Weight=Lerp(Weight,LeanTarget,StepSize);
        Look=Lerp(Look,Turn*.421+Roll*(Sport?.376:.243),StepSize);
        Lift=Lerp(Lift,LiftTarget,StepSize);
        Advance=Lerp(Advance,SlideTarget,StepSize);
        const FQuat RiderTurn=FQuat(X,Weight)*FQuat(Y,Tuck);
        const P Balance(Advance,-Weight*.167,Lift);
        Motion[Body]=Pivot(Hip,RiderTurn,Balance);
        auto BodyPoint=[&](P Point){return Motion[Body].TransformPosition(Point*100.)*.01;};
        const P Neck=Head-Z*(.105*Scale);
        const FQuat Scan=FQuat(Z,Look)*FQuat(X,-Weight*.424)*FQuat(Y,-Tuck*.745);
        Motion[Helmet]=Pivot(Neck,Scan*RiderTurn,BodyPoint(Neck)-Neck);
        Motion[Bars]=Pivot(Pin,FQuat(P(-.239,0,.971).GetSafeNormal(),Turn));
        Motion[Hands]=Motion[Bars];
        for (int Side=0;Side<2;Side++)
        {
            const double Sign=Side?1.:-1.;
            const P Shoulder=BodyPoint(Rest[SleeveL+Side].Start);
            const P Palm=Motion[Bars].TransformPosition(Rest[CuffL+Side].End*100.)*.01;
            const P Elbow(-.089,Sign*(.046+.027*FMath::Abs(Weight)),-.103);
            Bend(SleeveL+Side,CuffL+Side,Shoulder,Palm,Elbow);
            if (Pedal) continue;
            const P Pelvis=BodyPoint(Rest[ThighL+Side].Start);
            const P Boot=Rest[CalfL+Side].End;
            const double Out=Sport?FMath::Max(0.,-Weight*Sign)*.814:0.;
            const P Knee(.194,Sign*(.052+Out),.082);
            Bend(ThighL+Side,CalfL+Side,Pelvis,Boot,Knee);
        }
    }
};
}
