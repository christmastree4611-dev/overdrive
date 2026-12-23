// Independent art review utility. Reuses the shipping procedural builders and
// Unreal math to check shapes, wheel clearances and finish assignments in seconds.
#include "Fleet.cpp"
#include "PilotLook.cpp"
#include "PilotRig.cpp"
#include "VehicleCars.cpp"
#include "VehicleSpecial.cpp"
#include "VehicleCoast.cpp"
#include "VehicleAviation.cpp"
#include "VehicleEquipment.cpp"
#include "VehicleCycles.cpp"
#include "VehicleUtility.cpp"
#include "VehicleTraffic.cpp"
#include "VehicleWater.cpp"
#include "VehicleFlight.cpp"
#include "VehicleSculpt.cpp"
#include "VehicleRacing.cpp"
#include "VehicleCustomize.cpp"
#include "VehicleParafoil.cpp"
#include "VehicleTransforms.cpp"
#include "VehicleHeritage.cpp"
#include "VehicleSpeedway.cpp"
#include "VehicleGravel.cpp"
#include "VehicleShore.cpp"
#include "VehicleAirSpecial.cpp"
#include "VehicleOutriggers.cpp"
#include "VehicleActiveCycle.cpp"
#include "VehicleHeritageRacer.cpp"
#include "VehicleLongtail.cpp"
#include "VehicleHovercraft.cpp"
#include "VehicleHeavy.cpp"
#include "VehicleStunt.cpp"
#include "VehicleGrid.cpp"
#include "VehicleDesert.cpp"
#include "VehicleDriftTruck.cpp"
#include "VehicleAirShow.cpp"
#include "VehicleExperimental.cpp"
#include "VehicleVoyage.cpp"
#include "VehicleAirVariants.cpp"
#include "VehicleCabins.cpp"
#include "VehicleTrailer.cpp"
#include "VehicleResponse.cpp"
#include "VehicleFreight.cpp"
#include "VehicleCrossing.cpp"
#include "VehicleFestival.cpp"
#include "VehicleFlightLine.cpp"
#include "VehicleSpecialtyBike.cpp"
#include "VehicleEquipmentYard.cpp"
#include "VehicleVale.cpp"
#include "VehicleRaceFlight.cpp"
#include "VehicleFinale.cpp"
#include "VehicleSprint.cpp"
#include "VehiclePeriodGP.cpp"
#include "VehiclePeriodTouring.cpp"
#include "VehicleProa.cpp"
#include "VehicleTyres.cpp"
#include "VehicleControlRig.cpp"
#include "VehicleRain.cpp"
#include "VehicleDamageGeometry.h"
#include "VehicleWheelDamage.h"
#include "VehicleTyreShape.h"
#include "VehicleService.h"
#include "VehicleTornPanel.cpp"
#include "VehicleInstruments.h"
#include <cstdio>
#include <cmath>
#include "Pilots.h"

namespace Preview {
using namespace OD;
using namespace OD::Coachwork;
// CPU reference for the vertex-stage offsets in Tools/Fleet/Tyre.py.
static P TyreOffset(const FProcMeshVertex& Point,const FVector4f& Data)
{
    const double Gap=Sat(1.-Point.UV0.X*Data.X-Point.UV0.Y*Data.Y);
    const double Cut=.036*Data.Z;
    const double Contact=1.-Ease((Gap-Cut)/.118);
    const double Radial=FMath::Min(Gap,Cut)*Contact*Point.UV1.X;
    const double Lateral=(Data.W*Point.UV1.X+Data.Z*Point.UV1.Y)*Contact;
    return P(Data.X*Radial,Lateral,Data.Y*Radial);
}
static bool VerifyTyre()
{
    FProcMeshSection Section;
    FMesh::Point(Section,P(.237,.14,0),Y,FColor::Black);
    for (int I=0;I<48;I++)
        FMesh::Point(Section,FQuat(Y,I*Tau/48.).RotateVector(-Z)*.346,-Z,FColor::Black);
    Tyre::Encode(Section,34.6);
    FWheel W;
    W.Contact=true;
    W.Load=3827.f;
    W.Deflection=.021f;
    for (int I=0;I<64;I++)
    {
        const FQuat Wheel=FQuat(Z,1.171)*FQuat(Y,I*.183);
        const auto Data=Tyre::Contact(W,Wheel,-Z,3827.,34.6);
        int Ground=0;
        if (!TyreOffset(Section.ProcVertexBuffer[0],Data).IsNearlyZero()) return false;
        for (const auto& Point:Section.ProcVertexBuffer)
        {
            const P Local=Point.Position+TyreOffset(Point,Data);
            const P Q=Wheel.RotateVector(Local);
            if (Q.ContainsNaN()||Q.Z<-34.6001) return false;
            if (Q.Z<-34.5999)
            {
                if (FMath::Abs(Local.Y+2.1)>.001) return false;
                Ground++;
            }
        }
        if (Ground<3||Ground>5) return false;
    }
    W.Contact=false;
    for (const auto& Point:Section.ProcVertexBuffer)
        if (!TyreOffset(Point,Tyre::Contact(W,FQuat::Identity,-Z,3827.,34.6)).IsZero()) return false;
    W.Contact=true;
    W.Load=0.f;
    for (const auto& Point:Section.ProcVertexBuffer)
        if (!TyreOffset(Point,Tyre::Contact(W,FQuat::Identity,-Z,3827.,34.6)).IsZero()) return false;
    return true;
}
static bool VerifyProa()
{
    for (int Step=-20;Step<=20;Step++) for (int Height=0;Height<=10;Height++)
    {
        const double Lean=35.*Step/20.,Rise=Height*.1,Angle=Step*2.735;
        auto Pose=[&](int Id){return Proa::Pose(Id,Lean,Rise,Angle,Step*1.85);};
        const auto Hinge=Pose(ProaFloat);
        const P Pin=Proa::RingPin()*100.;
        if (Hinge.ContainsNaN()||!Hinge.TransformPosition(Pin).Equals(Pin,.001)) return false;
        for (int I=0;I<2;I++)
        {
            const auto Strut=Pose(I?ProaPostR:ProaPostL);
            const auto Wing=Pose(I?ProaFoilR:ProaFoilL);
            const auto Line=Pose(I?ProaSheetOuter:ProaSheetInner);
            const P Hit=Strut.TransformPosition(-Z*79.1);
            if (!Hit.Equals(Wing.GetTranslation(),.001)) return false;
            const P End=Proa::Heel()+FQuat(Z,FMath::DegreesToRadians(Angle)).RotateVector(Proa::Clew());
            if (!End.Equals(Line.TransformPosition(X*100.)*.01,.0001)) return false;
        }
        const double Slide=Pose(ProaSeat).GetTranslation().Y;
        if (FMath::Abs(Slide)>86.101||Slide*Lean<0.) return false;
    }
    return true;
}
static bool VerifyService()
{
    for (int Frame=0;Frame<=120;Frame++)
    {
        const double Service=Frame/120.;
        const double Slide=Sprint::Stroke(1.,Service);
        if (Service>.18&&Service<.82&&Slide!=0.) return false;
        if ((Service==0.||Service==1.)&&Slide!=.55) return false;
        for (int I=0;I<4;I++)
        {
            const double Dx=Sprint::Shift(RimFL+I,Slide).X;
            if (Dx!=Sprint::Shift(CaliperFL+I,Slide).X||Dx!=Sprint::Shift(LinkFL+I,Slide).X||
                Dx!=Sprint::Shift(I<2?SprintNose:SprintTail,Slide).X||FMath::Abs(Dx)>55.001) return false;
        }
    }
    for (double Sign:{-1.,1.})
    for (double Axle:{-1.68,-1.36,.806,1.187,1.805})
    {
        const double Radius=Axle>1.1&&Axle<1.9?.212:.355;
        const double Spin=96.17*Axle;
        P Last[2]={O,O};
        const FQuat Q=FQuat(Z,.136)*FQuat(X,.043)*FQuat(Y,Spin);
        for (int Frame=0;Frame<=512;Frame++)
        {
            const double T=Frame/512.;
            const double Rise=BoxStop::Rise(T);
            const double Lift=BoxStop::Elevation(T);
            if (Lift<0.||Lift>.120001||(T>.3&&T<.75&&Lift!=.12)) return false;
            const P Center(Axle,Sign*.84,Radius+BoxStop::Travel(0.,Rise));
            const FTransform AtHub(Q,Center*100.);
            for (int Set=0;Set<=1;Set++)
            {
                auto Wheel=BoxStop::Transfer(AtHub,T,Lift,Set!=0,Radius,Spin);
                const P At=Wheel.GetTranslation()*.01;
                if (Wheel.ContainsNaN()||!Wheel.IsValid()||Sign*At.Y<.8399||At.Z+Lift<Radius-.0001)
                    return false;
                if (Frame&&(Last[Set]-At).Size()>.047) return false;
                if ((Set?1.-T:T)<.305&&!Wheel.Equals(AtHub)) return false;
                Last[Set]=At;
            }
            if ((Last[0]-Last[1]).Size()<2.*Radius) return false;
        }
    }
    return true;
}
static bool VerifyRain()
{
    FWindscreen Pane;
    Pane.Capture([](double U,double V){return P(.62-U*.28,(V-.5)*1.46,.413*U-.216);});
    FRainFilm Rain;
    FMesh Assembly;
    FState S;
    S.Vel=P(48.,3.7,2.);
    Rain.Build(Assembly,Pane,O,.39,0.);
    if (!Rain.Dry()) return false;
    const auto Rest=Rain.Arms;
    const int Num=Rain.Water.Num();
    bool Swept=false;
    for (int I=0;I<660;I++)
    {
        const double Amount=I<240?I/240.:I<329?1.:0.;
        const auto Previous=Rain.Arms.Last();
        S.Rot=FQuat(X,I*Tau/660.);
        Rain.Step(S,1./90.,Amount);
        if (Rain.Arms.Num()!=Rest.Num()||Rain.Water.Num()!=Num||Rain.Arms.Last().ContainsNaN()) return false;
        if (I>200&&I<329&&(Rain.Dry()||(Rain.Arms.Last()-Previous).Size()>5.)) return false;
        if ((Rain.Arms.Last()-Rest.Last()).Size()>8.) Swept=true;
    }
    return Rain.Dry()&&Swept&&Rain.Arms==Rest;
}
static bool VerifyTimer()
{
    FMesh Panel;
    FReadout R;
    FState S;
    R.Layout(Panel,.61,EKind::Car,false,false,true);
    if (R.Timer.First<0||R.Timer.Points.Num()!=224) return false;
    for (int Delta:{MAX_int32,-9999,-31,0,1,258,9999,MAX_int32})
    {
        R.SplitDelta=Delta;
        if (!R.Display(S,8500.)||R.Display(S,8500.)) return false;
        for (int K=0;K<R.Timer.Points.Num();K++)
        {
            const P Point=R.Vertices[R.Timer.First+K];
            if (Point.ContainsNaN()||Point.IsZero()!=(Delta==MAX_int32)) return false;
            if (Delta==MAX_int32||K<12||K>=16) continue;
            const FColor Color=R.Colors[R.Timer.First+K];
            if ((Delta<0&&Color.G<=Color.R)||(Delta>0&&Color.G>=Color.R)) return false;
        }
    }
    return true;
}
static bool VerifyInstruments()
{
    FReadout Readout;
    FMesh Screen;
    FState S;
    Readout.Layout(Screen,.514,EKind::Plane,false,true);
    int Count=0;
    const int32 First=Readout.AttitudeLevel.Start;
    for (int Tilt=-90;Tilt<=90;Tilt+=10) for (int Roll=-180;Roll<=180;Roll+=15)
    {
        S.Rot=FRotator(Tilt,(13*Count++)%360,Roll).Quaternion();
        Readout.Display(S,7810.);
        if (Readout.Vertices.Num()!=Readout.Colors.Num()) {std::printf("color count mismatch\n"); return false;}
        if (Readout.Vertices.Num()!=First+Attitude::FLevel::Arc+2+Attitude::FLevel::Lines*4) {std::printf("channel size mismatch %d %d\n",Readout.Vertices.Num(),First);return false;}
        const P Up=S.Rot.UnrotateVector(Z);
        const auto Rotation=Attitude::Roll(Up);
        for (int I=First;I<Readout.Vertices.Num();I++)
        {
            const P Local=Rotation.UnrotateVector(Readout.Vertices[I]/51.4-Attitude::Center(-1.))/Attitude::Radius;
            if (Local.ContainsNaN()||Local.SizeSquared()>1.) {std::printf("arc clip %d %d %d %f\n",I,Tilt,Roll,Local.Size()); return false;}
            if (I==First)
            {
                const double Expected=FMath::Clamp(-FMath::DegreesToRadians(double(Tilt))*1.117,-.958,.958);
                if (FMath::Abs(Local.Z-Expected)>.001) {std::printf("attitude %d %d %f %f\n",Tilt,Roll,Local.Z,Expected);return false;}
            }
        }
    }
    for (int I=0;I<4;I++)
    {
        const FQuat Q=FRotator(0,-90+I*90.,0).Quaternion();
        const P Cardinal=FQuat(X,-I*.25*Tau).RotateVector(Z);
        if (!Attitude::Bearing(Q).RotateVector(Cardinal).Equals(Z,.0001)) {std::printf("compass %d\n",I);return false;}
    }
    return true;
}
static bool VerifyLoadPanel()
{
    for (int Layout=0;Layout<3;Layout++)
    {
        FSpec V;
        V.Ability=Layout==1?TEXT("tandem"):Layout==2?TEXT("bogie"):TEXT("");
        FMesh Screen;
        FReadout Readout;
        auto& Plot=Readout.LoadPanel;
        Plot.Set(P(-.061,.471,-.031),V,.875);
        Readout.Layout(Screen,.61,EKind::Car);
        FState S;
        if (!Readout.Display(S,V.Redline)||Plot.Needle<0) return false;
        if (Readout.Display(S,V.Redline)) return false;
        const P Zero=Readout.Vertices[Plot.Needle];
        for (int I=0;I<4;I++)
        {
            auto& W=S.Wheels[I];
            W.Contact=true;
            W.Load=Plot.Rest[I/2];
            if (I/2==Plot.SecondAxle)
            {
                W.Load*=.5f;
                S.Tandem[I%2]=W;
            }
        }
        if (!Readout.Display(S,V.Redline)) return false;
        for (const auto& W:Plot.Wheel) if (W.Level!=5||W.Skid!=0||W.Damage!=0) return false;
        S.Damage=.391f; S.CornerDamage[2]=.747f;
        S.Wheels[1].Slip=.511f;
        S.Lateral=-9.81f;
        if (!Readout.Display(S,V.Redline)||Plot.Wheel[1].Skid!=2||Plot.Wheel[2].Damage!=2||
            !(Readout.Vertices[Plot.Needle]-Zero).Equals(-Y*2.3*.875,.001)) return false;
        S.Repair();
        for (auto& W:S.Wheels) W.Load=0.;
        for (auto& W:S.Tandem) W.Load=0.;
        S.Lateral=0.f;
        if (!Readout.Display(S,V.Redline)||Plot.Wheel[2].Damage!=0||Plot.Wheel[1].Skid!=-1||
            !Readout.Vertices[Plot.Needle].Equals(Zero,.001)) return false;
        Readout.Endurance=true;
        for (int Set=0;Set<4;Set++)
        {
            S.Tyres.Fit(Set);
            if (!Readout.Display(S,V.Redline)||Readout.Stint.LastCompound!=Set) return false;
            const auto TopLeft=Readout.Vertices[Readout.Stint.First];
            if (TopLeft.Y>-1.45||TopLeft.Z<1.95||TopLeft.Z>2.15) return false;
            if (Plot.Wheel[0].Heat!=0||Plot.Wheel[0].Life!=3) return false;
            S.Tyres.Heat[2]=S.Tyres.Ideal()+34.f;
            S.Tyres.Wear[2]=.97f;
            S.Tyres.Heat[1]=S.Tyres.Ideal()+3.f;
            if (!Readout.Display(S,V.Redline)||Plot.Wheel[2].Heat!=4||Plot.Wheel[1].Heat!=2||
                Plot.Wheel[2].Life!=0||Tyre::Markings(S.Tyres,2).W<1.9f) return false;
            if (Readout.Display(S,V.Redline)) return false;
        }
        Readout.Endurance=false;
        if (!Readout.Display(S,V.Redline)||Readout.Stint.LastCompound!=-1) return false;
    }
    return true;
}
static bool VerifyWheelPilot(const FDesign& D)
{
    auto Rig=D.BikeRig;
    if (Rig.WheelRatio<=0.) return true;
    int Num=0;
    for (auto& Part:D.Parts) if (Part->Channel==ExternalSteer)
    {
        if (!Part->Origin.Equals(Rig.Pin,.001)) return false;
        ++Num;
    }
    if (Num!=1) return false;
    for (int I=-32;I<=32;I++)
    {
        FState S;
        S.Steer=D.Spec.Steer*I/32.;
        S.Lateral=I*.55;
        S.Accel=11.*FMath::Cos(I*.47);
        const P Slide=D.Is(TEXT("crabclaw"))?Proa::Traveler(35.*I/32.):O;
        Rig.Step(S,.037,0.,Slide);
        for (int Side=0;Side<=1;Side++)
        {
            const auto& Arm=Rig.Motion[FBikeRig::SleeveL+Side];
            const auto& Lower=Rig.Motion[FBikeRig::CuffL+Side];
            const auto Point=Rig.Rest[FBikeRig::CuffL+Side].End;
            const auto Palm=Rig.Motion[FBikeRig::Hands].TransformPosition(Point*100.);
            const P Expected=(Rig.Pin+Slide+Rig.WheelAngle(S.Steer).RotateVector(Point-Rig.Pin))*100.;
            if (Palm.ContainsNaN()||Rig.HeadMotion().ContainsNaN()||!Palm.Equals(Expected,.001)||
                !Arm.TransformPosition(X*100.).Equals(Lower.GetTranslation(),.001)||
                !Lower.TransformPosition(X*100.).Equals(Palm,.001)) return false;
        }
    }
    return true;
}
static bool VerifyPedalRig(const FDesign& D)
{
    auto Rig=D.BikeRig;
    if (!Rig.Pedal||Rig.Scale<.1) return false;
    FState State;
    State.Speed=9.f;
    double Low=0.,High=0.,Rearward=0.;
    for (int I=0;I<258;I++)
    {
        const double Angle=I*Tau/29.;
        State.Grounded=I<42||I>=106;
        State.HopCharge=I<42?I/41.f:0.f;
        State.ManualTime=I>=106&&I<178?(I-106)/120.f:0.f;
        State.Sprint=I>=178?.95f:0.f;
        State.Steer=29.*FMath::Sin(Angle);
        State.PedalTime=(I%31)/120.f;
        Rig.Step(State,1./120.,Angle);
        if (Rig.HeadMotion().ContainsNaN()) return false;
        Low=FMath::Min(Low,Rig.HeadMotion().Z);
        High=FMath::Max(High,Rig.HeadMotion().Z);
        Rearward=FMath::Min(Rearward,Rig.Advance);
        for (int Side=0;Side<2;Side++)
        {
            const auto& Arm=Rig.Motion[FBikeRig::SleeveL+Side];
            const auto& Forearm=Rig.Motion[FBikeRig::CuffL+Side];
            const auto& Glove=Rig.Motion[FBikeRig::Hands];
            const auto Hand=Glove.TransformPosition(Rig.Rest[FBikeRig::CuffL+Side].End*100.);
            if (!Arm.TransformPosition(X*100.).Equals(Forearm.GetTranslation(),.001)||
                !Forearm.TransformPosition(X*100.).Equals(Hand,.001)) return false;
            auto Pose=[&](int Id){return CyclePose(Id+Side,D.PedalCenter,D.SeatPivot,Angle,&Rig);};
            const auto Leg=Pose(ThighL),Lower=Pose(ShinL),Shoe=Pose(BootL);
            const double Sign=Side?1.:-1.;
            const P Pin=(D.PedalCenter+Y*(.148*Sign)+FQuat(Y,Angle).RotateVector(Z*.149*Sign))*100.;
            if (!Leg.TransformPosition(X*40.8).Equals(Lower.GetTranslation(),.001)||
                !Lower.TransformPosition(X*40.8).Equals(Shoe.GetTranslation(),.001)||
                !Shoe.TransformPosition(-Z*6.2).Equals(Pin,.001)) return false;
        }
    }
    return Rig.Head.X<Rig.Hip.X||(Low<-.05&&High>.02&&Rearward<-.093);
}
static bool VerifyFarmRig()
{
    using namespace Vale;
    for (int I=0;I<=48;I++)
    {
        const double T=I/48.;
        const double Turn=-26.+52.*T;
        const FTransform Cutting=Pose(CropHeader,T,4.*T,Turn);
        const P Tip=Cutting.TransformPosition((P(4.42,0,.14)-HeaderPin())*100.);
        if (Tip.ContainsNaN()||Tip.Z<13.99||Tip.Z>112.) return false;
        const auto Rotor=Pose(CropReel,T,4.*T,Turn);
        if (!Rotor.GetTranslation().Equals(Cutting.TransformPosition((CutterAxis()-HeaderPin())*100.),.001)) return false;
        auto Attached=[](const FTransform& SpanPose,P Root,P End){
            return SpanPose.GetTranslation().Equals(Root,.001)&&SpanPose.TransformPosition(X*100.).Equals(End,.001);};
        for (double Sign:{-1.,1.})
        {
            if (!Attached(Pose(Sign<0.?HeaderRamL:HeaderRamR,T,4.*T,Turn),CylinderRoot(Sign)*100.,
                Cutting.TransformPosition((CylinderEnd(Sign)-HeaderPin())*100.))) return false;
            if (!Attached(Pose(Sign<0.?HingeRamL:HingeRamR,T,4.*T,Turn),
                Pose(HingeRear,T,4.*T,Turn).TransformPosition(HingeSocket(Sign)*100.),
                Pose(HingeFront,T,4.*T,Turn).TransformPosition(HingePiston(Sign)*100.))) return false;
        }
        for (bool Tall:{false,true})
        {
            const FTransform Box=Pose(Tall?GrainBed:TipBed,T,0.,Turn);
            const P Pin=BoxPin(Tall);
            const auto End=Box.TransformPosition((BoxEnd(Tall)-Pin)*100.);
            if (!Attached(Pose(Tall?GrainRam:TipRam,T,0.,Turn),BoxRoot(Tall)*100.,End)) return false;
            const auto Gate=Pose(Tall?GrainGate:TipGate,T,0.,Turn);
            if (!Gate.GetTranslation().Equals(Box.TransformPosition((GatePin(Tall)-Pin)*100.),.001)) return false;
            for (double Fill:{.01,.5,1.})
            {
                auto Load=LoadPose(Tall?GrainFill:TipFill,T,Fill);
                if (Load.ContainsNaN()||!Load.GetRotation().Equals(Box.GetRotation(),.0001)) return false;
            }
        }
    }
    return true;
}
static void Strike(FDesign& D,P At,double Power)
{
    if (Power==0.) return;
    Damage::FShape Shape(P(D.A,D.B,D.H),D.Spec.Kind!=EKind::Bike);
    Shape.Strike(At,Power);
    Damage::FStripSearch Search;
    if (D.Spec.Kind==EKind::Car||D.Spec.Kind==EKind::Amphibian)
        Search.Begin(Shape,At.X>=0.);
    TArray<Damage::FPanel> Panels;
    Damage::FSurface Result;
    for (auto& Part:D.Parts)
    {
        if (Part->Channel!=Body&&Part->Channel!=Outside&&Part->Channel!=BrakeLamp&&Part->Channel!=DoorLens&&
            Part->Channel!=Headlamps&&Part->Channel!=ReverseLamp) continue;
        for (auto& Pair:Part->Mesh.Sections)
        {
            if (Part->Channel==Outside&&Pair.Key!=EMat::Glass) continue;
            Damage::FSheet Sheet;
            Sheet.Glass=Pair.Key==EMat::Glass&&Part->Channel==Outside;
            Sheet.Lamp=Pair.Key==EMat::Neon||Pair.Key==EMat::Lamp;
            Sheet.Paint=Pair.Key==EMat::Gloss||Pair.Key>=EMat::CoatMetal;
            Sheet.Keep(Pair.Value);
            if (!Shape.Deform(Sheet,Pair.Value,Part->Origin,Result,Panels)) continue;
            Search.Collect(Sheet,Pair.Value,Result,Part->Origin);
            for (int I=0;I<Sheet.Baseline.Num();I++)
            {
                auto& V=Pair.Value.ProcVertexBuffer[I];
                V.Position=Result.Positions[I]; V.Normal=Result.Normals[I]; V.Color=Result.Colors[I];
            }
        }
    }
    auto& Overlay=D.Add();
    Shape.Fracture(Overlay,Panels);
    Damage::FTornStrip Strip;
    auto& Fascia=D.Add();
    if (Search.Build(Fascia,Overlay,Strip))
    {
        FState Test;
        Test.Vel=X*17.;
        for (int I=0;I<37;I++) Strip.Advance(Test,1./90.);
        const FTransform Pose=Strip.Pose(0.);
        if (Pose.ContainsNaN()||!Pose.TransformPosition(O).Equals(Strip.Pivot*100.,.0001)) std::exit(13);
        for (auto& Pair:Fascia.Sections) for (auto& V:Pair.Value.ProcVertexBuffer)
        {
            V.Position=Pose.TransformPosition(V.Position);
            V.Normal=Pose.TransformVectorNoScale(V.Normal);
        }
        std::printf("  %ls loose strip %.2fm above datum\n",*D.Spec.Id,Strip.Pivot.Z);
    }
}
static void FoldHybrid(FDesign& D,double Flight,double Sea)
{
    const bool Bicycle=D.Is(TEXT("foilbike"));
    if (!D.Is(TEXT("trident"))&&!D.Is(TEXT("hydro"))&&!D.Is(TEXT("tiltfan"))&&!D.Is(TEXT("vtol"))&&
        !D.Is(TEXT("trackwork"))&&!D.Is(TEXT("flyingcar"))&&!D.Is(TEXT("quadboat"))&&
        !D.Is(TEXT("miniloader"))&&!D.Is(TEXT("sprayer"))&&
        !D.Is(TEXT("fanracer"))&&!D.Is(TEXT("gyrostrike"))&&
        !D.Is(TEXT("hydrocar"))&&!D.Is(TEXT("suitjet"))&&
        !D.Is(TEXT("divecoupe"))&&!D.Is(TEXT("jetpack"))&&!Bicycle) return;
    for (auto& Part:D.Parts)
    {
        const int Id=Part->Channel;
        FTransform Pose;
        if (Id>=LiftArms&&Id<=LiftRamR) Pose=LoaderPose(Id,Flight);
        else if (Id>=MiniArms&&Id<=SprayR) Pose=FarmPose(Id,Part->Origin,Flight);
        else if (Id>=FanWheelL&&Id<=GyroBlade) Pose=RaceFlightPose(Id,Part->Origin,Flight,Flight,Flight*2.33);
        else if (Id>=SuitJet&&Id<=CarFoilFloatR) Pose=CrossingPose(Id,Part->Origin,Flight,Sea,Sea,1.);
        else if (Id>=DiveL&&Id<=BagR) Pose=DivePose(Id,Part->Origin,Sea);
        else if (Id>=PackL&&Id<=PlumeR) Pose=PackPose(Id,Part->Origin,Flight*.61,Flight,1.43);
        else if (Id>=AeroInnerL&&Id<=AeroProp) Pose=AeroPose(Id,Flight,1.031);
        else if (Id>=TriWingL&&Id<=TriFloatR)
            Pose=TridentPose(Id,Part->Origin,Flight,Sea);
        else if (Id==FoilLeg||Id==FoilWing) Pose=FoilPose(Id,Sea,Bicycle);
        else if (Id>=TiltPodL&&Id<=TiltBladeR) Pose=TiltPose(Id,Part->Origin,Flight,0.);
        else if (Id==FoilScrew) Pose=FTransform(Part->Origin*100.+FoilPose(FoilWing,Sea,Bicycle).GetTranslation());
        else if (Id>=RimFL&&Id<=RimRR)
        {
            const bool Willet=D.Is(TEXT("flyingcar"));
            const bool Trident=D.Is(TEXT("trident"));
            const bool Wave=D.Is(TEXT("hydrocar"));
            const double Tuck=Willet?Flight:Trident?FMath::Max(Sea,Flight):Sea;
            const P Up=Wave?P(0,((Id-RimFL)%2)?-32.:32.,25.):Trident?P(0,((Id-RimFL)%2)?-12.:12.,26.):Z*16.;
            Pose=FTransform(FQuat::Identity,Part->Origin*100.+Up*Tuck,P(1.-(Trident?.413:Wave?.491:.31)*Tuck));
        }
        else continue;
        Part->Origin=Pose.GetTranslation()*.01;
        for (auto& Pair:Part->Mesh.Sections)
            for (auto& Point:Pair.Value.ProcVertexBuffer)
            {
                Point.Position=Pose.TransformVector(Point.Position);
                Point.Normal=Pose.TransformVectorNoScale(Point.Normal/Pose.GetScale3D()).GetSafeNormal();
            }
    }
}
struct FSheet
{
    int Width=0,Height=0;
    TArray<FColor> Image;
    TArray<double> Depth;
    P EyeAxis,Right,Down,Light,Halfway;
    double Weather=0.;
    double Seconds=.327;
    double Fov=105.,Focal=.385,ProbeX=-1.,ProbeY=-1.;
    bool Inside=false;
    FState Mechanical;
    float Turn=0.f;
    double Stroke=0.,Deployment=0.,Fill=0.;
    int Split=MAX_int32;
    double WheelLoad=0.,Deflection=0.,SpinAngle=0.,Disc=20.;
    int Compound=-1;
    float Hop=0.f,Sprint=0.f,Manual=0.f;
    P Eye=O;
    int Left=0,Top=0,Wide=0,Tall=0;
    double Scale=1.,BiasX=0.,BiasY=0.;
    FSheet(int W,int H,double Az,double El):Width(W),Height(H)
    {
        EyeAxis=P(std::cos(Az)*std::cos(El),std::sin(Az)*std::cos(El),std::sin(El));
        Right=(EyeAxis^Z).GetSafeNormal();
        Down=(EyeAxis^Right).GetSafeNormal();
        Light=(Z*1.1+EyeAxis*.64-Right*.65).GetSafeNormal();
        Halfway=(Light+EyeAxis).GetSafeNormal();
        Depth.Init(-1e5,W*H);
        Image.Init(FColor(188,199,209),W*H);
    }
    P Project(P Position) const
    {
        if (Inside)
        {
            const P Q=Position-Eye;
            if (Q.X<=6.) return P(0,0,-1.);
            return P(Left+Wide*.5+Q.Y*Wide*Focal/Q.X,Top+Tall*.5-Q.Z*Wide*Focal/Q.X,1./Q.X);
        }
        return P((Position|Right)*Scale+BiasX,(Position|Down)*Scale+BiasY,Position|EyeAxis);
    }
    void Triangle(P A,P B,P C,P N1,P N2,P N3,FColor Color,EMat Mat,int Opacity=255,double Heat=0.)
    {
        if (Inside&&(A.Z<0.||B.Z<0.||C.Z<0.)) return;
        double Area=(B.X-A.X)*(C.Y-A.Y)-(B.Y-A.Y)*(C.X-A.X);
        if (FMath::Abs(Area)<.001) return;
        int X0=FMath::Max(0,int(FMath::Min3(A.X,B.X,C.X))),Y0=FMath::Max(0,int(FMath::Min3(A.Y,B.Y,C.Y)));
        int X1=FMath::Min(Width-1,int(FMath::Max3(A.X,B.X,C.X)+1)),Y1=FMath::Min(Height-1,int(FMath::Max3(A.Y,B.Y,C.Y)+1));
        X0=FMath::Max(Left,X0); Y0=FMath::Max(Top,Y0);
        X1=FMath::Min(Left+Wide-1,X1); Y1=FMath::Min(Top+Tall-1,Y1);
        for (int J=Y0; J<=Y1; ++J) for (int I=X0; I<=X1; ++I)
        {
            double U=((I+.5-A.X)*(C.Y-A.Y)-(J+.5-A.Y)*(C.X-A.X))/Area;
            double V=((B.X-A.X)*(J+.5-A.Y)-(B.Y-A.Y)*(I+.5-A.X))/Area;
            double W=1.-U-V;
            if (U<0 || V<0 || W<0) continue;
            int K=J*Width+I;
            double Distance=W*A.Z+U*B.Z+V*C.Z;
            if (Distance<Depth[K]) continue;
            P N=(W*N1+U*N2+V*N3).GetSafeNormal();
            if (Opacity<255&&!Inside&&(N|EyeAxis)<0.) continue;
            Depth[K]=Distance;
            if ((N|EyeAxis)<0) N=-N;
            double Value=.27+.79*FMath::Max(0.,N|Light)+FMath::Max(0.,N.Z)*.18;
            double Gloss=Mat==EMat::Metal?.39:Mat==EMat::Glass?.32:Mat==EMat::Gloss?.22:.001;
            double Reflection=FMath::Pow(FMath::Max(0.,N|Halfway),38.)*.9+FMath::Pow(1.-FMath::Max(0.,N|EyeAxis),3.)*.6;
            double Sky=(N*(N|EyeAxis)*2.-EyeAxis).Z;
            Reflection+=FMath::Exp(-FMath::Square((Sky-.337)*11.))*.32;
            if (Mat==EMat::Lamp||Mat==EMat::Neon) Value+=2.5;
            if (Mat==EMat::Unlit) Value=1.;
            FLinearColor C0=Color.ReinterpretAsLinear()*float(Value);
            C0+=FLinearColor(.76f,.87f,1.f)*float(Reflection*Gloss);
            if (Heat>300.)
            {
                // Approximate the working band of Tools/Fleet/Disc.py for this CPU preview.
                auto Channel=[&](double Start,double Span,double Gain)
                {
                    const double Unit=Sat((Heat-Start)/Span);
                    return float(Unit*Unit*Unit*Gain);
                };
                C0+=FLinearColor(Channel(300.,347.,5.9),Channel(431.,415.,1.97),Channel(609.,347.,.26),0.f);
            }
            if (Opacity<255)
            {
                const float Base=Opacity/255.f;
                const float Blend=Base+(1.-Base)*FMath::Pow(1.-Sat(N|EyeAxis),2.7);
                C0=C0*Blend+FLinearColor::FromSRGBColor(Image[K])*(1.f-Blend);
            }
            Image[K]=C0.ToFColor(true);
        }
    }
    void Draw(FDesign& D,int I0,int J0,int W,int H)
    {
        Scale=1; BiasX=0; BiasY=0;
        Left=I0; Top=J0; Wide=W; Tall=H;
        Eye=D.Eye*100.;
        const bool Foiling=D.Is(TEXT("crabclaw"));
        P TimerCenter=O;
        if (Foiling) Eye+=Proa::Traveler(Turn*35.)*100.;
        if (Inside&&D.DisplaySize>0.)
        {
            FReadout Readout;
            FMesh& Display=D.Add(Interior,D.DisplayCenter);
            FControlRig Rig;
            Rig.Set(D);
            Readout.LoadPanel.Set(D.LoadDisplay(),D.Spec,D.LoadScale());
            Readout.Configure(D.Spec);
            Readout.Slide=Sprint::Stroke(Deployment);
            Readout.SplitDelta=Split;
            Readout.Layout(Display,D.DisplaySize,D.Spec.Kind,Rig.Style==FControlRig::EStyle::Classic,
                Rig.Style==FControlRig::EStyle::Air||Rig.Style==FControlRig::EStyle::Marine,Rig.Style==FControlRig::EStyle::Race);
            if (Split!=MAX_int32&&Readout.Timer.First>=0) TimerCenter=D.DisplayCenter+Readout.Timer.Center;
            FState S;
            S.Rot=FRotator(Stroke*55.,Turn*180.,Turn*87.).Quaternion();
            S.Vel=X*(D.Spec.TopSpeed*.65);
            S.Pos.Z=155.;
            S.Deployed=Deployment;
            S.Transition=Fill;
            S.Trim=Fill;
            S.Rpm=D.Spec.Redline*.73f;
            S.Gear=FMath::Clamp(D.Spec.Gears-1,1,12);
            S.Steer=Turn*D.Spec.Steer;
            S.Omega.X=Turn*1.17;
            S.Omega.Z=Turn*.6;
            S.Boost=.634f;
            S.Damage=.213f;
            S.Lateral=Turn*11.3f;
            S.Accel=4.f;
            Readout.Endurance=Compound>=0;
            if (Compound>=0)
            {
                S.Tyres.Fit(Compound);
                for (int J=0;J<4;J++)
                {
                    S.Tyres.Heat[J]=S.Tyres.Ideal()+J*17.f-19.f;
                    S.Tyres.Wear[J]=.09f+J*.261f;
                }
            }
            for (int Corner=0;Corner<4;Corner++)
            {
                auto& Wheel=S.Wheels[Corner];
                Wheel.Contact=true;
                Wheel.Load=9.81f*D.Spec.Mass*(Corner<2?D.Spec.Bias:1.-D.Spec.Bias)*
                    (.5+Turn*(Corner%2?-.36f:.36f))*(Corner<2?.83:1.17);
                Wheel.SlipAngle=Turn*(Corner<2?7.1f:16.8f);
                S.CornerDamage[Corner]=Mechanical.CornerDamage[Corner];
            }
            if (Weather>0&&D.Windshield.Valid())
            {
                FRainFilm Rain;
                FMesh& Cover=D.Add(Interior);
                Rain.Build(Cover,D.Windshield,D.Eye,D.DisplayCenter.X,Weather*.5);
                for (double T=0.;T<Seconds;T+=1./120.) Rain.Step(S,FMath::Min(1./120.,Seconds-T),Weather*.5);
                auto& Arm=Cover.Sections.FindChecked(EMat::Rubber);
                for (int I=0;I<Rain.Arms.Num();I++)
                {
                    Arm.ProcVertexBuffer[I].Position=Rain.Arms[I];
                    Arm.ProcVertexBuffer[I].Normal=Rain.Normals[I];
                }
                auto& Film=Cover.Sections.FindChecked(EMat::Laminate);
                for (int I=0;I<Rain.Water.Num();I++) Film.ProcVertexBuffer[I].Position=Rain.Water[I];
            }
            Readout.Display(S,D.Spec.Redline);
            auto& Buffer=Display.Sections.FindChecked(EMat::Unlit).ProcVertexBuffer;
            for (int I=0;I<Buffer.Num();I++)
            {
                Buffer[I].Color=Readout.Colors[I];
                Buffer[I].Position=Readout.Vertices[I];
            }
            if (Rig.MirrorSpace>0.)
            {
                const FTransform T=Rig.RearPose(Fov);
                FMesh& Mirror=D.Add(Interior,T.GetTranslation()*.01);
                Rig.RearView(Mirror);
                for (auto& Pair:Mirror.Sections) for (auto& V:Pair.Value.ProcVertexBuffer)
                {
                    if (Pair.Key==EMat::Unlit)
                    {
                        const double U=V.UV0.X,V0=V.UV0.Y;
                        if (U<-.001||U>1.001||V0<-.001||V0>1.001) std::exit(1);
                        V.Color=V0>.5?FColor(27,34,41):FColor(82,141,187);
                    }
                    V.Position=T.TransformVector(V.Position);
                }
            }
            FMesh Controls[FControlRig::Count];
            Rig.Build(Controls);
            const auto Pose=Rig.Pose(S);
            for (int I=0;I<FControlRig::Count;I++)
            {
                const FTransform& T=Pose.Transform[I];
                FMesh& Part=D.Add(Interior,T.GetTranslation()*.01);
                Part=MoveTemp(Controls[I]);
                for (auto& Pair:Part.Sections)
                    for (auto& V:Pair.Value.ProcVertexBuffer)
                    {
                        V.Position=T.TransformVector(V.Position);
                        V.Normal=T.TransformVectorNoScale(V.Normal/T.GetScale3D()).GetSafeNormal();
                    }
            }
        }
        FBox Box(ForceInit);
        if (D.BikeRig.Scale>0.)
        {
            FState State;
            State.Grounded=Stroke>-.89;
            State.Speed=FMath::Abs(Turn)*D.Spec.TopSpeed*.497f;
            State.Steer=Turn*D.Spec.Steer;
            State.Lean=Turn*47.f;
            State.Wheels[0].Travel=State.Wheels[2].Travel=Stroke*D.Spec.Travel*.5;
            State.HopCharge=Hop;
            State.Sprint=Sprint;
            State.ManualTime=Manual;
            State.PedalTime=.01f;
            State.Accel=-Stroke*12.f;
            State.Lateral=Turn*14.67f;
            D.BikeRig.Step(State,1.,SpinAngle,Foiling?Proa::Traveler(Turn*35.):O);
        }
        int Tris=0,Verts=0,Sections=0;
        const int Sample=ProbeX>=0.&&ProbeY>=0.&&ProbeX<1.&&ProbeY<1.?
            (Top+int(ProbeY*Tall))*Width+Left+int(ProbeX*Wide):-1;
        TArray<P> LensPoints;
        auto Shown=[&](EChannel C)
        {
            if (C==Interior||C==SteeringWheel) return Inside;
            if (FUndercarriage::Handles(C)&&Deployment>.959) return false;
            if (C==Parachute) return Deployment>.5;
            if (C==FanGlow) return Deployment>.08;
            if (C==SuitJet) return Deployment>.03;
            if (Vale::Cargo(C)||C==CropMeter) return Fill>.002;
            if ((C==Outside||RiderPart(C)||C==ExternalSteer||C==BikerBars||C==SteeredBulbs)&&Inside) return false;
            return C!=Flame&&!StopPart(C)&&C!=ReverseLamp&&C!=Parachute&&C!=TowLine;
        };
        for (auto& Part:D.Parts) if (Shown(Part->Channel))
        {
            const int Id=Part->Channel;
            const bool Crew=Id>=SidecarCrew&&Id<=SidecarArmR;
            const bool Link=Id>=LinkFL&&Id<=LinkMR;
            const bool Rim=(Id>=RimFL&&Id<=RimRR)||(Id>=CaliperFL&&Id<=CaliperRR);
            const bool Guard=Id==SkiL||Id==SkiR||Id==RearGuard||Id==IceRight||(Id>=SledFront&&Id<=SledFrame);
            const bool BikerPiece=(Id>=BikerStart&&Id<=BikerBars)||Id==SteeredBulbs;
            const bool Swimmer=Id>=KickL&&Id<=FinR;
            const bool Landing=FUndercarriage::Handles(Id);
            if (Crew||Link||Rim||Guard||BikerPiece||Swimmer||Landing||Proa::Moves(Id)||Vale::Machine(Id)||Vale::Cargo(Id)||Id==CropMeter||Id==SpeedBrake||Id==FloatShoe||Id==FloatStrut||Id==Sailcloth||Id==Pedals||(Id>=ThighL&&Id<=BootR))
            {
                FTransform T;
                const double OffsetZ=Stroke*D.Spec.Travel*.5-RideOffset(D.Spec,D.Options.Ride);
                if (Landing) T=D.GearRig.Pose(Id,Part->Origin,1.-Deployment,Turn*29.,Stroke*Tau);
                else if (Proa::Moves(Id)) T=Proa::Pose(Id,Turn*35.,Fill,Turn*41.884,Turn*D.Spec.Steer,Stroke*.4);
                else if (Vale::Machine(Id)) T=Vale::Pose(Id,Deployment,Deployment*Tau*1.247,Turn*D.Spec.Steer);
                else if (Vale::Cargo(Id)||Id==CropMeter) T=Vale::LoadPose(Id,Deployment,Fill);
                else if (Id==FloatShoe) T=FTransform(Z*47.*Ease(1.-Deployment));
                else if (Id==Sailcloth) T=FTransform(FQuat(Z,Turn*.731),Part->Origin*100.,P(1.,.17+.83*Deployment,1.));
                else if (Swimmer) T=DiverPose(Id,Turn*Half,Deployment);
                else if (Id==FloatStrut) T=FTransform(FQuat::Identity,Part->Origin*100.,P(1.,1.,1.-.88*Ease(1.-Deployment)));
                else if (Id==SpeedBrake) T=FTransform(Part->Basis*FQuat(Y,1.14*Ease(Deployment)),Part->Origin*100.);
                else if (BikerPiece)
                {
                    if (Id<BikerTorso) Part->BindLink(D.BikeRig.Rest[Id-BikerStart].End);
                    T=D.BikeRig.Motion[(Id==SteeredBulbs?int(BikerBars):Id)-BikerStart];
                }
                else if (Crew) T=PassengerPose(Id,36.*Turn);
                else if (Link)
                {
                    const int Index=Id-LinkFL;
                    const int Pair=Index<4?Index:Index-(D.Spec.Ability==TEXT("bogie")?2:4);
                    const P Hub=D.LinkedHub(Index);
                    const double Sag=Damage::HubDrop(Mechanical,Damage::Corner(Pair,D.Is(TEXT("sidecar"))),Hub.Z);
                    T=FPart::Stretch(Part->BindLink(Hub),OffsetZ-Sag,
                        Id==LinkFL&&D.Spec.Kind==EKind::Bike&&!D.Is(TEXT("sidecar"))?FMath::DegreesToRadians(Turn*D.Spec.Steer):0.);
                }
                else if (Rim||Guard)
                {
                    const bool Front=Id==RimFL||Id==CaliperFL||Id==CaliperFR||Id==SkiL||Id==SkiR||(Id==RimFR&&!D.Is(TEXT("sidecar")));
                    const ESteerLayout Layout=D.Spec.Layout();
                    const double Angle=FMath::DegreesToRadians(FSpec::AxleSteer(Layout,Turn*D.Spec.Steer,0.f,Front));
                    const FQuat Spin(Z,Front?TandemAngle(D.Is(TEXT("sixwheel"))?D.W:0.,Part->Origin.X,Angle):Angle);
                    const P Hub=Layout==ESteerLayout::Hinge?Spin.RotateVector(Part->Origin):Part->Origin;
                    T=FTransform(Spin,Hub*100.);
                    if (Rim)
                    {
                        const bool Caliper=Id>=CaliperFL;
                        const int Wheel=Id-(Caliper?CaliperFL:RimFL);
                        const int Corner=Damage::Corner(Wheel,D.Is(TEXT("sidecar")));
                        T.SetRotation(T.GetRotation()*AxleAlignment(D.Spec,Wheel));
                        Damage::BentMount(T,Mechanical,Corner,D.Spec.Kind==EKind::Bike,Caliper,SpinAngle);
                        auto* RubberSection=Caliper?nullptr:Part->Mesh.Sections.Find(EMat::Rubber);
                        if (RubberSection&&WheelLoad>0.)
                            Tyre::Encode(*RubberSection,Hub.Z*100.,D.Spec.Ability==TEXT("monowheel")?32.8:0.);
                        if (!Caliper&&Mechanical.Bend(Corner)>0.)
                        {
                            const double Radius=Hub.Z*100.;
                            TArray<P> Changed;
                            for (auto& Pair:Part->Mesh.Sections)
                            {
                                Damage::FTyreSheet Sheet;
                                if (!Sheet.Keep(Pair.Value,Radius)) continue;
                                Sheet.Reshape(Changed,Radius,Mechanical.RadiusScale(Corner),D.Bicycle());
                                for (int I=0;I<Changed.Num();I++) Pair.Value.ProcVertexBuffer[I].Position=Changed[I];
                                Sheet.Reshape(Changed,Radius,1.,false);
                                if (Changed!=Sheet.Original) std::exit(12);
                            }
                        }
                        if (!Caliper) T.SetRotation(T.GetRotation()*FQuat(Y,SpinAngle));
                        if (RubberSection&&WheelLoad>0.)
                        {
                            FWheel Test;
                            Test.Contact=true;
                            Test.Load=WheelLoad;
                            Test.Deflection=Deflection;
                            const auto Data=Tyre::Contact(Test,T.GetRotation(),-Z,1.,Hub.Z*100.);
                            for (auto& Point:RubberSection->ProcVertexBuffer) Point.Position+=TyreOffset(Point,Data);
                        }
                    }
                    T.AddToTranslation(Z*OffsetZ*100.);
                }
                else if (Id==Pedals) T=FTransform(FQuat(Y,SpinAngle),D.PedalCenter*100.);
                else T=CyclePose(Id,D.PedalCenter,D.SeatPivot,SpinAngle,&D.BikeRig);
                Part->Origin=O;
                for (auto& Pair:Part->Mesh.Sections) for (auto& V:Pair.Value.ProcVertexBuffer)
                {
                    V.Position=T.TransformPosition(V.Position);
                    V.Normal=T.TransformVectorNoScale(V.Normal/T.GetScale3D()).GetSafeNormal();
                }
            }
            if (Id==LampPod||Id==LampLens)
            {
                const FQuat Lifting=Period::LampAngle(Deployment);
                for (auto& Pair:Part->Mesh.Sections) for (auto& V:Pair.Value.ProcVertexBuffer)
                {
                    V.Position=Lifting.RotateVector(V.Position);
                    V.Normal=Lifting.RotateVector(V.Normal);
                }
            }
            if (Id==ExternalSteer&&D.BikeRig.WheelRatio>0.)
            {
                const FQuat Steering=D.BikeRig.WheelAngle(Turn*D.Spec.Steer);
                for (auto& Pair:Part->Mesh.Sections) for (auto& V:Pair.Value.ProcVertexBuffer)
                {
                    V.Position=Steering.RotateVector(V.Position);
                    V.Normal=Steering.RotateVector(V.Normal);
                }
            }
            if (Foiling&&Proa::OnCart(Id)&&Id!=ProaSeat)
                Part->Origin+=Proa::Traveler(Turn*35.);
            if (D.Is(TEXT("stretch")))
            {
                const double Distance=Sprint::Stroke(Deployment);
                Part->Origin+=Sprint::Shift(Id,Distance)*.01;
                if (Id==SprintFoil)
                {
                    const FQuat Tilt=Sprint::Wing(Distance);
                    for (auto& Pair:Part->Mesh.Sections) for (auto& V:Pair.Value.ProcVertexBuffer)
                    {
                        V.Position=Tilt.RotateVector(V.Position);
                        V.Normal=Tilt.RotateVector(V.Normal);
                    }
                }
            }
            for (auto& Pair:Part->Mesh.Sections)
            {
                ++Sections;
                for (auto& V:Pair.Value.ProcVertexBuffer)
                {
                    P Position=V.Position+Part->Origin*100.;
                    if (Position.ContainsNaN() || V.Normal.ContainsNaN())
                    {
                        std::printf("non-finite geometry at %ls\n",*D.Spec.Id);
                        std::exit(1);
                    }
                    Box+=Project(Position); ++Verts;
                }
            }
        }
        Scale=.92*FMath::Min(W/Box.GetSize().X,H/Box.GetSize().Y);
        BiasX=I0+W*.5-Box.GetCenter().X*Scale;
        BiasY=J0+H*.5-Box.GetCenter().Y*Scale;
        for (int Pass=0;Pass<=(D.Laminate||Weather?1:0);Pass++)
        for (auto& Part:D.Parts) if (Shown(Part->Channel))
        {
            for (auto& Pair:Part->Mesh.Sections)
            {
                const bool ClearGlass=D.Laminate&&Part->Channel==Outside&&Pair.Key==EMat::Glass;
                const bool Beads=Pair.Key==EMat::Laminate;
                if ((ClearGlass||Beads)!=(Pass==1)) continue;
                auto& S=Pair.Value;
                auto At=[&](FProcMeshVertex& V){
                    if (Part->Channel==CanopyLineL||Part->Channel==CanopyLineR)
                    {
                        const P Lead=CanopyHand(Part->Channel==CanopyLineL?-1.:1.)-Part->Origin;
                        return Project(Part->Origin*100.+Lead*V.Position.X+P(0,V.Position.Y,V.Position.Z));
                    }
                    return Project(V.Position+Part->Origin*100.);
                };
                for (int I=0;I+2<S.ProcIndexBuffer.Num();I+=3)
                {
                    auto& A=S.ProcVertexBuffer[S.ProcIndexBuffer[I]];
                    auto& B=S.ProcVertexBuffer[S.ProcIndexBuffer[I+1]];
                    auto& C=S.ProcVertexBuffer[S.ProcIndexBuffer[I+2]];
                    auto Mat=Pair.Key;
                    auto Tint=A.Color;
                    if (Inside&&Part->Channel==DoorLens)
                    {
                        for (const auto* V:{&A,&B,&C})
                        {
                            if (V->UV0.X<0.||V->UV0.X>1.||V->UV0.Y<0.||V->UV0.Y>1.||
                                (V->Position.Y<0.?V->UV0.X<.429:V->UV0.X>.571)) std::exit(14);
                        }
                        if (A.Position.Y<0.) LensPoints.Add((At(A)+At(B)+At(C))/3.);
                        Mat=EMat::Unlit;
                        Tint=B.UV0.Y>.49?FColor(21,32,44):FColor(89,143,189);
                    }
                    const double Last=Sample>=0?Depth[Sample]:0.;
                    const bool Friction=Part->Channel>=CaliperFL&&Part->Channel<=CaliperRR&&Mat==EMat::Metal;
                    Triangle(At(A),At(B),At(C),A.Normal,B.Normal,C.Normal,Tint,Mat,
                        ClearGlass?D.WindowDensity():Beads?B.Color.A:255,Friction?Disc:0.);
                    if (Sample>=0&&Depth[Sample]>Last)
                    {
                        const P Q=A.Position+Part->Origin*100.-Eye;
                        std::printf("  %ls pixel at %.3f %.3f channel %d material %d tint %d %d %d corner %.2f %.2f %.2f cm\n",
                            *D.Spec.Id,ProbeX,ProbeY,Part->Channel,int(Mat),Tint.R,Tint.G,Tint.B,Q.X,Q.Y,Q.Z);
                    }
                    ++Tris;
                }
            }
        }
        if (Inside)
        {
            auto Clear=[&](double X0,double U,double X1,double V,double Limit)
            {
                int Free=0,Total=0;
                for (int J=FMath::Max(Top,int(U));J<FMath::Min(Top+Tall,int(V));J++)
                    for (int I=FMath::Max(Left,int(X0));I<FMath::Min(Left+Wide,int(X1));I++)
                    {
                        ++Total;
                        if (Depth[J*Width+I]<=Limit) ++Free;
                    }
                return Total?100*Free/Total:0;
            };
            const int Horizon=Clear(Left+Wide*.329,Top+Tall*.397,Left+Wide*.671,Top+Tall*.578,-1.);
            const int Far=Clear(Left+Wide*.384,Top+Tall*.237,Left+Wide*.616,Top+Tall*.611,-1.);
            int LCD=-1;
            if (D.DisplaySize>0.)
            {
                const P Center=D.DisplayCenter+(Foiling?Proa::Traveler(Turn*35.):O);
                const P T=Project(100.*(Center+P(0,-.188,.072)*D.DisplaySize));
                const P B0=Project(100.*(Center+P(0,.188,-.072)*D.DisplaySize));
                LCD=Clear(T.X,T.Y,B0.X,B0.Y,T.Z*1.004);
            }
            int Visible=0;
            for (const auto& Q:LensPoints)
            {
                if (Q.X<Left||Q.X>=Left+Wide||Q.Y<Top||Q.Y>=Top+Tall) continue;
                if (Depth[int(Q.Y)*Width+int(Q.X)]<Q.Z*1.019) ++Visible;
            }
            int Panel=-1;
            if (!D.LoadDisplay().IsZero())
            {
                const P Mid=D.DisplayCenter+D.LoadDisplay();
                int Open=0;
                for (int U=-5;U<=5;U++) for (int V=-2;V<=2;V++)
                {
                    const P Q=Project((Mid+P(0,U*.029,V*.024)*D.LoadScale())*100.);
                    if (Q.X<Left||Q.X>=Left+Wide||Q.Y<Top||Q.Y>=Top+Tall) continue;
                    if (Depth[int(Q.Y)*Width+int(Q.X)]<=Q.Z*1.021) ++Open;
                }
                Panel=100*Open/55;
            }
            int Timer=-1;
            if (!TimerCenter.IsZero())
            {
                int Open=0;
                for (int U=-5;U<=5;U++) for (int V=-2;V<=2;V++)
                {
                    const P Q=Project((TimerCenter+P(-.002,U*.025,V*.03)*D.DisplaySize)*100.);
                    if (Q.X<Left||Q.X>=Left+Wide||Q.Y<Top||Q.Y>=Top+Tall) continue;
                    if (Depth[int(Q.Y)*Width+int(Q.X)]<=Q.Z*1.021) ++Open;
                }
                Timer=100*Open/55;
            }
            std::printf("%-14ls horizon %3d road %3d readout %3d windshield %d door %3d load %3d split %3d driver %d\n",*D.Spec.Id,Horizon,Far,LCD,
                int(D.Windshield.Valid()),LensPoints.IsEmpty()?-1:100*Visible/LensPoints.Num(),Panel,Timer,int(D.BikeRig.WheelRatio>0.));
        }
        else
        {
            auto Has=[&](EChannel Channel){
                for (const auto& Part:D.Parts)
                    if (Part->Channel==Channel&&!Part->Mesh.Sections.IsEmpty()) return true;
                return false;
            };
            std::printf("%-14ls %5d vertices %5d tris %3d sections %c%c%c%c%c%c%c\n",*D.Spec.Id,Verts,Tris,Sections,
                D.HasCabin?'C':'-',D.Laminate?'G':'-',Has(Occupant)||Has(BikerTorso)||Has(TurretCrew)?'P':'-',
                Has(Headlamps)||Has(SteeredBulbs)||Has(HingeBeam)||Has(LampLens)?'H':'-',Has(BrakeLamp)||Has(AxleBrakes)?'B':'-',
                Has(ReverseLamp)?'R':'-',D.Options.Bumper?'F':'-');
        }
    }
    bool Save(const wchar_t* FileName)
    {
        std::FILE* File=nullptr;
        if (_wfopen_s(&File,FileName,L"wb") || !File) return false;
        std::fwrite("BM",1,2,File);
        const int Bytes=Width*Height*4;
        const int Header[]={54+Bytes,0,54,40,Width,-Height,1+32*65536,0,Bytes,0,0,0,0};
        std::fwrite(Header,sizeof(Header),1,File);
        std::fwrite(Image.GetData(),Bytes,1,File);
        std::fclose(File);
        return true;
    }
};
}
int wmain(int Count,wchar_t** Args)
{
    if (Count!=11&&Count!=16&&Count!=18&&(Count<22||Count>48)) return 2;
    using namespace OD;
    std::FILE* File=nullptr;
    if (_wfopen_s(&File,Args[1],L"rb") || !File) return 2;
    std::fseek(File,0,SEEK_END);
    const long Bytes=std::ftell(File);
    std::rewind(File);
    TArray<char> Data;
    Data.SetNumZeroed(Bytes+1);
    const long Got=long(std::fread(Data.GetData(),1,Bytes,File));
    std::fclose(File);
    if (Got!=Bytes) return 2;
    FString Text=UTF8_TO_TCHAR(Data.GetData());
    TArray<TSharedPtr<FJsonValue>> Entries;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Entries)) return 2;
    TArray<FString> Selected;
    FString(Args[3]).ParseIntoArray(Selected,TEXT(","));
    TArray<FSpec> Models;
    for (const auto& J:Entries)
    {
        FSpec V=Fleet::Read(*J->AsObject());
        if (Selected.Contains(V.Id)||Selected.Contains(TEXT("all"))) Models.Add(MoveTemp(V));
    }
    for (int Style=0;Style<3;Style++)
    {
        auto Trailer=TrailerSpec(Style);
        if (Selected.Contains(Trailer.Id)) Models.Add(MoveTemp(Trailer));
    }
    for (const FString& Id:Selected)
    {
        if (!Preview::PilotCheck::IsPose(Id)) continue;
        FSpec Model=Fleet::Read(*Entries[0]->AsObject());
        Model.Id=Id;
        Models.Add(MoveTemp(Model));
    }
    if (Models.IsEmpty()) return 2;
    if (Models.Num()>32)
    {
        if (!Preview::VerifyInstruments()) {std::printf("instrument projection failure\n"); return 10;}
        if (!Preview::VerifyTimer()) {std::printf("lap timer failure\n"); return 21;}
        if (!Preview::VerifyLoadPanel()) {std::printf("wheel telemetry failure\n"); return 15;}
        if (!Preview::VerifyRain()) {std::printf("wiper cycle failure\n"); return 16;}
        if (!Preview::VerifyTyre()) {std::printf("tyre projection failure\n"); return 17;}
        if (!Preview::VerifyService()) {std::printf("pit tyre transfer failure\n"); return 18;}
        if (!Preview::VerifyProa()) {std::printf("outrigger or foil anchor failure\n"); return 19;}
        if (!Preview::VerifyFarmRig()) {std::printf("implement pivot separation\n"); return 11;}
    }
    int N=FMath::Clamp(_wtoi(Args[6]),1,Models.Num());
    int W=FMath::Clamp(_wtoi(Args[7]),64,2400),H=Count>=23&&_wtoi(Args[22])?9*W/16:5*W/8;
    Preview::FSheet Sheet(N*W,((Models.Num()+N-1)/N)*H,_wtof(Args[4])*.017453293,_wtof(Args[5])*.017453293);
    Sheet.Inside=Count>=23&&_wtoi(Args[22])!=0;
    Sheet.Turn=Count>=24?FMath::Clamp(float(_wtof(Args[23])),-1.f,1.f):0.f;
    Sheet.Stroke=Count>=25?FMath::Clamp(_wtof(Args[24]),-1.,1.):0.;
    Sheet.Deployment=Count>=18?_wtof(Args[16]):0.;
    Sheet.Fill=Count>=18?_wtof(Args[17]):0.;
    Sheet.Weather=Count>33?FMath::Clamp(_wtof(Args[33]),0.,2.):0.;
    Sheet.Seconds=Count>34?_wtof(Args[34]):.327;
    Sheet.Fov=Count>35?FMath::Clamp(_wtof(Args[35]),50.,135.):105.;
    Sheet.Focal=.5/std::tan(Sheet.Fov*.00872664625997);
    Sheet.ProbeX=Count>36?_wtof(Args[36]):-1.;
    Sheet.ProbeY=Count>37?_wtof(Args[37]):-1.;
    Sheet.WheelLoad=Count>38?FMath::Clamp(_wtof(Args[38]),0.,6.):0.;
    Sheet.Deflection=Count>39?FMath::Clamp(_wtof(Args[39]),-.119,.119):0.;
    Sheet.SpinAngle=Count>40?FMath::DegreesToRadians(_wtof(Args[40])):0.;
    Sheet.Compound=Count>41?FMath::Clamp(_wtoi(Args[41]),-1,3):-1;
    Sheet.Hop=Count>42?FMath::Clamp(_wtof(Args[42]),0.,1.):0.;
    Sheet.Sprint=Count>43?FMath::Clamp(_wtof(Args[43]),0.,1.):0.;
    Sheet.Manual=Count>44?FMath::Clamp(_wtof(Args[44]),0.,1.):0.;
    if (Count>45&&FMath::Abs(_wtof(Args[45]))<100.) Sheet.Split=FMath::RoundToInt(100.*_wtof(Args[45]));
    if (Count>47) Sheet.Disc=FMath::Clamp(_wtof(Args[47]),20.,1000.);
    for (int I=0;I<Models.Num();I++)
    {
        auto Field=[&](int Index){return Count>Index?_wtoi(Args[Index]):0;};
        if (Count>30) Models[I].CamberFront=Models[I].CamberRear=_wtof(Args[30]);
        if (Count>31) Models[I].ToeFront=Models[I].ToeRear=_wtof(Args[31]);
        Coachwork::FDesign D(Models[I],Models[I].Paint,Field(8),Field(9),Field(10),Field(11),Field(12),Field(13),Field(14),Field(15),
            Field(25),Field(26),Field(27),Field(28),Field(29),Field(32),Field(46));
        if (Preview::PilotCheck::IsPose(D.Spec.Id))
            Preview::PilotCheck::Draw(D,FMath::Abs(Sheet.Turn),Sheet.Stroke);
        else if (D.Kit<0) D.Traffic();
        else D.Build();
        if (Sheet.Disc>300.)
        {
            int Faces=0;
            for (const auto& Part:D.Parts)
            {
                if (Part->Channel<Coachwork::CaliperFL||Part->Channel>Coachwork::CaliperRR) continue;
                const auto* Surface=Part->Mesh.Sections.Find(EMat::Metal);
                if (!Surface||Surface->ProcVertexBuffer.IsEmpty()) return 24;
                const auto Box=Surface->SectionLocalBox;
                const double Radius=Box.GetExtent().X;
                if (Radius<1.||Radius>Part->Origin.Z*91.||FMath::Abs(Box.GetCenter().X)>.06*Radius||
                    FMath::Abs(Box.GetCenter().Z)>.06*Radius||FMath::Abs(Box.GetExtent().Z-Radius)>.06*Radius)
                {
                    std::printf("Misaligned brake disc on %ls\n",*D.Spec.Id);
                    return 25;
                }
                ++Faces;
            }
            if (Faces) std::printf("rotors %ls %d\n",*D.Spec.Id,Faces);
        }
        if (Field(46)>0&&D.Kit>=0&&!Preview::PilotCheck::IsPose(D.Spec.Id))
        {
            int Applied=0;
            for (const auto& Part:D.Parts)
                if (Part->Mesh.Printed)
                {
                    if (D.Options.Number&&Part->Mesh.Printed!=D.Options.Number) return 22;
                    Applied=Part->Mesh.Printed;
                }
            if (Applied||D.Options.Number)
                std::printf("entry %ls %d/%d\n",*D.Spec.Id,Applied,D.Options.Number);
            if ((Applied>0)!=(D.Options.Number>0)) return 23;
        }
        if (!Preview::VerifyWheelPilot(D))
        {
            std::printf("%ls steering wheel pilot failure\n",*D.Spec.Id);
            return 20;
        }
        if (D.Kit>=0&&D.Spec.Pedals()&&!Preview::VerifyPedalRig(D))
        {
            std::printf("%ls bicycle pose failure\n",*D.Spec.Id);
            return 18;
        }
        if (D.GearRig.Enabled)
        {
            for (const auto& Part:D.Parts)
            {
                const int Id=Part->Channel;
                if (Id<Coachwork::GearWheelL||Id>Coachwork::GearWheelFR) continue;
                const auto& Rig=D.GearRig;
                const auto& Leg=Rig.Legs[Id-Coachwork::GearWheelL];
                const auto Offset=Part->Origin-Leg.Pivot;
                if (FMath::Abs(Part->Origin.Z-D.R/Leg.RollRatio)>.0001) return 8;
                for (int Step=0;Step<=48;Step++)
                {
                    const double Extend=Step/48.;
                    const auto Strut=Rig.Pose(Id-4,Leg.Pivot,Extend,24.,Step*1.2);
                    const auto Wheel=Rig.Pose(Id,Part->Origin,Extend,24.,Step*1.2);
                    if (Strut.ContainsNaN()||Wheel.ContainsNaN()||!Wheel.GetScale3D().Equals(FVector::OneVector)||
                        !Wheel.GetTranslation().Equals(Strut.TransformPosition(Offset*100.),.001))
                    {
                        std::printf("gear separation at %ls step %d\n",*D.Spec.Id,Step);
                        return 9;
                    }
                }
            }
        }
        if (Count>=18) Preview::FoldHybrid(D,_wtof(Args[16]),_wtof(Args[17]));
        Sheet.Mechanical.Repair();
        if (Count>=22)
        {
            const FVector Impact(_wtof(Args[19]),_wtof(Args[20]),_wtof(Args[21]));
            Preview::Strike(D,Impact,_wtof(Args[18]));
            Sheet.Mechanical.Impact(D.Spec,Impact,float(_wtof(Args[18])));
        }
        Sheet.Draw(D,I%N*W,I/N*H,W,H);
    }
    return Sheet.Save(Args[2])?0:1;
}
