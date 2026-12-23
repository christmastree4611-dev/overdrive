#pragma once

#include "VehicleTuning.h"
#include "VehicleGeometry.h"
#include "VehicleWindshield.h"
#include "VehicleBikeRig.h"
#include "VehicleProfiles.h"

namespace OD::Coachwork {
struct FDesign;
namespace Sprint { void Chassis(FDesign& D); }
namespace Period {
void Laurel(FDesign& D);
void Touring(FDesign& D);
inline FQuat LampAngle(double Opening) {return FQuat(Y,-.611*Ease(Opening));}
}
namespace Proa { void Hull(FDesign& D); }
namespace Outrigger { void Track(FDesign& D); }
namespace HistoricGrid {
void Number(FMesh& M,P At,P Normal,P Up,double Radius,int Value,FFinish Ink);
void Seat(FDesign& D,FMesh& M,P Hip,P Helmet,P Wheel,P Foot,double Scale,FFinish Suit);
}
void Rider(FMesh& M,FFinish Suit,P Hip,P Head,P Grip,P Pedal,double Scale=1.,bool WithLegs=true,bool WithArms=true);
inline P CanopyHand(double Sign) {return P(.021,Sign*.344,1.704);}
enum EChannel
{
    Body, Outside, Interior, RimFL, RimFR, RimRL, RimRR,
    Prop, MainRotor, TailRotor, Flame, WingL, WingR, BeaconRed, BeaconBlue,
    SteeringWheel, BrakeLamp, Parachute, TurboFanL, TurboFanR, Magnetic,
    TankRollL, TankRollR, Headlamps, Pedals, Sailcloth, Windmill,
    ThighL,ThighR,ShinL,ShinR,BootL,BootR,Drum,Turret,RotaryBeacon,Jib,Radar,
    CounterRotor,PropOther,AileronL,AileronR,Elevator,Rudder,ExternalSteer,
    CanopyMain,CanopyBrakeL,CanopyBrakeR,CanopyArmL,CanopyArmR,CanopyLineL,CanopyLineR,
    TowHead,TowDrum,TowLine,TriWingL,TriWingR,TriDuctL,TriDuctR,TriFanL,TriFanR,TriStrutL,TriStrutR,TriFloatL,TriFloatR,
    ArmFL,ArmFR,ArmRL,ArmRR,ShockFL,ShockFR,ShockRL,ShockRR,Occupant,
    AirFan,AirFanOther,FoilLeg,FoilWing,FoilScrew,PlaningFlap,
    TiltPodL,TiltPodR,TiltBladeL,TiltBladeR,
    SidecarCrew,SidecarArmL,SidecarArmR,SkiL,SkiR,SledFront,SledRear,SledTop,SledBottom,SledFrame,
    LinkFL,LinkFR,LinkRL,LinkRR,LinkML,LinkMR,RearGuard,
    TreadTopL,TreadTopR,TreadBaseL,TreadBaseR,LiftArms,LiftBucket,LiftRamL,LiftRamR,
    AeroInnerL,AeroInnerR,AeroOuterL,AeroOuterR,AeroTail,AeroProp,
    BikerStart,BikerTorso=BikerStart+int(FBikeRig::Body),BikerBars=BikerStart+int(FBikeRig::Bars),
    SpeedBrake,FloatShoe,FloatStrut,IceRight,KickL,KickR,FinL,FinR,Burner,Stabilizer,
    CaliperFL,CaliperFR,CaliperRL,CaliperRR,
    DiveL,DiveR,BagL,BagR,PackL,PackR,PlumeL,PlumeR,
    MiniArms,MiniBucket,MiniRamL,MiniRamR,SprayL,SprayR,
    FanWheelL,FanWheelR,FanGlow,FanSkirt,GyroMast,GyroBlade,
    SuitJet,CarFoilPost,CarFoilWing,CarFoilFloatL,CarFoilFloatR,ReverseLamp,
    SteeredBulbs,AxleBrakes,
    GearLegL,GearLegR,GearLegFL,GearLegFR,GearWheelL,GearWheelR,GearWheelFL,GearWheelFR,
    TurretCrew,CropHeader,CropReel,CropAuger,HeaderRamL,HeaderRamR,HingeFront,HingeRear,HingeBeam,HingeRamL,HingeRamR,
    TipBed,TipGate,TipRam,GrainBed,GrainGate,GrainRam,CropFill,TipFill,GrainFill,CropMeter,
    DoorLens,SprintNose,SprintTail,SprintFoil,
    ProaFloat,ProaPostL,ProaPostR,ProaFoilL,ProaFoilR,ProaRudder,ProaSeat,ProaBubble,ProaSheetInner,ProaSheetOuter,
    LampPod,LampLens,HoodLid,BootLid
};
inline bool IsLid(int Id){return Id==HoodLid||Id==BootLid;}
namespace Sprint {
// The front and rear slides share their stroke with the wheel contact model.
// While servicing, expose both axle pickups at full extension for the crew.
inline double Stroke(double Deployment,double Service=0.)
{
    return .55*Sat(Deployment)*(1.-Ease((Service-.021)/.158)+Ease((Service-.831)/.156));
}
inline P Shift(int Id,double Travel)
{
    switch (Id)
    {
        case SprintNose: case Headlamps:
        case RimFL: case RimFR: case LinkFL: case LinkFR: case CaliperFL: case CaliperFR:
            return -X*(100.*Travel);
        case SprintTail: case SprintFoil: case BrakeLamp: case ReverseLamp:
        case RimRL: case RimRR: case LinkRL: case LinkRR: case CaliperRL: case CaliperRR:
            return X*(100.*Travel);
        default: return O;
    }
}
inline FQuat Wing(double Travel)
{
    return FQuat(Y,Travel*.614);
}
}
namespace Vale {
inline bool Machine(int Id){return Id>=CropHeader&&Id<=GrainRam;}
inline P HeaderPin(){return P(1.794,0,.879);}
inline P CutterAxis(){return P(3.922,0,.903);}
inline P AugerAxis(){return P(3.056,0,.578);}
inline P CylinderRoot(double Sign){return P(1.529,Sign*.529,.514);}
inline P CylinderEnd(double Sign){return P(2.814,Sign*.529,.326);}
inline P HingeSocket(double Sign){return P(-.776,Sign*.629,1.173);}
inline P HingePiston(double Sign){return P(.776,Sign*.629,1.173);}
inline P BoxPin(bool Grain){return Grain?P(-2.704,0,1.18):P(-1.456,0,.896);}
inline P BoxRoot(bool Grain){return Grain?P(-1.597,0,.807):P(-.979,0,.609);}
inline P BoxEnd(bool Grain){return Grain?P(-.694,0,1.169):P(-.586,0,.881);}
inline P GatePin(bool Grain){return BoxPin(Grain)+(Grain?P(-.016,0,1.226):P(-.029,0,.391));}
inline FTransform Span(P Start,P End)
{
    const P Arm=End-Start;
    return FTransform(Arm.ToOrientationQuat(),Start*100.,P(Arm.Size(),1.,1.));
}
inline FTransform Pose(int Id,double Deployment,double Angle,double Degrees)
{
    const double T=Ease(Deployment);
    if (Id>=TipBed)
    {
        const bool Grain=Id>=GrainBed;
        const P Pin=BoxPin(Grain);
        const FQuat Tilt(Y,(Grain?-.661:-.877)*T);
        if (Id==TipBed||Id==GrainBed) return FTransform(Tilt,Pin*100.);
        if (Id==TipGate||Id==GrainGate)
            return FTransform(FQuat(Y,.121*Ease((T-.07)*1.113)),(Pin+Tilt.RotateVector(GatePin(Grain)-Pin))*100.);
        return Span(BoxRoot(Grain),Pin+Tilt.RotateVector(BoxEnd(Grain)-Pin));
    }
    if (Id>=HingeFront)
    {
        const FQuat Yaw(Z,FMath::DegreesToRadians(Degrees));
        if (Id==HingeFront||Id==HingeBeam) return FTransform(Yaw,O);
        if (Id==HingeRear) return FTransform(Yaw.Inverse(),O);
        const double Side=Id==HingeRamL?-1.:1.;
        return Span(Yaw.UnrotateVector(HingeSocket(Side)),Yaw.RotateVector(HingePiston(Side)));
    }
    const P Pin=HeaderPin();
    const FQuat Raise(Y,-.361*(1.-T));
    if (Id==CropHeader) return FTransform(Raise,Pin*100.);
    if (Id==CropReel||Id==CropAuger)
    {
        const P Axis=Id==CropReel?CutterAxis():AugerAxis();
        const FQuat Spin(Y,Id==CropReel?Angle:-Angle*2.);
        return FTransform(Raise*Spin,(Pin+Raise.RotateVector(Axis-Pin))*100.);
    }
    const double Side=Id==HeaderRamL?-1.:1.;
    return Span(CylinderRoot(Side),Pin+Raise.RotateVector(CylinderEnd(Side)-Pin));
}
inline bool Cargo(int Id){return Id>=CropFill&&Id<=GrainFill;}
inline FTransform LoadPose(int Id,double Tilt,double Level)
{
    const double Full=FMath::Max(.004,Sat(Level));
    if (Id==CropFill)
    {
        // A conical pile grows in three dimensions. A cube-root scale keeps
        // volume proportional to the cut grain, even for the first pass.
        return FTransform(FQuat::Identity,P(-119.8,0,323.5),P(FMath::Pow(Full,1./3.)));
    }
    if (Id==CropMeter) return FTransform(FQuat::Identity,P(-119.8,0,278.7),P(1.,1.,Full));
    const bool Tall=Id==GrainFill;
    const FTransform Bed=Pose(Tall?GrainBed:TipBed,Tilt,0.,0.);
    const double Run=Tall?2.998:1.076;
    const double Shift=Ease(Tilt)*(1.-Full);
    const P Center(Run*(.5-.36*Shift),0,.087);
    return FTransform(Bed.GetRotation(),Bed.TransformPosition(Center*100.),
        P(1.-.72*Shift,1.,Full*(1.+.48*Shift)));
}
}
// Each gear leg retracts about an actual trunnion. Wheels retain their full
// diameter while swinging into the bay and use the simulation's unwrapped spin.
struct FUndercarriage
{
    struct FLeg
    {
        P Pivot=O;
        FQuat Fold=FQuat::Identity;
        double RollRatio=1.;
        bool Steers=false;
    };
    FLeg Legs[4];
    bool Enabled=false;
    void Mount(int Index,P Pivot,P Hub,P Stowed,double Ratio,bool CanSteer)
    {
        Enabled=true;
        Legs[Index]={Pivot,FQuat::FindBetweenNormals((Hub-Pivot).GetSafeNormal(),
            (Stowed-Pivot).GetSafeNormal()),Ratio,CanSteer};
    }
    static bool Handles(int Id){return Id>=GearLegL&&Id<=GearWheelFR;}
    static int WheelIndex(int Id)
    {
        const int Index=(Id-GearLegL)%4;
        return Index<2?Index+2:Index-2;
    }
    FTransform Pose(int Id,P Rest,double Down,double Steer,double Spin) const
    {
        const int Index=(Id-GearLegL)%4;
        const FLeg& Leg=Legs[Index];
        const double Blend=Index<2?Ease((.958-Down)*1.104):Ease((1.-Down)*1.129);
        const FQuat Arm=FQuat::Slerp(FQuat::Identity,Leg.Fold,Blend);
        if (Id<GearWheelL) return FTransform(Arm,Leg.Pivot*100.);
        const P Center=Leg.Pivot+Arm.RotateVector(Rest-Leg.Pivot);
        const double Angle=Leg.Steers?FMath::DegreesToRadians(Steer)*(1.-Blend):0.;
        const FQuat Wheel=Arm*FQuat(Z,Angle)*FQuat(Y,Spin*Leg.RollRatio);
        return FTransform(Wheel,Center*100.);
    }
};
inline bool BeamPart(int Id){return Id==Headlamps||Id==SteeredBulbs||Id==HingeBeam||Id==LampLens;}
inline bool StopPart(int Id){return Id==BrakeLamp||Id==AxleBrakes;}
inline bool RearUnsprung(int Id){return Id==RearGuard||Id==AxleBrakes;}
inline FTransform CrossingPose(int Id,P At,double Power,double Sea,double Trim,double Ripples)
{
    if (Id==SuitJet)
        return FTransform(FQuat::Identity,At*100.,P(.04+Power*(1.046+.091*FMath::Sin(19.*Ripples)),1,1));
    const double Depth=.041+Ease(Sea)*(.436+.749*Ease(Trim));
    if (Id==CarFoilWing)
        return FTransform(FQuat::Identity,(At-Z*Depth)*100.,P(1,.51+.49*Ease(Sea),1));
    if (Id==CarFoilPost)
        return FTransform(FQuat::Identity,At*100.,P(1,1,Depth));
    const double Sign=Id==CarFoilFloatL?-1.:1.;
    return FTransform(FQuat::Identity,(At+P(0.,Sign*.481,-.221)*Ease(Sea))*100.,P(1,.146+.854*Ease(Sea),.45+.55*Ease(Sea)));
}
inline FQuat AxleAlignment(const FSpec& V,int I)
{
    const double Sign=(I%2)?-1.:1.;
    return FQuat(Z,FMath::DegreesToRadians(Sign*(I<2?V.ToeFront:V.ToeRear)))*
        FQuat(X,FMath::DegreesToRadians(Sign*(I<2?V.CamberFront:V.CamberRear)));
}
inline P GyroBase(){return P(-.643,0,2.116);}
inline FTransform RaceFlightPose(int Id,P At,double Deployment,double Effort,double Angle)
{
    const double Run=Ease(Effort);
    if (Id==FanWheelL||Id==FanWheelR)
        return FTransform(FQuat(X,(Id==FanWheelL?-1.:1.)*Angle),At*100.);
    if (Id==FanGlow) return FTransform(At*100.);
    if (Id==FanSkirt) return FTransform(At*100.-Z*(Run*6.4));
    const double Extension=.117+.883*Ease(Deployment*1.436);
    const double Radius=.074+.926*Ease((Deployment-.517)*2.071);
    const P Top=GyroBase()+Z*(1.467*Extension);
    if (Id==GyroMast) return FTransform(FQuat::Identity,GyroBase()*100.,P(1,1,Extension));
    return FTransform(FQuat(Z,Angle),Top*100.,P(Radius,Radius,1.));
}
inline P SkidPivot(){return P(-.773,0,1.567);}
inline P SkidJaw(){return P(1.183,0,.246);}
inline P SkidCylinder(double S){return P(-.636,S*.639,.881);}
inline P SkidElbow(double S){return P(.29,S*.639,1.104);}
inline FTransform FarmPose(int Id,P At,double Deployment)
{
    const double T=Ease(Deployment);
    if (Id==SprayL||Id==SprayR)
        return FTransform(FQuat(Z,(Id==SprayL?-1.:1.)*Tau*.25*T),At*100.);
    const FQuat Arm(Y,-.989*T);
    if (Id==MiniArms) return FTransform(Arm,SkidPivot()*100.);
    if (Id==MiniBucket)
        return FTransform(FQuat(Y,-.468*T),(SkidPivot()+Arm.RotateVector(SkidJaw()-SkidPivot()))*100.);
    const double Sign=Id==MiniRamL?-1.:1.;
    const P Delta=SkidPivot()+Arm.RotateVector(SkidElbow(Sign)-SkidPivot())-SkidCylinder(Sign);
    return FTransform(Delta.ToOrientationQuat(),SkidCylinder(Sign)*100.,P(Delta.Size(),1,1));
}
inline FTransform PackPose(int Id,P Pin,double Forward,double Power,double Ripple)
{
    const FQuat Angle(Y,.437*FMath::Clamp(Forward,-1.,1.));
    if (Id==PackL||Id==PackR)
        return FTransform(Angle,Pin*100.);
    const double Size=Sat(Power);
    return FTransform(Angle,(Pin+Angle.RotateVector(-Z*.416))*100.,
        P(.317+.683*Size,.317+.683*Size,.027+Size*(.857+.173*FMath::Sin(13.*Ripple))));
}
inline FTransform DivePose(int Id,P At,double Transition)
{
    const double Run=Ease(Transition);
    if (Id==DiveL||Id==DiveR)
        return FTransform(FQuat::Identity,At*100.,P(1.,.046+.954*Run,.44+.56*Run));
    const P Side=Id==BagL?-Y:Y;
    return FTransform(FQuat::Identity,(At+Side*(Run*.311))*100.,
        P(.81+.19*Run,.11+.89*Run,.11+.89*Run));
}
inline P DiverHip(double S){return P(-.239,S*.096,-.063);}
inline P DiverShin(double S){return P(-.417,S*.057,.039);}
inline FTransform DiverPose(int Id,double Phase,double Effort)
{
    const double Side=Id==KickL||Id==FinL?-1.:1.;
    const double Kick=-Side*Sat(Effort)*FMath::Sin(Phase);
    const FQuat Thigh(Y,.307*Kick);
    P At=DiverHip(Side);
    if (Id==KickL||Id==KickR) return FTransform(Thigh,At*100.);
    // Follow the articulated knee. The flexible fin lags the scissor kick.
    At+=Thigh.RotateVector(DiverShin(Side));
    const double Angle=.111*Kick-Side*.184*Sat(Effort)*FMath::Sin(Phase-1.191);
    return FTransform(FQuat(Y,Angle),At*100.);
}
inline bool RiderPart(int Id)
{
    return Id==Occupant||Id==TurretCrew||Id==CanopyArmL||Id==CanopyArmR||(Id>=KickL&&Id<=FinR)||
        (Id>=BikerStart&&Id<BikerBars)||(Id>=ThighL&&Id<=BootR);
}
inline P AeroRoot(double S){return P(.343,S*.671,1.184);}
inline P AeroHinge(double S){return P(-.119,S*1.844,.068);}
inline P AeroPropHub(){return P(-2.241,0,.779);}
inline FTransform AeroPose(int Id,double Deployment,double Phase)
{
    // Extend both inner rails before the tips unfold over them. The propeller
    // stays folded against the rear hub until the landing wheels have lifted.
    const double V=Ease(Deployment);
    if (Id==AeroProp)
    {
        const double Length=.251+.749*Ease((V-.273)/.727);
        return FTransform(FQuat(X,Phase),(AeroPropHub()-X*.331*V)*100.,P(1,Length,Length));
    }
    if (Id==AeroTail)
        return FTransform(FQuat::Identity,P(-1.916-.097*V,0,1.061+.341*V)*100.,P(1.,.571+.429*V,1.));
    const double Sign=Id==AeroInnerL||Id==AeroOuterL?-1.:1.;
    const double Fold=Ease(Deployment*1.131);
    const P Hinge=AeroRoot(Sign)+P(0,.141*Sign*Fold,.061*Fold);
    const FQuat Inner(Z,Sign*(1.-Fold)*1.49);
    const P Scale(.483+.517*Fold,1,1);
    if (Id==AeroInnerL||Id==AeroInnerR)
        return FTransform(Inner,Hinge*100.,Scale);
    const double Open=Ease((Deployment-.193)*1.24);
    const P Joint=Hinge+Inner.RotateVector(AeroHinge(Sign)*Scale)+Z*(.017+.054*(1.-Open));
    const FQuat Outer(Z,-Sign*(1.-Open)*1.526);
    return FTransform(Outer,Joint*100.,P(.564+.436*Open,1,1));
}
inline P LiftPin(){return P(-.984,0,1.953);}
inline P LiftJaw(){return P(2.457,0,.314);}
inline P LiftActuator(double S){return P(-.392,S*1.069,1.201);}
inline P LiftEnd(double S){return P(.576,S*1.069,1.823);}
inline FTransform LoaderPose(int Id,double Deployment)
{
    const double T=Ease(Deployment);
    const FQuat Angle(Y,-.842*T);
    if (Id==LiftArms) return FTransform(Angle,LiftPin()*100.);
    if (Id==LiftBucket)
        return FTransform(FQuat(Y,-.347*T),(LiftPin()+Angle.RotateVector(LiftJaw()-LiftPin()))*100.);
    const double Sign=Id==LiftRamL?-1.:1.;
    const P Span=LiftPin()+Angle.RotateVector(LiftEnd(Sign)-LiftPin())-LiftActuator(Sign);
    return FTransform(Span.ToOrientationQuat(),LiftActuator(Sign)*100.,P(Span.Size(),1,1));
}
inline P PassengerHip(){return P(-.402,.312,.42);}
inline P PassengerElbow(double Sign){return P(.273,Sign*.198,.161);}
inline P PassengerBar(double Sign){return P(.563,Sign*.158,.099);}
inline FTransform PassengerPose(int Id,double Lean)
{
    const FQuat Twist(X,-FMath::DegreesToRadians(Lean));
    const P Hip=PassengerHip();
    if (Id==SidecarCrew) return FTransform(Twist,Hip*100.);
    const double Sign=Id==SidecarArmL?-1.:1.;
    const P Arm=Twist.RotateVector(PassengerElbow(Sign));
    const P Axis=PassengerBar(Sign)-Arm;
    return FTransform(Axis.ToOrientationQuat(),(Hip+Arm)*100.,P(Axis.Size()/.303,1,1));
}
constexpr double SledRadius=.164, SledPitch=Tau*SledRadius/12.;
constexpr double FrontAxleSpacing=.309,RearAxleSpacing=.64;
inline double TandemAngle(double Center,double Axle,double Steer)
{
    if (Center<=0.) return Steer;
    return FMath::Atan(FMath::Tan(Steer)*(Center+Axle)/(2.*Center));
}
inline P TiltMount(double Sign){return P(.251,Sign*6.419,3.814);}
inline FTransform TiltPose(int Id,P Mount,double Deployment,double Phase)
{
    const FQuat Rotate(Y,-.5*Half*Ease(Deployment));
    const FQuat Spin(X,Id==TiltBladeL?Phase:Id==TiltBladeR?-Phase:0.);
    return FTransform(Rotate*Spin,Mount*100.);
}
inline FTransform FoilPose(int Id,double Extension,bool PedalDriven=false)
{
    const double Drop=(PedalDriven?.56:.872)*Sat(Extension);
    return Id==FoilLeg?FTransform(FQuat::Identity,O,P(1.,1.,1.+Drop/.414)):FTransform(-Z*100.*Drop);
}
inline P TruckLink(double RadiusY){return P(0,RadiusY*.42,RadiusY*.54);}
constexpr int TowSteps=18,TowSides=6;
inline P TowMount(){return P(1.81,0,.62);}
inline P TowRear(){return P(-3.21,0,1.46);}
inline P TridentRoot(double Sign){return P(.071,Sign*.828,.819);}
inline P TridentHub(double Sign){return P(-.243,Sign*1.951,.737);}

inline FTransform TridentPose(int Id,P Origin,double Deployment,double Water,double Turn=0.,double Speed=0.)
{
    const bool Right=(Id==TriWingR||Id==TriDuctR||Id==TriFanR||Id==TriStrutR||Id==TriFloatR);
    const double Sign=Right?1.:-1.;
    const double Air=Ease(Deployment);
    const double Sea=Ease(Water)*(1.-Air);
    if (Id==TriWingL||Id==TriWingR)
    {
        const FQuat Fold(Z,Sign*(1.-Air)*1.373);
        const P Root=Origin+P(.114*(1.-Air),0,.044*Air);
        return FTransform(Fold,Root*100.,P(Lerp(.247,1.,Air),Lerp(.453,1.,Air),Lerp(.671,1.,Air)));
    }
    if (Id==TriFloatL||Id==TriFloatR)
    {
        const P Float=Origin+P(0,Sign*Lerp(-.393,.357,Sea),-.427*Sea);
        return FTransform(FQuat::Identity,Float*100.,P(1.,Lerp(.721,1.,Sea),1.));
    }
    if (Id==TriStrutL||Id==TriStrutR)
    {
        const P End(0,Sign*Lerp(.518,1.268,Sea),.368-.427*Sea);
        const P Span=End-Origin;
        const FQuat Angle(X,FMath::Atan2(Span.Y,-Span.Z));
        return FTransform(Angle,Origin*100.,P(1.,1.,Span.Size()));
    }
    const P Center=FMath::Lerp(P(.282,Sign*.919,.674),Origin,Air);
    const FQuat Tilt(Y,Air*FMath::Clamp(Speed*.0039,0.,.261));
    const FQuat Spin=(Id==TriFanL||Id==TriFanR)?FQuat(Z,Sign*Turn):FQuat::Identity;
    return FTransform(Tilt*Spin,Center*100.,P(Lerp(.591,1.,Air)));
}
struct FPart
{
    FMesh Mesh;
    EChannel Channel;
    P Origin;
    FQuat Basis=FQuat::Identity;

    // Bake a drawn linkage into a frame whose unit x-axis runs from the
    // inboard pivot to the wheel. Suspension stroke stretches only this axis.
    FTransform BindLink(P Hub)
    {
        const P Axis=Hub-Origin;
        const FTransform Frame(Axis.ToOrientationQuat(),Origin*100.,P(FMath::Max(.01,Axis.Size()),1,1));
        for (auto& Pair:Mesh.Sections)
        {
            auto& Section=Pair.Value;
            Section.SectionLocalBox=FBox(ForceInit);
            for (auto& Vertex:Section.ProcVertexBuffer)
            {
                Vertex.Position=Frame.InverseTransformPosition(Vertex.Position);
                Section.SectionLocalBox+=Vertex.Position;
                Vertex.Normal=(Frame.InverseTransformVectorNoScale(Vertex.Normal)*Frame.GetScale3D()).GetSafeNormal();
                auto& Tangent=Vertex.Tangent.TangentX;
                Tangent=Frame.InverseTransformVector(Tangent).GetSafeNormal();
            }
        }
        return Frame;
    }
    static FTransform Stretch(const FTransform& Frame,double Stroke,double Steering=0.)
    {
        const P Axis=Frame.TransformVector(X)+Z*Stroke;
        FQuat Rotation=Axis.ToOrientationQuat();
        if (Steering!=0.)
        {
            // Turn a telescopic fork around its own rake, keeping the top yoke
            // and the lower axle centred while both fork legs sweep together.
            Rotation=Rotation*FQuat(X,-Steering);
        }
        return FTransform(Rotation,Frame.GetTranslation(),P(FMath::Max(.01,Axis.Size()),1,1));
    }
};

// Two-link leg solution. The feet stay on opposing crank arms through every
// pedal phase, including the paused showroom pose.
inline FTransform CyclePose(int32 Id,P Center,P Seat,double Angle,const FBikeRig* RiderRig=nullptr)
{
    const bool Left=(Id-ThighL)%2==0;
    const double D=Left?-1.:1.;
    const P Station=Seat+Y*(D*.099);
    const P Hip=RiderRig&&RiderRig->Pedal?RiderRig->Pelvis(Station):Station;
    const P Pin=Center+Y*(D*.148)+FQuat(Y,Angle).RotateVector(Z*(D*.149));
    const FQuat Pitch(Y,D*.193*FMath::Sin(Angle-.426));
    const P Foot=Pin+Pitch.RotateVector(Z*.062);
    const P Direction=(Foot-Hip).GetSafeNormal();
    const P Forward=P(-Direction.Z,0,Direction.X).GetSafeNormal();
    const double Fold=FMath::Sqrt(FMath::Max(.013,FMath::Square(.408)-(Foot-Hip).SizeSquared()*.25));
    const P Knee=(Hip+Foot)*.5+Forward*Fold+Y*(D*.051);
    if (Id>=BootL) return FTransform(Pitch,Foot*100.);
    const bool Upper=Id<=ThighR;
    const P From=Upper?Hip:Knee, To=Upper?Knee:Foot;
    return FTransform((To-From).ToOrientationQuat(),From*100.,P((To-From).Size()/.408,1,1));
}

struct FDesign
{
    const FSpec& Spec;
    const FString& Type;
    const Fleet::FProfile* Profile;
    FFinish Paint, Accent, Trim;
    FPilotLook Appearance;
    int Kit,Livery,Rims;
    struct FOptions { int Finish,Tint,Lights,Glow,Addons,Tyres,Brakes,Ride,Exhaust,Wing,Bumper,Number; } Options;
    double A,B,H,W,R;
    P Eye=O,PedalCenter=O,SeatPivot=O,DisplayCenter=O;
    double DisplaySize=0.;
    bool HasCabin=false,Laminate=false;
    FBikeRig BikeRig;
    FUndercarriage GearRig;
    FWindscreen Windshield;
    TArray<TUniquePtr<FPart>> Parts;

    FDesign(const FSpec& V,FColor C,int K,int L,int M,int Finish=0,int Tint=0,int Lights=0,int Glow=0,int Addons=0,
        int Tyres=0,int Brakes=0,int Ride=0,int Exhaust=0,int Wing=0,int Bumper=0,int Number=0):
        Spec(V),Type(V.Body),Profile(Fleet::FindShape(V.Body)),Paint(C),Accent(C.R+C.G+C.B>535?Carbon:White),Trim(Carbon),
        Kit(K),Livery(L),Rims(M),Options{FMath::Clamp(Finish,0,4),FMath::Clamp(Tint,0,4),FMath::Clamp(Lights,0,4),
            FMath::Clamp(Glow,0,4),FMath::Clamp(Addons,0,4),FMath::Clamp(Tyres,0,4),FMath::Clamp(Brakes,0,4),
            FMath::Clamp(Ride,0,4),FMath::Clamp(Exhaust,0,4),FMath::Clamp(Wing,0,4),
            Bumper&&SupportsBumper(V)?FMath::Clamp(Bumper,0,4):0,
            Number&&SupportsNumber(V)?FMath::Clamp(Number,0,99):0},
        A(V.Length*.5),B(V.Width*.5),H(V.Height),W(V.Wheelbase*.5),R(V.WheelRadius)
    {
        static constexpr EMat Coats[]={EMat::Gloss,EMat::CoatMetal,EMat::CoatSatin,EMat::CoatPearl,EMat::CoatChrome};
        Paint.Mat=Coats[Options.Finish];
        Appearance=Appearance.Resolve(C);
        if (Profile) Accent=FFinish(Profile->Accent);
        if (Livery==2) Accent=Black;
        if (Livery==3) Accent=Amber;
        if (Livery==4) Accent=Ice;
        if (Kit>=2) Trim=Accent;
    }
    FMesh& Add(EChannel Channel=Body,P Origin=O,FQuat Basis=FQuat::Identity)
    {
        TUniquePtr<FPart> Part=MakeUnique<FPart>();
        Part->Channel=Channel;
        Part->Origin=Origin;
        Part->Basis=Basis;
        FMesh& M=Part->Mesh;
        M.Entry=Options.Number;
        if (Channel==Occupant||Channel==BikerTorso||Channel==TurretCrew) M.Pilot=Appearance;
        Parts.Add(MoveTemp(Part));
        return M;
    }

    bool Is(const TCHAR* Name) const {return Type==Name;}
    bool OldTimer() const
    {
        return Is(TEXT("torpedo"))||Is(TEXT("regent"))||Is(TEXT("chop"))||Is(TEXT("fins"))||
            Is(TEXT("barchetta"))||Is(TEXT("microbubble"));
    }
    bool PeriodCabin() const
    {
        if (Is(TEXT("torpedogp"))||Is(TEXT("saloon64"))||Is(TEXT("rotarygt"))) return true;
        return OldTimer()||Is(TEXT("dray"))||Is(TEXT("vintageGP"))||Is(TEXT("clubman"))||Is(TEXT("silverscreen"))||
            Is(TEXT("r969"))||(Profile&&(Profile->Has(TEXT("classic"))||Profile->Has(TEXT("retro"))));
    }
    bool Bicycle() const
    {
        return Is(TEXT("bmx"))||Is(TEXT("mtb"))||Is(TEXT("roadcycle"))||Is(TEXT("ebike"))||
            Is(TEXT("velomobile"))||Is(TEXT("foilbike"))||Is(TEXT("longcycle"));
    }
    bool QuadBike() const {return Is(TEXT("quad"))||Is(TEXT("sportquad"))||Is(TEXT("quadboat"))||Is(TEXT("equad"));}
    bool Industrial() const {return Is(TEXT("loader"))||Is(TEXT("farm"))||Is(TEXT("forklift"))||Is(TEXT("harvester"))||
        Is(TEXT("orchard"))||Is(TEXT("sprayer"))||Is(TEXT("combine"))||Is(TEXT("hinge"));}
    bool Commercial() const
    {
        if (Is(TEXT("tractor6"))||Is(TEXT("winchrig"))||Is(TEXT("openbus"))||Is(TEXT("dray"))) return true;
        return Is(TEXT("truck"))||Is(TEXT("semi"))||Is(TEXT("rig"))||Is(TEXT("dump"))||Is(TEXT("cement"))||
            Is(TEXT("tow"))||Is(TEXT("flatbed"))||Is(TEXT("fire"))||Is(TEXT("ambulance"))||
            Is(TEXT("bus"))||Is(TEXT("coach"))||Is(TEXT("armored"))||Is(TEXT("van"))||
            Is(TEXT("camper"))||Is(TEXT("icecream"))||Is(TEXT("snowplow"))||Is(TEXT("rescue"))||
            Is(TEXT("carrier"))||Is(TEXT("tanker"))||Is(TEXT("sanitation"));
    }
    bool Circuit() const
    {
        if (Is(TEXT("torpedogp"))) return true;
        if (Is(TEXT("fanracer"))||Is(TEXT("stretch"))) return true;
        if (Is(TEXT("icesail"))) return true;
        return Is(TEXT("sandrail"))||Is(TEXT("magkart"))||Is(TEXT("mechanic"))||Is(TEXT("sixwheel"))||
            Is(TEXT("silverscreen"))||Is(TEXT("compactcart"))||Is(TEXT("outlaw"))||
            Is(TEXT("clubman"))||Is(TEXT("lsr"))||Is(TEXT("canam"))||Is(TEXT("r969"))||
            Is(TEXT("vintageGP"))||Is(TEXT("ecircuit"))||Is(TEXT("dragster"))||Is(TEXT("prototype"))||
            Is(TEXT("ekart"))||Is(TEXT("sprintcar"))||Is(TEXT("rockbug"))||Is(TEXT("crosskart"));
    }
    bool Knobby() const
    {
        if (Is(TEXT("paddlebike"))||Is(TEXT("tipper"))||Is(TEXT("dray"))) return true;
        if (Is(TEXT("lowute"))) return false;
        return Is(TEXT("sandrail"))||Is(TEXT("monsterbus"))||Is(TEXT("snowbike"))||
            Is(TEXT("mechanic"))||Is(TEXT("armoured6x6"))||Is(TEXT("swimtruck"))||Is(TEXT("anchor"))||
            Is(TEXT("rockbug"))||Is(TEXT("crosskart"))||Is(TEXT("minitruck"))||
            Is(TEXT("sandrig"))||Is(TEXT("groupb"))||Is(TEXT("liftback"))||
            (Profile&&(Profile->Has(TEXT("trail"))||Profile->Has(TEXT("baja"))||Profile->Has(TEXT("truck"))))||
            Is(TEXT("monster"))||Is(TEXT("buggy"))||Is(TEXT("pickup"))||Is(TEXT("motocross"))||Is(TEXT("suv"))||
            Is(TEXT("mtb"))||Is(TEXT("ebike"))||Is(TEXT("trial"))||Is(TEXT("emoto"))||QuadBike()||Industrial()||Is(TEXT("dump"))||
            Is(TEXT("snowplow"))||Is(TEXT("carrier"));
    }
    double TireWidth(bool Front) const
    {
        if (Is(TEXT("torpedogp"))) return Front?.157:.201;
        if (Is(TEXT("saloon64"))) return Front?.231:.261;
        if (Is(TEXT("rotarygt"))) return Front?.212:.239;
        if (Is(TEXT("stretch"))) return Front?.255:.314;
        if (Is(TEXT("combine"))) return Front?.787:.466;
        if (Is(TEXT("hinge"))) return .817;
        if (Is(TEXT("tipper"))) return .241;
        if (Is(TEXT("dray"))) return .241;
        if (Is(TEXT("hydrocar"))) return Front?.326:.376;
        if (Is(TEXT("fanracer"))) return Front?.291:.346;
        if (Is(TEXT("orchard"))) return Front?.315:.267;
        if (Is(TEXT("sprayer"))) return .347;
        if (Is(TEXT("wingmuscle"))) return Front?.274:.392;
        if (Is(TEXT("spinegt"))) return Front?.293:.337;
        if (Is(TEXT("paddlebike"))) return Front?.111:.215;
        if (Is(TEXT("boardtrack"))) return Front?.079:.096;
        if (Is(TEXT("equad"))) return Front?.267:.334;
        if (Is(TEXT("parabike"))) return Front?.123:.331;
        if (Is(TEXT("crashtender"))) return .539;
        if (Is(TEXT("tractor6"))) return .409;
        if (Is(TEXT("semitrailer"))) return .326;
        if (Is(TEXT("trike"))) return Front?.217:.287;
        if (Is(TEXT("mechanic"))) return Front?.393:.447;
        if (Is(TEXT("sandrail"))) return Front?.247:.623;
        if (Is(TEXT("monsterbus"))) return .917;
        if (Is(TEXT("lowute"))) return Front?.291:.342;
        if (Is(TEXT("drifttruck"))) return Front?.346:.409;
        if (Is(TEXT("etouring"))) return .317;
        if (Is(TEXT("jetbike"))) return Front?.149:.259;
        if (Is(TEXT("magkart"))) return Front?.186:.213;
        if (Is(TEXT("flyingcar"))) return Front?.196:.246;
        if (Is(TEXT("armoured6x6"))) return .441;
        if (Is(TEXT("swimtruck"))) return .357;
        if (Is(TEXT("sixwheel"))) return Front?.279:.418;
        if (Is(TEXT("outlaw"))) return Front?.326:.411;
        if (Is(TEXT("sprintspecial"))) return Front?.262:.219;
        if (Is(TEXT("landyacht"))) return Front?.237:.271;
        if (Is(TEXT("silverscreen"))) return Front?.157:.196;
        if (Is(TEXT("compactcart"))) return Front?.139:.184;
        if (Is(TEXT("sidecar"))) return Front?.159:.203;
        if (Bicycle()) return Is(TEXT("roadcycle"))?.034:Is(TEXT("ebike"))?.093:Is(TEXT("mtb"))?.073:.052;
        if (Spec.Kind==EKind::Bike) return R*(Knobby()?.30:(Front?.38:.55));
        if (QuadBike()) return Front?.198:.249;
        if (Is(TEXT("formula"))||Is(TEXT("ecircuit"))) return Front?.31:.405;
        if (Is(TEXT("kart"))||Is(TEXT("ekart"))) return Front?.14:.21;
        if (Is(TEXT("vintageGP"))) return Front?.212:.352;
        if (Is(TEXT("clubman"))) return Front?.196:.233;
        if (Is(TEXT("lsr"))) return Front?.173:.226;
        if (Is(TEXT("canam"))) return Front?.302:.45;
        if (Is(TEXT("r969"))) return Front?.241:.321;
        if (Is(TEXT("hillclimb"))||Is(TEXT("groupe"))) return Front?.331:.367;
        if (Is(TEXT("chop"))) return Front?.174:.474;
        if (Is(TEXT("torpedo"))||Is(TEXT("regent"))) return .181;
        if (Is(TEXT("fins"))) return .227;
        if (Is(TEXT("barchetta"))) return .203;
        if (Is(TEXT("microbubble"))) return .122;
        if (Is(TEXT("dragster"))) return Front?.164:.501;
        if (Is(TEXT("sprintcar"))) return Front?.223:.418;
        if (Is(TEXT("rockbug"))) return Front?.394:.476;
        if (Is(TEXT("crosskart"))) return Front?.238:.299;
        if (Is(TEXT("monster"))) return .93;
        if (Is(TEXT("minitruck"))) return .196;
        if (Is(TEXT("sandrig"))) return Front?.369:.407;
        if (Profile&&Profile->Has(TEXT("baja"))) return R*.826;
        if (Industrial()) return R*.647;
        if (Commercial()) return FMath::Min(R*(Front?.764:.97),B*.488);
        if (Is(TEXT("buggy"))) return Front?.32:.39;
        if (Is(TEXT("drag"))) return Front?.205:.408;
        return FMath::Clamp(R*(Front?.72:.83),.18,.385);
    }
    P Hub(int I) const
    {
        bool Front=I<2;
        double Side=Spec.Kind==EKind::Bike?0.:(I%2?1.:-1.);
        if (Is(TEXT("combine"))) return P(Front?W:-W,Side*(Front?1.299:1.265),R*WheelScale(Front));
        if (Is(TEXT("hinge"))) return P(Front?W:-W,Side*1.337,R);
        if (Is(TEXT("tipper"))) return P(Front?W:-W,Side*.699,R);
        if (Is(TEXT("dray"))) return P(Front?W:-W,Side*(Front?.903:.952),R);
        if (Is(TEXT("orchard"))) return P(Front?W:-W,Side*(Front?.687:.648),R*WheelScale(Front));
        if (Is(TEXT("semitrailer"))) return P(-5.87+(Front?.561:-.561),Side*1.041,R);
        if (Is(TEXT("tractor6"))) return P(Front?W:-W,Side*1.086,R);
        if (Is(TEXT("trike"))&&!Front) return P(-W,0,R);
        if (Is(TEXT("icesail"))) return P(Front?W:-W,Front?0.:Side*1.604,R);
        if (Is(TEXT("armoured6x6"))||Is(TEXT("crashtender"))) return P(Front?W:-W,Side*1.086,R);
        if (Is(TEXT("drifttruck"))) return P(Front?W:-W,Side*.965,R);
        if (Is(TEXT("sixwheel"))&&Front) return P(W,Side*.848,R*WheelScale(true));
        if (Is(TEXT("sidecar"))) return I%2?P(.047,.711,R):P(Front?W:-W,-.339,R);
        if (Is(TEXT("lsr"))) return P(Front?W:-W,Side*(Front?.374:.963),R);
        return P(Front?W:-W,Side*(B-TireWidth(Front)*.5-.017),R*WheelScale(Front));
    }
    P LinkedHub(int Index) const
    {
        if (Spec.Ability==TEXT("bogie")&&Index>=2)
            return Hub(2+Index%2)+X*(Index<4?RearAxleSpacing:-RearAxleSpacing);
        if (Is(TEXT("sixwheel"))&&(Index<2||Index>=4))
            return Hub(Index%2)+X*(Index<2?FrontAxleSpacing:-FrontAxleSpacing);
        return Hub(Index);
    }
    double WheelScale(bool Front) const
    {
        if (Is(TEXT("combine"))) return Front?1.:.607/R;
        if (Is(TEXT("orchard"))) return Front?.371/R:1.;
        if (Is(TEXT("sixwheel"))) return Front?.212/R:1.;
        if (Is(TEXT("dragster"))) return Front?.568:1.;
        if (Is(TEXT("chop"))) return Front?.731:1.;
        if (Is(TEXT("vintageGP"))) return Front?.888:1.;
        if (Is(TEXT("sprintcar"))) return Front?.743:1.;
        if (Is(TEXT("farm"))) return Front?.711:1.;
        if (Is(TEXT("harvester"))) return Front?1.:.634;
        if (Is(TEXT("forklift"))) return Front?1.:.766;
        return 1.;
    }
    bool Tandem() const
    {
        if (Spec.Ability==TEXT("bogie")) return true;
        return Is(TEXT("truck"))||Is(TEXT("semi"))||Is(TEXT("cement"))||Is(TEXT("dump"))||
            Is(TEXT("carrier"))||Is(TEXT("fire"))||Is(TEXT("tanker"))||Is(TEXT("coach"))||Is(TEXT("sanitation"));
    }
    void RubberPattern(FMesh& M,double Radius,double Rim,double Width,bool Trail,bool Cycle);
    void Sidewall(FMesh& M,double Sign,double Outer,double Rim,double Width,bool Cycle);
    void BrakeSet(FMesh& M,int I,double Sign,double Radius,double Width);
    void Wheels()
    {
        bool Bike=Spec.Kind==EKind::Bike;
        bool BMX=Bicycle();
        const bool Wire=!Rims&&((Bike&&!BMX&&Knobby())||Is(TEXT("torpedo"))||Is(TEXT("barchetta"))||Is(TEXT("regent"))||
            Is(TEXT("silverscreen"))||Is(TEXT("torpedogp"))||Is(TEXT("boardtrack")));
        const bool Whitewalls=Is(TEXT("fins"))||Is(TEXT("microbubble"))||Is(TEXT("regent"))||Is(TEXT("boardtrack"))||Is(TEXT("cabriosaloon"));
        const bool Sidecar=Is(TEXT("sidecar")),Trike=Is(TEXT("trike"));
        bool Slick=Is(TEXT("formula")) || Is(TEXT("kart")) || Sidecar ||
            (Circuit()&&!Knobby()&&!Is(TEXT("silverscreen"))&&!Is(TEXT("torpedogp")));
        for (int I=0;I<4;++I)
        {
            if ((I==3&&(Trike||Sidecar))||(Bike&&I%2&&!Sidecar)) continue;
            const double HalfWidth=TireWidth(I<2)*.5*(1.+Options.Tyres*.012);
            const bool Steel=(Commercial()||Is(TEXT("semitrailer"))||Is(TEXT("armoured6x6"))||Is(TEXT("swimtruck"))||Is(TEXT("crashtender")))&&
                !Is(TEXT("rig"))&&!Rims;
            const double Radius=R*(BMX?.89:Bike?.76:Steel?.56:Knobby()?.52:Slick?.57:
                Is(TEXT("torpedogp"))?.654:Is(TEXT("saloon64"))?.574:Is(TEXT("rotarygt"))?.628:OldTimer()?.593:.70);
            const bool Offroad=Knobby();
            const double RadiusOuter=R*(Offroad?.94:1.);
            const bool DualFront=Is(TEXT("sixwheel"))&&I<2;
            const bool Twin=DualFront||(Tandem()&&I>=2);
            const double Spacing=Spec.Ability==TEXT("bogie")?RearAxleSpacing:R*1.083;
            const P Offset=Twin?X*(DualFront?FrontAxleSpacing:Spacing):O;
            FMesh& M=Add(static_cast<EChannel>(RimFL+I),Hub(I)+Offset);
            // Rounded tyre shoulders and an inset metal barrel.
            auto Radial=[](double T) {return P(FMath::Cos(T*Tau),0,FMath::Sin(T*Tau));};
            M.Surface(Rubber,10,32,[=](double U,double V)
            {
                double T=U*Half;
                return Radial(V)*Lerp(Radius,RadiusOuter,Super(FMath::Sin(T),Bike?.56:.24))+Y*(HalfWidth*Super(FMath::Cos(T),.72));
            },[=](double U,double V){return Radial(V)*FMath::Sin(U*Half)+Y*FMath::Cos(U*Half);},true);
            if (I==2&&Is(TEXT("paddlebike")))
            {
                // A staggered crescent tread leaves room in front of each scoop.
                for (int K=0;K<12;K++)
                {
                    const double T=double(K)/12.;
                    for (double S:{-1.,1.})
                    {
                        M.Foil(Charcoal,Radial(T)*R,Radial(T+.012)*(.911*R),
                            Radial(T+.026)*(.861*R)+Y*(S*HalfWidth*.949),
                            Radial(T+.013)*(.983*R)+Y*(S*HalfWidth*.974),.016,
                            Radial(T+.25));
                    }
                }
            }
            else if (Options.Tyres)
                RubberPattern(M,RadiusOuter,Radius,HalfWidth,Offroad,Bike);
            else if (Is(TEXT("hinge"))||Is(TEXT("combine"))||Is(TEXT("orchard"))||Is(TEXT("sprayer")))
            {
                // Agricultural lugs alternate along the shoulder to shed mud.
                const int Pairs=Is(TEXT("sprayer"))?19:16;
                for (int K=0;K<Pairs;K++) for (double Side:{-1.,1.})
                {
                    const double T=(K+Side*.162)/Pairs;
                    const double Sweep=.046*HalfWidth/R;
                    const P Center=Radial(T-Sweep)*(.973*R);
                    const P Edge=Radial(T+Sweep)*(.922*R)+Y*(Side*HalfWidth);
                    M.Bar(Charcoal,Center-Y*(Side*.017),Edge,.084*R,.071*R);
                    M.Bar(Charcoal,Edge,Radial(T+Sweep+.005)*(.817*R)+Y*(Side*HalfWidth*1.031),.089*R,.054*R);
                }
            }
            else if (Offroad)
            {
                for (int I0=0; I0<22; ++I0)
                {
                    const double T=double(I0)/22.;
                    M.Block(Charcoal,Radial(T)*(R*.959),P(R*.075,HalfWidth*1.91,R*(BMX?.067:.142)),
                        FRotator(T*360.,(I0%2?10.:-10.),0));
                }
            }
            else if (!Slick && !Bike)
            {
                for (double Side:{-.42,.42})
                    M.Ring(FFinish(15,19,25,EMat::Rubber),Y*(HalfWidth*Side),Y,R*.990,.0045,32,4);
            }
            M.Tube(Gun,-Y*(HalfWidth*.94),Y*(HalfWidth*.94),Radius,Radius,32,false);
            M.Rod(Grey,-Y*HalfWidth,Y*HalfWidth,Radius*(BMX?.101:.23),12);
            if (!BMX) M.Rod(Gun,-Y*(HalfWidth*.51),Y*(HalfWidth*.51),Radius*.79,24);
            bool Blade=Is(TEXT("blade"))||Is(TEXT("electric"))||Is(TEXT("maglev"));
            bool Vintage=Is(TEXT("muscle"))||Is(TEXT("tuner"))||Is(TEXT("saloon64"));
            int N=Rims==1?8:Rims==2?12:Rims==3?3:Rims==4?16:Bike?7:Slick?9:Blade?10:Vintage?6:Offroad?8:5;
            if (BMX) N=16;
            if (Profile&&!Rims) N=Profile->Spokes;
            if (Is(TEXT("rotarygt"))&&!Rims) N=12;
            if (Wire) N=28;
            FFinish Face=Rims==2?Gold:Rims==3?Carbon:Slick||Offroad||Blade?Grey:Is(TEXT("rally"))?White:Alloy;
            if (Is(TEXT("rotarygt"))&&!Rims) Face=FFinish(202,153,86,EMat::Metal);
            for (double Side:{-1.,1.})
            {
                const P H0=Y*(Side*HalfWidth*.965);
                const bool Show=Bike||(Trike&&I==2)||((I%2==1)==(Side>0));
                if (!Show) continue;
                if (Options.Tyres) Sidewall(M,Side,RadiusOuter,Radius,HalfWidth,Bike);
                const bool BrakeOption=Options.Brakes&&!BMX&&!Twin&&WheelScale(I<2)==1.&&
                    !(Sidecar&&I==1)&&!Steel&&!Industrial();
                if (BrakeOption) BrakeSet(M,I,Side,Radius,HalfWidth);
                else if (Bike&&!BMX&&!Is(TEXT("boardtrack"))&&!(Sidecar&&I==1)&&(Side>0.||(I==0&&!Knobby()&&!Is(TEXT("scooter")))))
                {
                    // Twin front discs for road motorcycles, single for dirt.
                    const double Disc=R*(I==0?(Knobby()?.397:.482):.334);
                    const P Center=H0*1.161;
                    M.Rod(Grey,H0,Center,Disc*.529,14);
                    if (WheelScale(I<2)==1.)
                    {
                        FMesh& Pad=Add(static_cast<EChannel>(CaliperFL+I),Hub(I));
                        Pad.Rod(Alloy,Center,Center+Y*Side*.008,Disc,24);
                        Pad.Press(FFinish(184,48,29),Center+P(I==0?-.742:.742,0,.173)*Disc,
                            P(.323*Disc,.033,.687*Disc),.011,.54);
                    }
                    else M.Rod(Alloy,Center,Center+Y*Side*.008,Disc,24);
                    M.Rod(Gun,Center+Y*Side*.008,Center+Y*Side*.014,Disc*.692,18);
                    M.Ring(Knobby()?Grey:Gold,Center+Y*Side*.013,Y,Disc*.53,.006,16,5);
                    for (int K=0;K<12;K++)
                    {
                        const P Vent=Center+Radial(K/12.)*Disc*(K%2?.793:.873);
                        M.Rod(Black,Vent+Y*Side*.007,Vent+Y*Side*.011,Disc*.054,5);
                    }
                }
                if (Whitewalls&&!Options.Tyres)
                {
                    M.Surface(FFinish(246,231,199,EMat::Rubber),3,32,[&](double U,double V){
                        return H0*(1.049-.036*U*U)+Radial(V)*(R*Lerp(.676,.894,U));
                    },[&](double,double){return Y*Side;},true);
                    if (!Wire&&!Rims)
                    {
                        M.Sphere(Bright,H0,P(R*.548,.047,R*.548),18);
                        M.Ring(Grey,H0+Y*(Side*.033),Y,R*.397,.009,26,4);
                        M.Rod(Paint,H0+Y*(Side*.036),H0+Y*(Side*.057),R*.149,12);
                        M.Rod(Gold,H0+Y*(Side*.056),H0+Y*(Side*.062),R*.077,12);
                        continue;
                    }
                }
                M.Ring(Blade||Vintage?Bright:Face,H0,Y,Radius*.971,.034*Radius,28,5);
                if (Industrial()&&!Rims)
                {
                    const auto Enamel=Is(TEXT("orchard"))?FFinish(244,221,169):Paint;
                    M.Tube(Gun,H0*.49,H0*.991,Radius*.926,Radius*.943,24);
                    M.Tube(Enamel,H0*.989,H0*1.079,Radius*.879,Radius*.707,24);
                    M.Rod(Grey,H0*1.031,H0*1.149,Radius*.399,18);
                    M.Rod(Enamel,H0*1.141,H0*1.199,Radius*.196,16);
                    for (int K=0;K<8;K++)
                    {
                        const P Stud=Radial(K/8.)*Radius*.297;
                        M.Rod(Gun,H0*1.146+Stud,H0*1.209+Stud,Radius*.037,6);
                    }
                    continue;
                }
                if (Blade||Offroad) M.Ring(Blade?Paint:Gun,H0,Y,Radius*.847,.042*Radius,28,5);
                if (Steel)
                {
                    M.Rod(Grey,H0*.638,H0*.98,Radius*.964,20);
                    M.Rod(Alloy,H0*.972,H0*1.093,Radius*.536,18);
                    M.Rod(Gun,H0*1.087,H0*1.166,Radius*.247,14);
                    for (int J=0;J<8;J++)
                    {
                        P Dir=Radial(J/8.);
                        P Slot=Dir*Radius*.741,Lug=Dir*Radius*.393;
                        M.Rod(Gun,H0*.974+Slot,H0*.998+Slot,Radius*.141,6);
                        M.Rod(Grey,H0*1.087+Lug,H0*1.137+Lug,Radius*.079,6);
                    }
                    continue;
                }
                const bool Sport=!BrakeOption&&(Laminate||Slick)&&Spec.Kind==EKind::Car&&!Offroad&&!Commercial()&&!Wire&&
                    !Twin&&WheelScale(I<2)==1.&&Rims!=4&&!(Is(TEXT("electric"))&&!Rims);
                if (Sport)
                {
                    // The axisymmetric friction surface stays on the hub during a
                    // pit stop. Grooves and fasteners rotate with the wheel.
                    FMesh& Pad=Add(static_cast<EChannel>(CaliperFL+I),Hub(I));
                    const P Disk=H0*.566;
                    Pad.Rod(Grey,H0*.477,Disk,Radius*.798,26);
                    M.Rod(Carbon,Disk,H0*.619,Radius*.403,18);
                    M.Ring(Alloy,Disk,Y,Radius*.745,.009*Radius,24,4);
                    M.Ring(Carbon,Disk,Y,Radius*.512,.019*Radius,22,4);
                    for (int K=0;K<11;K++)
                    {
                        const double T0=K/11.;
                        const P A0=Disk+Radius*.592*Radial(T0);
                        const P B0=Disk+Radius*.729*Radial(T0+.027*Side);
                        const P Edge=(Radial(T0)^Y)*Radius*.019;
                        M.Quad(Shadow,A0-Edge+H0*.021,A0+Edge+H0*.021,B0+Edge+H0*.021,B0-Edge+H0*.021,Y*Side);
                    }
                    const FFinish Color=Rims==2?FFinish(31,60,103):Is(TEXT("coupe"))?FFinish(255,72,13):FFinish(213,42,39);
                    const P Case=H0*.714+X*(I<2?-.681:.681)*Radius;
                    Pad.Press(Color,Case,P(.306*Radius,HalfWidth*.223,.674*Radius),.019,.529);
                    Pad.Block(White,Case+H0*.133,P(.034,.011,.007));
                    M.Ring(Bright,H0*1.023,Y,Radius*.995,.013*Radius,36,4);
                }
                if (Rims==4 || (Is(TEXT("electric")) && !Rims))
                {
                    M.Rod(Gun,H0*.579,H0*.922,Radius*.963,24);
                    M.Ring(Bright,H0*.974,Y,Radius*.662,.019*Radius,24,5);
                    M.Ring(Paint,H0*.994,Y,Radius*.249,.042*Radius,24,5);
                }
                if ((Slick||Rims==3)&&!Options.Tyres)
                {
                    FFinish Stripe=Slick?Amber:Paint;
                    Stripe.Mat=EMat::Rubber;
                    M.Ring(Stripe,H0*1.04,Y,Radius*1.3,.026*Radius,32,5);
                }
                for (int J=0; J<N; ++J)
                {
                    double T=double(J)/N;
                    P Spoke=Radial(T),End=Radial(T+(Rims==1?.04:Rims==4?.082:Blade?.048:Vintage?0.:.013)*Side);
                    if (Wire)
                    {
                        P Tip=Radial(T+(J%2?.087:-.087));
                        M.Rod(Bright,H0*(J%2?.802:1.031)+Spoke*Radius*.144,H0+Tip*Radius*.963,.005,5);
                        continue;
                    }
                    P D1=(Spoke^Y)*(Radius*(BMX?.012:Rims==3?.227:Vintage?.148:Blade?.064:.094));
                    P D2=(End^Y)*(Radius*(BMX?.012:Rims==3?.161:Vintage||Offroad?.134:Blade?.086:.071));
                    P Start=H0*.88+Spoke*Radius*.14,Stop=H0+End*Radius*.96;
                    M.Foil(Face,Start-D1,Start+D1,Stop+D2,Stop-D2,BMX?.003:Radius*.086,Y);
                    if (!BMX && Is(TEXT("coupe")) && !Rims)
                    {
                        P Tip=H0+Radial(T+.063*Side)*Radius*.96;
                        const P Fork=FMath::Lerp(Start,Stop,.207);
                        M.Foil(Face,Fork-D1*.881,Fork+D1*.687,Tip+D2*.524,Tip-D2*.619,Radius*.071,Y);
                        M.Foil(Gun,Fork-D1*.411,Fork+D1*.411,Stop+D2*.371,Stop-D2*.371,Radius*.092,Y);
                    }
                    if (Vintage||Offroad)
                        M.Foil(Gun,Start-D1*.58,Start+D1*.58,Stop+D2*.51,Stop-D2*.51,Radius*.095,Y);
                }
                M.Rod(Gun,H0*.94,H0*1.07,Radius*.205,12);
                M.Rod(Rims==2?Carbon:Paint,H0*1.06,H0*1.089,Radius*.112,10);
                if (!Bike && !Slick)
                {
                    for (int J=0;J<5;J++)
                    {
                        P A0=Radial(J/5.)*Radius*.157;
                        M.Rod(Alloy,H0*1.07+A0,H0*1.103+A0,Radius*.031,5);
                    }
                }
            }
            const double Scale=WheelScale(I<2);
            if (Scale!=1.)
            {
                for (auto& Pair:M.Sections)
                {
                    Pair.Value.SectionLocalBox.Init();
                    for (auto& Point:Pair.Value.ProcVertexBuffer)
                    {
                        Point.Position*=Scale;
                        Pair.Value.SectionLocalBox+=Point.Position;
                    }
                }
            }
            if (Twin) Add(static_cast<EChannel>(RimFL+I),Hub(I)-Offset)=M;
            if (Is(TEXT("dray"))&&I>=2)
                Add(static_cast<EChannel>(RimFL+I),Hub(I)-Y*(I==2?-.276:.276))=M;
        }
    }

    void Console(P Center,double Scale)
    {
        FMesh& M=Add(Interior);
        DisplayCenter=Center;
        DisplaySize=Scale;
        if (PeriodCabin()) return;
        M.Press(Leather,Center+X*.103*Scale,P(.171,.489,.232)*Scale,.037*Scale,.452);
        M.Press(Gun,Center+X*.032*Scale,P(.051,.446,.192)*Scale,.021*Scale,.347);
        M.Press(Black,Center+X*.016*Scale,P(.026,.423,.174)*Scale,.011*Scale,.217);
        M.Bar(Rubber,Center+P(.037,-.218,.107)*Scale,Center+P(.037,.218,.107)*Scale,.124*Scale,.029*Scale);
        for (double Sign:{-1.,1.})
        {
            M.Block(Paint,Center+P(.017,Sign*.228,-.018)*Scale,P(.022,.014,.127)*Scale);
            M.Rod(Grey,Center+P(.004,Sign*.218,.069)*Scale,Center+P(.014,Sign*.218,.069)*Scale,.006*Scale,7);
        }
    }
    void SmallConsole(P Grip)
    {
        const double Reach=FMath::Clamp(Grip.X-Eye.X+.154,.326,.69);
        const P Center=Eye+P(Reach,0,-Reach*.236);
        Console(Center,Reach*.829);
        FMesh& M=Add(Interior);
        const P Mount=Eye+P(Reach,0,-Reach*.486);
        M.Press(Carbon,Mount,P(.261,.297,.281)*Reach,.023);
        M.Bar(Grey,Mount+X*.049,Center+X*.079-Z*.023,.052,.043);
    }
    double LoadScale() const { return FMath::Clamp(DisplaySize/.59,.57,1.); }
    P LoadDisplay() const
    {
        if (!HasCabin||Eye.Y>=-.03||PeriodCabin()||
            (Spec.Kind!=EKind::Car&&Spec.Kind!=EKind::Amphibian)||
            Spec.Ability==TEXT("tank")||Spec.Ability==TEXT("dozer")) return O;
        return P(-.067,.173,-.031)*LoadScale()+Y*(.491*DisplaySize);
    }
    void Cabin(double Width,double Floor,double Height,double Seat,double Dashboard,bool Single=false)
    {
        HasCabin=true;
        double Mid=Single?0.:-Width*.40;
        Eye=P(Seat,Mid,Height);
        FMesh& M=Add(Interior);
        const double Reach=FMath::Clamp(Dashboard-Seat-.213,.37,1.113);
        const double Scale=FMath::Clamp(Reach*.983,.356,1.154);
        const double ScreenZ=Height-Reach*.23;
        const double Shelf=FMath::Min(Floor,Height-Reach*.307-.109);
        M.Block(Leather,P(Dashboard+.07,0,Shelf-.06),P(.46,Width*1.92,.24));
        M.Block(Trim,P(Dashboard-.15,0,Shelf-.04),P(.031,Width*1.87,.037));
        Console(P(Seat+Reach,Mid,ScreenZ),Scale);
        M.Press(Leather,P(Seat+Reach+.144,0,ScreenZ-.417),
            P(.257,Width*1.992,.702),.041,.261);
        M.Press(Gun,P(Seat+Reach+.011,0,ScreenZ-.094),
            P(.019,Width*1.923,.016),.007);
        M.Press(Leather,P(Seat+Reach+.153,Mid,(Floor+ScreenZ)*.5-.059),
            P(.207,.456*Scale,FMath::Max(.167,ScreenZ-Floor+.146)),.021,.316);
        for (double D:{-1.,1.})
        {
            M.Block(Leather,P(Seat,Width*D,Floor-.24),P(1.26,.09,.52));
            M.Bar(Grey,P(Seat+.1,Width*D*.929,Floor-.176),P(Seat+.39,Width*D*.929,Floor-.165),.039,.027);
            M.Block(Rubber,P(Dashboard-.18,D*Width*.79,Floor-.04),P(.07,.139,.069));
        }
        if (!Single)
        {
            const P Stack(Seat+Reach+.011,FMath::Max(.059,Mid+.474*Scale+.173),ScreenZ-.051);
            if (PeriodCabin())
            {
                const FFinish Veneer(97,45,31),Bakelite(227,211,163),Brass(208,153,78,EMat::Metal);
                M.Press(Veneer,Stack,P(.097,.356,.196),.039,.576);
                M.Press(Brass,Stack-X*.047,P(.022,.323,.142),.009,.626);
                M.Press(Rubber,Stack-X*.059,P(.013,.292,.128),.006,.465);
                M.Press(Bakelite,Stack+P(-.066,0,.023),P(.011,.191,.046),.004,.429);
                for (int I=0;I<25;I++)
                {
                    const P Mark=Stack+P(-.073,.0071*(I-12),.035);
                    M.Block(Black,Mark,P(.006,.002,I%4==0?.014:.007));
                }
                M.Block(Red,Stack+P(-.077,.021,.023),P(.004,.003,.043));
                for (int I=0;I<6;I++)
                    M.Press(Bakelite,Stack+P(-.074,.029*(I-2.5),-.029),P(.028,.021,.023),.008);
                for (double Side:{-1.,1.})
                {
                    const P Knob=Stack+P(-.067,Side*.119,0);
                    M.Rod(Brass,Knob,Knob-X*.023,.022,14);
                    M.Rod(Bakelite,Knob-X*.021,Knob-X*.029,.016,14);
                    M.Rod(Gun,Knob-X*.028,Knob-X*.031,.007,10);
                }
                return;
            }
            const P PanelOffset=LoadDisplay();
            if (!PanelOffset.IsZero())
            {
                const P Surface=DisplayCenter+PanelOffset;
                const double Unit=LoadScale();
                M.Press(Carbon,Surface+P(.079,0.,-.019)*Unit,P(.106,.357,.204)*Unit,.027*Unit,.284);
                M.Press(Black,Surface+P(.032,0.,-.019)*Unit,P(.018,.324,.178)*Unit,.007*Unit);
                M.Press(Gun,Surface+X*.024*Unit,P(.037,.339,.144)*Unit,.009*Unit,.399);
                M.Press(Shadow,Surface+X*.014*Unit,P(.022,.324,.129)*Unit,.008*Unit,.294);
                for (double Side:{-1.,1.})
                {
                    const P Button=Surface+P(.016,Side*.131,-.092)*Unit;
                    M.Rod(Grey,Button+X*.02*Unit,Button-X*.013*Unit,.025*Unit,13);
                    M.Rod(Leather,Button-X*.013*Unit,Button-X*.023*Unit,.019*Unit,13);
                    M.Block(Side<0.?Ice:Orange,Button+P(-.024,Side*.007,.006)*Unit,P(.004,.005,.007)*Unit);
                    for (int I=0;I<3;I++)
                        M.Press(Charcoal,Surface+P(.011,Side*(.024+.031*I),-.092)*Unit,P(.019,.027,.022)*Unit,.006*Unit);
                }
                return;
            }
            M.Press(Carbon,Stack,P(.092,.357,.204),.027,.284);
            M.Press(Black,Stack-X*.046,P(.018,.324,.178),.007);
            for (double Side:{-1.,1.})
            {
                for (int I=0;I<4;I++)
                {
                    P Fin=Stack+P(-.059,Side*.079,.019+.017*I);
                    M.Block(Gun,Fin,P(.011,.137,.009));
                }
                const P Dial=Stack+P(-.071,Side*.093,-.041);
                M.Rod(Grey,Dial+X*.021,Dial-X*.012,.039,14);
                M.Rod(Rubber,Dial-X*.013,Dial-X*.024,.032,14);
                M.Block(Side<0.?Ice:Orange,Dial+P(-.026,Side*.013,.013),P(.009,.007,.013));
            }
            M.Press(Red,Stack+P(-.064,0,-.037),P(.022,.049,.039),.007);
        }
    }
    template <class FPoint> void WindshieldTrim(FMesh& M,FPoint Point)
    {
        Windshield.Capture(Point);
        auto Face=[](double,double){return X+Z;};
        const P Lift(.009,0,.011);
        for (double Side:{0.,1.})
        {
            M.Surface(Black,1,14,[&](double U,double V){
                return Point(Lerp(Side,.5,U*(Side?.083:.091)),V)+Lift*.547;},Face);
            M.Surface(Rubber,8,1,[&](double U,double V){
                return Point(U,Lerp(Side,.5,V*.077))+Lift*.613;},Face);
            auto GlassPoint=[&](double T,double Thickness){
                return Point(.043+.066*T+Thickness,.064+Side*.439+.379*T)+Lift*1.461;};
            const P Pivot=Point(.019,.086+Side*.447)+Lift;
            const P Joint=GlassPoint(.621,.019);
            M.Rod(Grey,Pivot,Joint,.008,6);
            M.Surface(Charcoal,9,1,[&](double U,double V){
                return GlassPoint(U,.017*(2.*V-1.));},Face);
            M.Block(Gun,Joint,P(.039,.051,.016));
        }
        const P Mount=Point(.937,.5)-X*.056;
        const P Center=Mount-P(.076,0,.051);
        M.Rod(Charcoal,Mount+X*.051,Center,.013,8);
        M.Press(Leather,Center,P(.051,.247,.074),.016,.591);
        M.Press(Alloy,Center-X*.026,P(.013,.216,.051),.006,.621);
        M.Block(FFinish(106,255,184,EMat::Unlit),Center+P(-.019,.071,-.037),P(.007,.013,.009));
    }
    void Automobile();
    void GlazedCabin(double Width,double Sill,double Rear,bool Single=false);
    uint8 WindowDensity() const
    {
        constexpr uint8 Density[]={102,224,142,157,191};
        return Density[Options.Tint];
    }
    void HeritageCar();
    void Specialist();
    void GravelTruck();
    void Sculpt();
    void Equipment();
    void OpenWheel();
    void RaceMachine();
    void HeritageRacer();
    void Longtail();
    void WinchBuggy();
    void WinchAssembly(P Fairlead,FFinish Safety);
    void FreightRig();
    void Trident();
    void DragCanopy();
    void Motorcycle();
    FMesh& Handlebar(P Pin) {BikeRig.Pin=Pin;return Add(BikerBars);}
    void BikeRider(FFinish Suit,P Hip,P Helmet,P Grip,P Foot,double Scale=1.,bool WithLegs=true);
    FMesh& WheelPilot(FFinish Suit,P Hip,P Helmet,P Wheel,P Grip,P Foot,double Scale=1.,bool WithLegs=true);
    FMesh& OpenHelm(P Center,double Radius,FFinish Rim=Rubber);
    void Outriggers();
    void Cycle();
    void PedalRig();
    void ActiveCycle();
    void StreetBike();
    void Quad();
    void Tracked();
    void TrackRun(FMesh& M,double Sign,double Outer,double Row,double Width);
    void HeavyMachine();
    void StuntMachine();
    void DesertSpecial();
    void DriftTruck();
    void ExperimentalRide();
    void VoyageCraft();
    void AirVariants();
    void Trailer();
    void RapidResponse();
    void CrossingMachine();
    void FestivalCycle();
    void FlightLine();
    void SpecialtyBike();
    void EquipmentYard();
    void ValleyMachine();
    void RaceFlight();
    void Finale();
    void Worksite();
    void TruckBody();
    void Traffic();
    void Aircraft();
    void FleetAir();
    void AirSpecial();
    void AirShow();
    void Parafoil();
    void Marine();
    void Watercraft();
    void ShoreCraft();
    void Hovercraft();
    void Customize();
    void SignalLamps();
    // Surface queries for the garage run before this pass. Builders may add
    // separate pieces for a dash, seats and trim while they work, but identical
    // visibility, transforms and materials only need one render section.
    void JoinShell()
    {
        FMesh* Group[8]={};
        int32 Write=0;
        for (int32 I=0;I<Parts.Num();I++)
        {
            FPart& Part=*Parts[I];
            if (Part.Mesh.Sections.IsEmpty()) continue;
            int32 Slot=INDEX_NONE;
            if (Part.Origin.IsZero()&&Part.Basis.IsIdentity())
            {
                switch (Part.Channel)
                {
                    case Body: Slot=0; break;
                    case Outside: Slot=1; break;
                    case Interior: Slot=2; break;
                    case Occupant: Slot=3; break;
                    case Headlamps: Slot=4; break;
                    case BrakeLamp: Slot=5; break;
                    case ReverseLamp: Slot=6; break;
                    case DoorLens: Slot=7; break;
                    default: break;
                }
            }
            if (Slot!=INDEX_NONE&&Group[Slot])
            {
                if (Part.Mesh.Printed) Group[Slot]->Printed=Part.Mesh.Printed;
                auto& Output=Group[Slot]->Sections;
                for (auto& Pair:Part.Mesh.Sections)
                {
                    auto& Source=Pair.Value;
                    if (Source.ProcIndexBuffer.IsEmpty()) continue;
                    auto& Target=Output.FindOrAdd(Pair.Key);
                    if (Target.ProcVertexBuffer.IsEmpty())
                    {
                        Target=MoveTemp(Source);
                        continue;
                    }
                    const int32 Offset=Target.ProcVertexBuffer.Num();
                    for (auto& Index:Source.ProcIndexBuffer) Index+=Offset;
                    Target.ProcVertexBuffer.Append(MoveTemp(Source.ProcVertexBuffer));
                    Target.ProcIndexBuffer.Append(MoveTemp(Source.ProcIndexBuffer));
                    Target.SectionLocalBox+=Source.SectionLocalBox;
                }
                continue;
            }
            if (Slot!=INDEX_NONE) Group[Slot]=&Part.Mesh;
            if (Write<I) Parts[Write]=MoveTemp(Parts[I]);
            ++Write;
        }
        Parts.SetNum(Write,EAllowShrinking::No);
    }
    void Build()
    {
        if (Is(TEXT("semitrailer"))) {Trailer();Wheels();return;}
        switch (Spec.Kind)
        {
            case EKind::Bike:
                if (Is(TEXT("maxiscoot"))||Is(TEXT("paddlebike"))||Is(TEXT("boardtrack"))) {SpecialtyBike();Wheels();break;}
                if (Is(TEXT("splitrim"))) {ExperimentalRide();break;}
                if (Is(TEXT("jetbike"))) {ExperimentalRide();Wheels();break;}
                if (Is(TEXT("policebike"))) {RapidResponse();Wheels();break;}
                if (Is(TEXT("longcycle"))||Is(TEXT("parabike"))) {FestivalCycle();Wheels();break;}
                if (Is(TEXT("snowbike"))) {DesertSpecial();break;}
                if (Is(TEXT("sidecar"))) Outriggers();
                else if (Is(TEXT("velomobile"))||Is(TEXT("emoto"))) ActiveCycle();
                else if (Bicycle()) Cycle();
                else if (Is(TEXT("sportbike"))||Is(TEXT("motocross"))) Motorcycle();
                else StreetBike();
                Wheels(); break;
            case EKind::Plane:
            case EKind::Jet:
            case EKind::Heli:
            case EKind::Glider:
                if (Spec.Ability==TEXT("canopy")) Parafoil();
                else if (Is(TEXT("suitjet"))) Finale();
                else if (Is(TEXT("gyrostrike"))||Is(TEXT("showheli"))) RaceFlight();
                else if (Is(TEXT("speedliner"))||Is(TEXT("heavyprop"))||Is(TEXT("microjet"))) FlightLine();
                else if (Is(TEXT("jetpack"))) CrossingMachine();
                else if (Is(TEXT("skyballoon"))||Is(TEXT("paramotor"))||Is(TEXT("compoundheli"))) AirVariants();
                else if (Is(TEXT("stuntmono"))||Is(TEXT("airbrake"))||Is(TEXT("amphfloat"))||Is(TEXT("dustbiplane"))) AirShow();
                else if (Is(TEXT("airship"))||Is(TEXT("ultralight"))||Is(TEXT("tiltfan"))||Is(TEXT("pushfloat"))) AirSpecial();
                else if (Is(TEXT("fighter"))||Is(TEXT("racer"))||Is(TEXT("scout"))||Is(TEXT("vtol"))||Is(TEXT("delta"))) Aircraft();
                else FleetAir();
                break;
            case EKind::Boat:
            case EKind::Sub:
            case EKind::Hover:
                if (Is(TEXT("crabclaw"))) Proa::Hull(*this);
                else if (Is(TEXT("foilbike"))) ActiveCycle();
                else if (Is(TEXT("subescoot"))||Is(TEXT("jetstream"))||Is(TEXT("riversteam"))) VoyageCraft();
                else if (Is(TEXT("bigcushion"))||Is(TEXT("racecushion"))) Hovercraft();
                else if (Is(TEXT("powerboat"))||Is(TEXT("jetski"))||Is(TEXT("mini"))||Is(TEXT("hover"))) Marine();
                else if (Is(TEXT("airboat"))||Is(TEXT("riverjet"))||Is(TEXT("outrigger"))||Is(TEXT("racehydro"))) ShoreCraft();
                else Watercraft();
                break;
            default:
                if (Is(TEXT("stretch"))) {Sprint::Chassis(*this);Wheels();break;}
                if (Is(TEXT("torpedogp"))) {Period::Laurel(*this);Wheels();break;}
                if (Is(TEXT("saloon64"))||Is(TEXT("rotarygt"))) {Period::Touring(*this);Wheels();break;}
                if (Spec.Ability==TEXT("tank")) { Tracked(); break; }
                if (Is(TEXT("trackwork"))) { HeavyMachine(); break; }
                if (Is(TEXT("miniloader"))) {EquipmentYard();break;}
                if (Is(TEXT("combine"))||Is(TEXT("hinge"))||Is(TEXT("tipper"))||Is(TEXT("dray")))
                {ValleyMachine();Wheels();break;}
                if (Is(TEXT("hydrocar"))) {Finale();Wheels();break;}
                if (Is(TEXT("fanracer"))) {RaceFlight();Wheels();break;}
                if (Is(TEXT("orchard"))||Is(TEXT("sprayer"))) {EquipmentYard();Wheels();break;}
                if (Is(TEXT("snowmobile"))) { Outriggers(); break; }
                if (Is(TEXT("icesail"))) { ExperimentalRide(); break; }
                if (Is(TEXT("trike"))) Outriggers();
                else if (Is(TEXT("crashtender"))) RapidResponse();
                else if (Is(TEXT("equad"))) FestivalCycle();
                else if (Is(TEXT("divecoupe"))||Is(TEXT("quadboat"))) CrossingMachine();
                else if (Is(TEXT("tractor6"))||Is(TEXT("winchrig"))||Is(TEXT("openbus"))) FreightRig();
                else if (Is(TEXT("sandrail"))||Is(TEXT("monsterbus"))) DesertSpecial();
                else if (Is(TEXT("drifttruck"))) DriftTruck();
                else if (Is(TEXT("magkart"))||Is(TEXT("mechanic"))||Is(TEXT("flyingcar"))) StuntMachine();
                else if (Is(TEXT("armoured6x6"))||Is(TEXT("swimtruck"))) HeavyMachine();
                else if (OldTimer()) HeritageCar();
                else if (Is(TEXT("minitruck"))||Is(TEXT("sandrig"))) GravelTruck();
                else if (Is(TEXT("clubman"))||Is(TEXT("canam"))||Is(TEXT("r969"))||Is(TEXT("lsr"))||
                    Is(TEXT("hillclimb"))||Is(TEXT("groupe"))) Specialist();
                else if (Profile) Sculpt();
                else if (Is(TEXT("anchor"))) WinchBuggy();
                else if (Is(TEXT("trident"))) Trident();
                else if (Is(TEXT("outlaw"))) Longtail();
                else if (Is(TEXT("sixwheel"))||Is(TEXT("silverscreen"))||Is(TEXT("compactcart"))) HeritageRacer();
                else if (Circuit()) RaceMachine();
                else if (Industrial()) Worksite();
                else if (Commercial()) TruckBody();
                else if (QuadBike()) Quad();
                else if (Is(TEXT("formula")) || Is(TEXT("kart")) || Is(TEXT("buggy"))) OpenWheel();
                else { Automobile(); Equipment(); }
                Wheels();
        }
        if (DisplaySize<=0.&&Spec.Ability!=TEXT("canopy"))
            SmallConsole(Eye+P(.389,.174,-.159));
        if (Options.Tint||Options.Lights||Options.Glow||Options.Addons||Options.Exhaust||Options.Wing||Options.Bumper) Customize();
        if (Spec.Kind==EKind::Car||Spec.Kind==EKind::Bike||Spec.Kind==EKind::Amphibian) SignalLamps();
        JoinShell();
    }
};
}
