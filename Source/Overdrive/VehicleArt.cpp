#include "VehicleArt.h"
#include "VehicleDesign.h"
#include "VehicleInstruments.h"
#include "VehicleRain.h"
#include "VehicleWheelDamage.h"
#include "VehicleTyreShape.h"
#include "VehicleServiceRender.h"
#include "VehicleProa.h"
#include "VehicleControlRig.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

namespace OD {
using namespace Coachwork;
namespace {
UMaterialInterface* WheelSurface()
{
    static TWeakObjectPtr<UMaterialInterface> Cached;
    if (!Cached.IsValid())
    {
        Cached=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Tyre.M_Tyre"),nullptr,LOAD_NoWarn);
        if (!Cached.IsValid()) Cached=Material(EMat::Rubber);
    }
    return Cached.Get();
}

// Only a caliper's bare metal uses M_Disc. Fasteners, wheel barrels and
// painted caliper bodies retain their own materials at any temperature.
UMaterialInterface* FrictionSurface(FProcMeshSection& Section)
{
    static TWeakObjectPtr<UMaterialInterface> Cached;
    if (!Cached.IsValid())
    {
        Cached=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Disc.M_Disc"),nullptr,LOAD_NoWarn);
        if (!Cached.IsValid()) Cached=Material(EMat::Metal);
    }
    const double Scale=1./FMath::Max(.1,Section.SectionLocalBox.GetExtent().X);
    for (auto& Point:Section.ProcVertexBuffer)
        Point.UV0=FVector2D(Point.Position.X*Scale,Point.Position.Z*Scale);
    return Cached.Get();
}
}
struct FCockpitReadout
{
    FReadout Panel;
    FControlRig Rig;
    TWeakObjectPtr<UProceduralMeshComponent> Controls[FControlRig::Count];
    TWeakObjectPtr<UProceduralMeshComponent> Screen;
    TWeakObjectPtr<UProceduralMeshComponent> GlassUnit;
    TWeakObjectPtr<UProceduralMeshComponent> DoorLenses;
    float MirrorFov=-1.f;
    float Delay=0.f;
    FWindscreen Windshield;
    TUniquePtr<FRainFilm> Rain;
    TWeakObjectPtr<UProceduralMeshComponent> Wipers;
    float Precipitation=0.f;
    double Service=0.,Lift=0.;
    double Opening=0.;
    bool Retractable=false;
    BoxStop::FWorkshop Workshop;
    int32 Incoming=-1;

    void DoorImage(UMaterialInterface* Image)
    {
        auto* C=DoorLenses.Get();
        if (!C) return;
        UMaterialInterface* Surface=Image?Image:Material(EMat::Glass);
        if (C->GetMaterial(0)!=Surface) C->SetMaterial(0,Surface);
    }

    void Rainfall(const FState& S,float Dt,double SpringOffset)
    {
        if (!Windshield.Valid()) return;
        auto* Unit=Wipers.Get();
        const bool Diving=Rig.Kind==EKind::Amphibian&&S.InWater&&S.Engaged;
        if (Diving||(Precipitation<=.001f&&(!Rain||Rain->Dry())))
        {
            if (Unit&&Unit->IsVisible()) Unit->SetVisibility(false);
            return;
        }
        if (!Unit)
        {
            auto* Root=Screen.Get();
            if (!Root) return;
            Unit=NewObject<UProceduralMeshComponent>(Root->GetOwner());
            Unit->SetMobility(EComponentMobility::Movable);
            Unit->SetupAttachment(Root->GetAttachParent());
            Unit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Unit->SetGenerateOverlapEvents(false);
            Unit->SetCanEverAffectNavigation(false);
            Unit->SetCastShadow(false);
            FMesh Mesh;
            Rain=MakeUnique<FRainFilm>();
            Rain->Build(Mesh,Windshield,Rig.Eye-Z*SpringOffset,Rig.Panel.X,Precipitation);
            Unit->SetProcMeshSection(0,Mesh.Sections.FindChecked(EMat::Rubber));
            Unit->SetMaterial(0,Material(EMat::Rubber));
            Unit->SetProcMeshSection(1,Mesh.Sections.FindChecked(EMat::Laminate));
            Unit->SetMaterial(1,Material(EMat::Laminate));
            Unit->SetRelativeLocation(Z*(100.*SpringOffset));
            Unit->RegisterComponent();
            Wipers=Unit;
        }
        if (!Unit->IsVisible()) Unit->SetVisibility(true);
        if (Dt<=0.f) return;
        const bool DropsChanged=Rain->Step(S,Dt,Precipitation);
        Unit->UpdateMeshSection(0,Rain->Arms,Rain->Normals,{},{},{});
        if (DropsChanged) Unit->UpdateMeshSection(1,Rain->Water,{},{},{},{});
    }
};

bool FVehicleArt::HasCabinMirror() const
{
    return Readout&&(Readout->Rig.MirrorSpace>0.||Readout->DoorLenses.IsValid());
}

void FVehicleArt::Mirror(UMaterialInterface* Feed,float HorizontalFov)
{
    if (!HasCabinMirror()) return;
    auto* Unit=Readout->GlassUnit.Get();
    if (!Cockpit||!IsValid(Feed))
    {
        if (Unit&&Unit->IsVisible()) Unit->SetVisibility(false);
        Readout->DoorImage(nullptr);
        return;
    }
    if (Readout->Rig.MirrorSpace<=0.)
    {
        Readout->DoorImage(Feed);
        return;
    }
    if (!Unit)
    {
        if (Parts.IsEmpty()||!Parts[0].IsValid()) return;
        auto* Root=Parts[0].Get();
        Unit=NewObject<UProceduralMeshComponent>(Root->GetOwner());
        Unit->SetMobility(EComponentMobility::Movable);
        Unit->SetupAttachment(Root->GetAttachParent());
        Unit->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Unit->SetGenerateOverlapEvents(false);
        Unit->SetCanEverAffectNavigation(false);
        Unit->SetCastShadow(false);
        FMesh Lens;
        Readout->Rig.RearView(Lens);
        Unit->SetProcMeshSection(0,Lens.Sections.FindChecked(EMat::Unlit));
        Unit->SetMaterial(0,Feed);
        int32 Index=1;
        for (auto& Pair:Lens.Sections)
        {
            if (Pair.Key==EMat::Unlit) continue;
            Unit->SetProcMeshSection(Index,Pair.Value);
            Unit->SetMaterial(Index++,Material(Pair.Key));
        }
        Unit->SetRelativeTransform(Readout->Rig.RearPose(HorizontalFov));
        Unit->RegisterComponent();
        Readout->GlassUnit=Unit;
        Readout->MirrorFov=HorizontalFov;
    }
    if (Unit->GetMaterial(0)!=Feed) Unit->SetMaterial(0,Feed);
    Readout->DoorImage(Feed);
    if (FMath::Abs(Readout->MirrorFov-HorizontalFov)>.01f)
    {
        Unit->SetRelativeTransform(Readout->Rig.RearPose(HorizontalFov));
        Readout->MirrorFov=HorizontalFov;
    }
    if (!Unit->IsVisible()) Unit->SetVisibility(true);
}

void FVehicleArt::Instruments(const FState& S,float Dt)
{
    if (!Readout) return;
    if (!Readout->Screen.IsValid())
    {
        if (Parts.IsEmpty()||!Parts[0].IsValid()) return;
        auto* Root=Parts[0].Get();
        auto* Screen=NewObject<UProceduralMeshComponent>(Root->GetOwner());
        Screen->SetMobility(EComponentMobility::Movable);
        Screen->SetupAttachment(Root->GetAttachParent());
        Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Screen->SetGenerateOverlapEvents(false);
        Screen->SetCanEverAffectNavigation(false);
        Screen->SetCastShadow(false);
        Readout->Screen=Screen;
        FMesh Display;
        const auto Style=Readout->Rig.Style;
        Readout->Panel.Layout(Display,DisplaySize,Kind,Style==FControlRig::EStyle::Classic,
            Style==FControlRig::EStyle::Air||Style==FControlRig::EStyle::Marine,Style==FControlRig::EStyle::Race);
        auto& Section=Display.Sections.FindChecked(EMat::Unlit);
        Readout->Panel.Display(S,RevLimit);
        for (int I=0;I<Section.ProcVertexBuffer.Num();I++)
        {
            Section.ProcVertexBuffer[I].Color=Readout->Panel.Colors[I];
            Section.ProcVertexBuffer[I].Position=Readout->Panel.Vertices[I];
        }
        Screen->SetProcMeshSection(0,Section);
        Screen->SetMaterial(0,Material(EMat::Unlit));
        Screen->SetRelativeLocation(DisplayCenter*100.);
        Screen->RegisterComponent();
        FMesh Meshes[FControlRig::Count];
        Readout->Rig.Build(Meshes);
        for (int I=0;I<FControlRig::Count;I++)
        {
            auto& Mesh=Meshes[I];
            if (Mesh.Sections.IsEmpty()) continue;
            auto* C=NewObject<UProceduralMeshComponent>(Root->GetOwner());
            C->SetMobility(EComponentMobility::Movable);
            C->SetupAttachment(Root->GetAttachParent());
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetGenerateOverlapEvents(false);
            C->SetCanEverAffectNavigation(false);
            C->SetCastShadow(false);
            int Index=0;
            for (auto& Pair:Mesh.Sections)
            {
                if (Pair.Value.ProcIndexBuffer.IsEmpty()) continue;
                C->SetProcMeshSection(Index,Pair.Value);
                C->SetMaterial(Index++,Material(Pair.Key));
            }
            C->RegisterComponent();
            Readout->Controls[I]=C;
        }
    }
    auto* Screen=Readout->Screen.Get();
    if (!Screen) return;
    if (Kind==EKind::Bike)
        Screen->SetRelativeTransform(FTransform(Lean,(Lean.RotateVector(DisplayCenter)+Z*RideLift)*100.));
    const bool Traveling=Readout->Panel.Sailing&&Readout->Panel.Hydrofoil;
    const P SeatShift=Traveling?Proa::Traveler(S.Lean)*100.:O;
    if (Traveling) Screen->SetRelativeLocation(DisplayCenter*100.+SeatShift);
    const auto Pose=Readout->Rig.Pose(S);
    for (int I=0;I<FControlRig::Count;I++)
    {
        auto* Part=Readout->Controls[I].Get();
        if (!Part) continue;
        FTransform T=Pose.Transform[I];
        if (Traveling) T.AddToTranslation(SeatShift);
        if (Kind==EKind::Bike)
        {
            T.SetTranslation(Lean.RotateVector(T.GetTranslation())+Z*(100.*RideLift));
            T.SetRotation(Lean*T.GetRotation());
        }
        Part->SetRelativeTransform(T);
    }
    Readout->Rainfall(S,Dt,SpringOffset);
    Readout->Delay-=Dt;
    if (Readout->Delay>0.f) return;
    Readout->Delay=1.f/36.f;
    FReadout& Panel=Readout->Panel;
    if (Panel.Display(S,RevLimit))
        Screen->UpdateMeshSection(0,Panel.Vertices,{},{},Panel.Colors,{});
}

void FVehicleArt::Build(AActor* Owner,const FSpec& Spec,FColor Color,int32 Kit,int32 Livery,int32 Rims,
    int32 Finish,int32 Tint,int32 Lights,int32 Glow,int32 Addons,
    int32 Tyres,int32 Brakes,int32 Ride,int32 Exhaust,int32 Wing,int32 Bumper,int32 Number)
{
    Assemble(Owner,Spec,Color,Kit,Livery,Rims,false,Finish,Tint,Lights,Glow,Addons,Tyres,Brakes,Ride,Exhaust,Wing,Bumper,Number);
}
void FVehicleArt::BuildTraffic(AActor* Owner,const FSpec& Spec,FColor Color)
{
    Assemble(Owner,Spec,Color,0,0,0,true);
}
void FVehicleArt::Assemble(AActor* Owner,const FSpec& Spec,FColor Color,int32 Kit,int32 Livery,int32 Rims,bool Traffic,
    int32 Finish,int32 Tint,int32 Lights,int32 Glow,int32 Addons,
    int32 Tyres,int32 Brakes,int32 Ride,int32 Exhaust,int32 Wing,int32 Bumper,int32 Number)
{
    Clear();
    if (!IsValid(Owner)||!Owner->GetRootComponent()) return;
    Kind=Spec.Kind;
    SteeringLayout=Spec.Layout();
    DamageSize=P(Spec.Length*.5,Spec.Width*.5,Spec.Height);
    CanDent=!Traffic&&Kind!=EKind::Glider&&Spec.Body!=TEXT("semitrailer");
    Pneumatic=Kind!=EKind::Bike&&Spec.HasTyres();
    HasWings=Spec.Ability==TEXT("wings");
    IsTrident=Spec.Ability==TEXT("trident");
    IsHydrocar=Spec.Ability==TEXT("hydrocar");
    IsSidecar=Spec.Ability==TEXT("sidecar");
    SplitOffset=Spec.Ability==TEXT("monowheel")?.328:0.;
    PedalDrivenFoil=Spec.Body==TEXT("foilbike");
    FDesign Design(Spec,Color,Kit,Livery,Rims,Finish,Tint,Lights,Glow,Addons,Tyres,Brakes,Ride,Exhaust,Wing,Bumper,Number);
    PedalCycle=Spec.Pedals();
    AppliedPaint=Color;
    Design.Appearance=DriverLook();
    SpringOffset=RideOffset(Spec,Ride);
    FrontPairCenter=Spec.Ability==TEXT("tandem")?Design.W:0.;
    RearPairCenter=Spec.Ability==TEXT("bogie")?-Design.W:0.;
    TrackRadius=Design.R+(Spec.Ability==TEXT("sled")||Spec.Ability==TEXT("snowbike")?0.:.071);
    WheelFactor[0]=FrontPairCenter>0.?1.:1./Design.WheelScale(true);
    WheelFactor[1]=Spec.Ability==TEXT("combine")?1.:1./Design.WheelScale(false);
    if (Traffic) Design.Traffic();
    else Design.Build();
    Design.Eye+=Z*SpringOffset;
    Design.DisplayCenter+=Z*SpringOffset;
    if (Design.BikeRig.Scale>0.) RiderMotion=MakeShared<FBikeRig>(Design.BikeRig);
    if (Design.GearRig.Enabled) LandingMotion=MakeShared<FUndercarriage>(Design.GearRig);
    EyeOffset=Design.Eye;
    PedalCenter=Design.PedalCenter;
    SeatPivot=Design.SeatPivot;
    DisplayCenter=Design.DisplayCenter;
    DisplaySize=Design.DisplaySize;
    if (DisplaySize>0.&&!Traffic)
    {
        Readout=MakeShared<FCockpitReadout>();
        Readout->Panel.Configure(Spec);
        Readout->Retractable=Design.Is(TEXT("rotarygt"));
        Readout->Rig.Set(Design);
        Readout->Panel.LoadPanel.Set(Design.LoadDisplay(),Spec,Design.LoadScale());
        Readout->Windshield=Design.Windshield;
    }
    RevLimit=Spec.Redline;
    for (auto& Part:Design.Parts)
    {
        if (Part->Mesh.Sections.IsEmpty()) continue;
        const auto Id=Part->Channel;
        FTransform Bind=Id>=LinkFL&&Id<=LinkMR?
            Part->BindLink(Design.LinkedHub(Id-LinkFL)):Id>=BikerStart&&Id<BikerTorso?
            Part->BindLink(Design.BikeRig.Rest[Id-BikerStart].End):FTransform(Part->Basis,Part->Origin*100.);
        if (Id>=RimFL&&Id<=RimRR) Bind.SetRotation(AxleAlignment(Spec,Id-RimFL));
        if (Id>=CaliperFL&&Id<=CaliperRR) Bind.SetRotation(AxleAlignment(Spec,Id-CaliperFL));
        auto* C=NewObject<UProceduralMeshComponent>(Owner);
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(Owner->GetRootComponent());
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        C->SetCastShadow(Id!=Interior&&Id!=DoorLens&&Id!=Flame&&!StopPart(Id)&&Id!=ReverseLamp&&Id!=Magnetic&&Id!=SuitJet);
        if (Id==DoorLens&&Readout) Readout->DoorLenses=C;
        int32 Index=0;
        for (auto& Pair:Part->Mesh.Sections)
        {
            if (Pair.Value.ProcIndexBuffer.IsEmpty()) continue;
            const bool Glazed=Design.Laminate&&Id==Outside&&Pair.Key==EMat::Glass;
            if (Glazed)
            {
                for (auto& Point:Pair.Value.ProcVertexBuffer)
                    Point.Color.A=Design.WindowDensity();
            }
            const bool Flexible=CanDent&&Readout&&Id>=RimFL&&Id<=RimRR&&Pair.Key==EMat::Rubber;
            if (Flexible) Tyre::Encode(Pair.Value,Bind.GetTranslation().Z,100.*SplitOffset);
            const bool Friction=Id>=CaliperFL&&Id<=CaliperRR&&Pair.Key==EMat::Metal;
            auto* FinishMaterial=Friction?FrictionSurface(Pair.Value):Flexible?WheelSurface():Material(Glazed?EMat::Laminate:Pair.Key);
            C->SetProcMeshSection(Index,Pair.Value);
            C->SetMaterial(Index++,FinishMaterial);
        }
        C->SetRelativeTransform(Bind);
        if (Id>=SidecarCrew&&Id<=SidecarArmR) C->SetRelativeTransform(PassengerPose(Id,0.));
        if (Id>=LiftArms&&Id<=LiftRamR) C->SetRelativeTransform(LoaderPose(Id,0.));
        if (Id>=MiniArms&&Id<=SprayR) C->SetRelativeTransform(FarmPose(Id,Part->Origin,0.));
        if (Vale::Machine(Id)) C->SetRelativeTransform(Vale::Pose(Id,0.,0.,0.));
        if (Vale::Cargo(Id)||Id==CropMeter)
        {
            if (Id!=CropMeter) CargoPart=Parts.Num();
            C->SetRelativeTransform(Vale::LoadPose(Id,0.,0.));
        }
        if (Id>=FanWheelL&&Id<=GyroBlade) C->SetRelativeTransform(RaceFlightPose(Id,Part->Origin,0.,0.,0.));
        if (Proa::Moves(Id)) C->SetRelativeTransform(Proa::Pose(Id,0.,0.,0.,0.));
        if (Id>=SuitJet&&Id<=CarFoilFloatR) C->SetRelativeTransform(CrossingPose(Id,Part->Origin,0.,0.,0.,0.));
        if (Id>=AeroInnerL&&Id<=AeroProp) C->SetRelativeTransform(AeroPose(Id,0.,0.));
        if (Id==FloatShoe) C->SetRelativeLocation(Z*47.);
        if (Id==FloatStrut) C->SetRelativeScale3D(P(1.,1.,.12));
        if (Id>=DiveL&&Id<=BagR) C->SetRelativeTransform(DivePose(Id,Part->Origin,0.));
        if (Id>=PackL&&Id<=PlumeR) C->SetRelativeTransform(PackPose(Id,Part->Origin,0.,0.,0.));
        if (Id==CanopyBrakeL||Id==CanopyBrakeR) BrakePivot[Id-CanopyBrakeL]=Part->Origin;
        if (Id==CanopyArmL||Id==CanopyArmR) ArmPivot[Id-CanopyArmL]=Part->Origin;
        if (Id>=TriWingL&&Id<=TriFloatR) C->SetRelativeTransform(TridentPose(Id,Part->Origin,0.,0.));
        if (SpringOffset!=0.&&!(Id>=RimFL&&Id<=RimRR)&&!(Id>=CaliperFL&&Id<=CaliperRR)&&!RearUnsprung(Id))
            C->SetRelativeLocation(C->GetRelativeLocation()+Z*(SpringOffset*100.));
        C->SetVisibility(!Vale::Cargo(Id)&&Id!=CropMeter&&Id!=Interior&&Id!=SteeringWheel&&Id!=Flame&&!StopPart(Id)&&Id!=ReverseLamp&&Id!=Parachute&&Id!=Magnetic&&Id!=WingL&&Id!=WingR&&Id!=TowLine&&Id!=FanGlow&&Id!=SuitJet);
        C->RegisterComponent();
        Parts.Add(C); Binds.Add(Bind); Channels.Add(Part->Channel);
    }
}

void FVehicleArt::Impact(const FVector& LocalPointMeters,float DamageDelta)
{
    if (Parts.IsEmpty()||DamageDelta<=0||!FMath::IsFinite(DamageDelta)||LocalPointMeters.ContainsNaN()) return;
    if (PendingImpacts.Num()<8) PendingImpacts.Emplace(LocalPointMeters,FMath::Min(DamageDelta,1.f));
}

void FVehicleArt::Lighting(bool Lamps,bool Brake,bool Reverse)
{
    SwitchTime=.22f;
    SetSignals((Lamps?1:0)|(Brake?2:0)|(Reverse?4:0));
}

void FVehicleArt::Weather(int32 Mode)
{
    Rainfall(.5f*Mode);
}

void FVehicleArt::Rainfall(float Intensity01)
{
    if (Readout) Readout->Precipitation=FMath::IsFinite(Intensity01)?FMath::Clamp(Intensity01,0.f,1.f):0.f;
}

double FVehicleArt::Endurance(bool Active,float Service,int32 Incoming)
{
    if (!Readout) return 0.;
    Readout->Panel.Endurance=Active;
    Readout->Service=Active&&FMath::IsFinite(Service)?Sat(Service):0.;
    Readout->Incoming=Incoming;
    Readout->Lift=BoxStop::Elevation(Readout->Service);
    EyeOffset=Readout->Rig.Eye+Z*Readout->Lift;
    return Readout->Lift;
}

void FVehicleArt::Split(float DeltaSeconds,bool Valid)
{
    if (!Readout) return;
    Readout->Panel.SplitDelta=Valid&&FMath::IsFinite(DeltaSeconds)?
        FMath::RoundToInt(FMath::Clamp(DeltaSeconds,-99.99f,99.99f)*100.f):MAX_int32;
}

void FVehicleArt::Payload(float UnitFraction)
{
    if (!Parts.IsValidIndex(CargoPart)) return;
    CargoLevel=FMath::IsFinite(UnitFraction)?FMath::Clamp(UnitFraction,0.f,1.f):0.f;
    auto Apply=[&](int32 Index)
    {
        auto* Load=Parts[Index].Get();
        if (!Load) return;
        const bool Active=CargoLevel>.002f;
        if (Active)
        {
            FTransform T=Vale::LoadPose(Channels[Index],CargoTilt,CargoLevel);
            T.AddToTranslation(Z*(100.*SpringOffset));
            Load->SetRelativeTransform(T);
        }
        if (Active!=Load->IsVisible()) Load->SetVisibility(Active);
    };
    Apply(CargoPart);
    if (Channels[CargoPart]==CropFill)
    {
        const int32 Meter=Channels.IndexOfByKey(int32(CropMeter));
        if (Meter!=INDEX_NONE) Apply(Meter);
    }
}

void FVehicleArt::SetSignals(int32 Mask)
{
    if (LampMask==Mask) return;
    const int32 Changed=LampMask^Mask;
    LampMask=Mask;
    for (int I=0;I<Channels.Num();I++)
    {
        const int Id=Channels[I];
        if (!BeamPart(Id)&&!StopPart(Id)&&Id!=ReverseLamp) continue;
        auto* C=Parts[I].Get();
        if (!C) continue;
        if (BeamPart(Id)&&(Changed&1))
            C->SetMaterial(0,Material((Mask&1)?EMat::Lamp:EMat::Glass));
        if (StopPart(Id)&&(Changed&2)) C->SetVisibility((Mask&2)!=0);
        if (Id==ReverseLamp&&(Changed&4)) C->SetVisibility((Mask&4)!=0);
    }
}

void FVehicleArt::Update(const FState& S,float Dt)
{
    if (CargoPart!=INDEX_NONE&&CargoTilt!=S.Deployed)
    {
        CargoTilt=S.Deployed;
        if (CargoLevel>.002f&&Channels[CargoPart]!=CropFill) Payload(CargoLevel);
    }
    if (SwitchTime>0.f) SwitchTime-=Dt;
    if (SwitchTime<=0.f)
        SetSignals((LampMask&1)|((S.Accel<-1.9f&&S.Speed>1.f)?2:0)|(S.Gear<0?4:0));
    if (CanDent) UpdateWear(S,Dt);
    if (Readout&&Readout->Retractable)
        Readout->Opening=Sat(Readout->Opening+Dt*((LampMask&1)?3.74:-4.08));
    const double Raised=Readout?Readout->Lift/.12:0.;
    const bool Sliding=Readout&&Readout->Panel.Telescopic;
    const double AxleSlide=Sliding?Sprint::Stroke(S.Deployed,Readout->Service):0.;
    if (Sliding) Readout->Panel.Slide=AxleSlide;
    const bool Traveling=Readout&&Readout->Panel.Sailing&&Readout->Panel.Hydrofoil;
    if (Traveling) EyeOffset=Readout->Rig.Eye+Proa::Traveler(S.Lean);
    if (Readout&&(Readout->Service>0.||!Readout->Workshop.Spare.IsEmpty()))
    {
        const int32 Incoming=Readout->Incoming>=0&&Readout->Incoming<4?Readout->Incoming:int32(S.Tyres.Compound);
        Readout->Workshop.Prepare(Parts,Binds,Channels,Readout->Service,Incoming);
    }
    const bool Bike=Kind==EKind::Bike&&!IsSidecar;
    Lean=Bike?FRotator(0,0,S.Lean).Quaternion():FQuat::Identity;
    const P RoadDown=Lean.UnrotateVector(S.Rot.UnrotateVector(-S.Support));
    RideLift=SplitOffset*FMath::Abs(Lean.GetAxisY().Z);
    float Rate=Kind==EKind::Heli?37.f*FMath::Max(.08f,S.Rotor):Kind==EKind::Plane?9.f+S.Rotor*88.f:16.f+S.Rpm*.057f;
    if (IsTrident) Rate=1.5f+52.f*S.Rotor;
    else if (HasWings) Rate=S.Deployed*(17.f+S.Rpm*.008f);
    else if (PedalDrivenFoil)
    {
        const float DriveSpeed=FMath::Clamp(S.Speed*1.18f,0.f,12.2f);
        CrankPhase=FMath::Fmod(CrankPhase+DriveSpeed*Dt,Tau);
        Rate=DriveSpeed*4.87f;
    }
    else if (Kind==EKind::Boat) Rate=S.Rotor<.001f?8.f+S.Rpm*.029f:1.5f+52.f*S.Rotor;
    else if (Kind==EKind::Jet) Rate=4.f+29.f*S.Rotor;
    else if (Kind==EKind::Sub&&S.Rotor>.001f) Rate=8.f+71.f*S.Rotor;
    else if (Kind==EKind::Hover) Rate=5.f+S.Rotor*21.f+FMath::Clamp(S.Speed*.54f,0.f,39.f);
    Rotor=FMath::Fmod(Rotor+Dt*Rate,static_cast<float>(Tau));
    Flash=FMath::Fmod(Flash+Dt,1.f);
    DrumAngle=FMath::Fmod(DrumAngle+Dt*1.157f,static_cast<float>(Tau));
    // A freewheel isolates the crank from rear-wheel rotation when coasting.
    // Cadence is normalized by the individual bicycle's redline in the drivetrain.
    if (PedalCycle&&HasDriver&&S.Speed>.068&&S.Gear>=0)
        CrankPhase=FMath::Fmod(CrankPhase+Sat(S.Rpm/FMath::Max(1.,RevLimit))*(154.*Tau/60.)*Dt,Tau);
    const double CycleAngle=PedalDrivenFoil||PedalCycle?CrankPhase:S.Wheels[2].Spin*.37;
    if (RiderMotion&&HasDriver&&(!Cockpit||PedalCycle))
    {
        RiderMotion->Step(S,Dt,CycleAngle,Traveling?Proa::Traveler(S.Lean):O);
        if (PedalCycle&&Readout)
        {
            const P Shift=RiderMotion->HeadMotion()*P(.154,.117,.236);
            EyeOffset=Readout->Rig.Eye+Z*Readout->Lift+Shift.GetClampedToMaxSize(.039);
        }
    }
    if (Cockpit&&DisplaySize>0.) Instruments(S,Dt);
    const FVector Angular=S.Rot.UnrotateVector(S.Omega);
    const FQuat Handwheel=RiderMotion&&RiderMotion->WheelRatio>0.?
        RiderMotion->WheelAngle(S.Steer):FQuat(X,-FMath::DegreesToRadians(S.Steer*3.2f));
    auto Axle=[&](int Index)->const FWheel&
    {
        if (Index<4) return S.Wheels[Index];
        const int Side=Index-4;
        const auto& Extra=S.Tandem[Side];
        // A replicated snapshot may only contain the four primary contacts.
        const int Main=RearPairCenter<0.?Side+2:Side;
        if (!Extra.Contact&&Extra.Travel==0.f&&Extra.Spin==0.f&&S.Wheels[Main].Contact)
            return S.Wheels[Main];
        return Extra;
    };
    for (int32 I=0; I<Parts.Num(); ++I)
    {
        UProceduralMeshComponent* C=Parts[I].Get();
        if (!C) continue;
        int32 Id=Channels[I];
        FTransform T=Binds[I];
        if (Sliding) T.AddToTranslation(Sprint::Shift(Id,AxleSlide));
        const bool Caliper=Id>=CaliperFL&&Id<=CaliperRR;
        if ((Id>=RimFL && Id<=RimRR)||Caliper)
        {
            const int32 Wheel=Id-(Caliper?CaliperFL:RimFL);
            const bool Inner=Wheel<2&&FrontPairCenter>0.&&T.GetTranslation().X<FrontPairCenter*100.;
            const bool Bogie=Wheel>=2&&RearPairCenter<0.&&T.GetTranslation().X<RearPairCenter*100.;
            const FWheel& Tire=Axle(Inner?Wheel+4:Bogie?Wheel+2:Wheel);
            const double Spin=Tire.Spin*WheelFactor[Wheel/2];
            if (CanDent&&S.Damage>.0001f)
                Damage::BentMount(T,S,Damage::Corner(Wheel,IsSidecar),Kind==EKind::Bike,Caliper,Spin,Pneumatic);
            T.AddToTranslation(Z*(100.*BoxStop::Travel(Tire.Travel,Raised)));
            const double Angle=IsSidecar&&Wheel==1?0.:
                FMath::DegreesToRadians(FSpec::AxleSteer(SteeringLayout,S.Steer,S.Speed,Wheel<2));
            const double Turn=Wheel<2?TandemAngle(FrontPairCenter,T.GetTranslation().X*.01,Angle):Angle;
            if (SteeringLayout==ESteerLayout::Hinge)
                T.SetTranslation(FQuat(Z,Turn).RotateVector(T.GetTranslation()));
            T.SetRotation(FQuat(Z,Turn)*T.GetRotation()*FQuat(Y,Caliper?0.:Spin));
            if (Caliper)
            {
                // Avoid streaming cold-disc temperature changes to the render thread.
                const float Celsius=S.Disc[Damage::Corner(Wheel,IsSidecar)];
                C->SetCustomPrimitiveDataFloat(8,Celsius>300.f?FMath::RoundToFloat(Celsius):0.f);
            }
            if (!Caliper&&CanDent&&Readout)
            {
                const auto& Gauge=Readout->Panel.LoadPanel;
                const auto& Hub=Binds[I].GetTranslation();
                const double Share=Gauge.SecondAxle==Wheel/2?.5:FMath::Abs(Hub.Y)<.1?2.:1.;
                const double StaticLoad=SplitOffset>0.?2.*(Gauge.Rest[0]+Gauge.Rest[1]):Share*Gauge.Rest[Wheel/2];
                C->SetCustomPrimitiveDataVector4f(0,Raised>.19?FVector4f(0,0,0,0):
                    Tyre::Contact(Tire,T.GetRotation(),RoadDown,StaticLoad,Hub.Z));
                const bool NewSet=Readout->Service>=.912&&Readout->Service<1.;
                C->SetCustomPrimitiveDataVector4f(4,Readout->Panel.Endurance?
                    Tyre::Markings(NewSet?Readout->Workshop.Fresh:S.Tyres,Damage::Corner(Wheel,IsSidecar)):FVector4f(0,0,0,0));
                Readout->Workshop.Exchange(I,T,Readout->Service,Readout->Lift,Hub.Z*.01,Spin);
            }
            if (Kind==EKind::Amphibian || HasWings)
            {
                const double Tuck=IsTrident?Sat(1.-S.GearDown):HasWings?S.Deployed:S.Transition;
                T.AddToTranslation(Z*((IsTrident?26.:IsHydrocar?25.:16.)*Tuck));
                if (IsTrident||IsHydrocar) T.AddToTranslation(Y*(Wheel%2?-1.:1.)*(IsHydrocar?32.:12.)*Tuck);
                T.SetScale3D(P(1.-(IsTrident?.413:IsHydrocar?.491:.31)*Tuck));
            }
        }
        else if (((Id>=BikerStart&&Id<=BikerBars)||Id==SteeredBulbs)&&RiderMotion)
        {
            if (Cockpit||!HasDriver)
            {
                if (Id!=BikerBars&&Id!=SteeredBulbs) continue;
            }
            else T=RiderMotion->Motion[(Id==SteeredBulbs?int(BikerBars):Id)-BikerStart];
        }
        else if (FUndercarriage::Handles(Id)&&LandingMotion)
        {
            const bool Visible=S.GearDown>.041f;
            if (C->IsVisible()!=Visible) C->SetVisibility(Visible);
            if (!Visible) continue;
            const int Wheel=FUndercarriage::WheelIndex(Id);
            T=LandingMotion->Pose(Id,T.GetTranslation()*.01,S.GearDown,S.Steer,S.Wheels[Wheel].Spin);
        }
        else if (Proa::Moves(Id))
            T=Proa::Pose(Id,S.Lean,S.Transition,S.Trim,S.Steer,S.Rot.GetAxisY().Z);
        else if (Traveling&&Proa::OnCart(Id))
        {
            T.AddToTranslation(Proa::Traveler(S.Lean)*100.);
            if (Id==ExternalSteer) T.SetRotation(Handwheel);
        }
        else if (Id>=LiftArms&&Id<=LiftRamR) T=LoaderPose(Id,S.Deployed);
        else if (Id>=MiniArms&&Id<=SprayR) T=FarmPose(Id,Binds[I].GetTranslation()*.01,S.Deployed);
        else if (Vale::Machine(Id))
        {
            if (Id==CropHeader) HarvestPhase=FMath::Fmod(HarvestPhase+Dt*4.811*Sat(S.Rotor),Tau);
            T=Vale::Pose(Id,S.Deployed,HarvestPhase,S.Steer);
        }
        else if (SteeringLayout==ESteerLayout::Hinge&&(Id==BrakeLamp||Id==ReverseLamp))
            T.SetRotation(FQuat(Z,-FMath::DegreesToRadians(S.Steer)));
        else if (Id>=SuitJet&&Id<=CarFoilFloatR)
        {
            if (Id==SuitJet) C->SetVisibility(S.Boosting||S.Rotor>.03f);
            T=CrossingPose(Id,T.GetTranslation()*.01,S.Boosting?1.29:S.Rotor,S.Transition,S.Trim,Rotor);
        }
        else if (Id>=FanWheelL&&Id<=GyroBlade)
        {
            if (Id==FanWheelL||Id==GyroBlade)
                SuctionPhase=FMath::Fmod(SuctionPhase+Dt*S.Rotor*(Id==GyroBlade?26.:46.),Tau);
            if (Id==FanGlow) C->SetVisibility(S.Rotor>.081f);
            T=RaceFlightPose(Id,T.GetTranslation()*.01,S.Deployed,S.Rotor,SuctionPhase);
        }
        else if (Id>=AeroInnerL&&Id<=AeroProp) T=AeroPose(Id,S.Deployed,Rotor);
        else if (Id>=TreadTopL&&Id<=TreadBaseR)
        {
            const double Distance=S.Wheels[(Id-TreadTopL)%2].Spin*TrackRadius;
            const double Pitch=Tau*TrackRadius/18.;
            const double Offset=Distance-Pitch*FMath::RoundToDouble(Distance/Pitch);
            T.AddToTranslation(X*((Id<=TreadTopR?100.:-100.)*Offset));
        }
        else if (Id>=SidecarCrew&&Id<=SidecarArmR)
            T=PassengerPose(Id,S.Lean);
        else if (Id>=LinkFL&&Id<=LinkMR)
        {
            const int Index=Id-LinkFL;
            const int Pair=Index<4?Index:Index-(RearPairCenter<0.?2:4);
            const double HubHeight=T.GetTranslation().Z*.01+T.TransformVector(X).Z;
            const double Sag=Damage::HubDrop(S,Damage::Corner(Pair,IsSidecar),HubHeight,Pneumatic);
            T=FPart::Stretch(T,BoxStop::Travel(Axle(Index).Travel,Raised)-SpringOffset-Sag,Bike&&Id==LinkFL?FMath::DegreesToRadians(S.Steer):0.);
        }
        else if (RearUnsprung(Id)) T.AddToTranslation(Z*(100.*S.Wheels[2].Travel));
        else if (Id==IceRight) T.AddToTranslation(Z*(100.*S.Wheels[3].Travel));
        else if (Id>=DiveL&&Id<=BagR) T=DivePose(Id,T.GetTranslation()*.01,S.Transition);
        else if (Id>=PackL&&Id<=PlumeR) T=PackPose(Id,T.GetTranslation()*.01,S.Trim,S.Rotor,Rotor);
        else if (Id>=KickL&&Id<=FinR) T=DiverPose(Id,S.Trim,S.Rotor);
        else if (Id==SkiL||Id==SkiR)
        {
            T.AddToTranslation(Z*(100.*S.Wheels[Id==SkiL?0:1].Travel));
            T.SetRotation(FQuat(Z,FMath::DegreesToRadians(S.Steer)));
        }
        else if (Id>=SledFront&&Id<=SledFrame)
        {
            const double Distance=S.Wheels[2].Spin*TrackRadius;
            T.AddToTranslation(Z*(100.*S.Wheels[2].Travel));
            if (Id==SledFront||Id==SledRear) T.SetRotation(FQuat(Y,Distance/SledRadius));
            else if (Id!=SledFrame)
            {
                const double Offset=Distance-SledPitch*FMath::RoundToDouble(Distance/SledPitch);
                T.AddToTranslation(X*((Id==SledTop?100.:-100.)*Offset));
            }
        }
        else if (Id>=ArmFL && Id<=ShockRR)
        {
            const bool Piston=Id>=ShockFL;
            const int Wheel=Id-(Piston?ShockFL:ArmFL);
            const double Travel=BoxStop::Travel(S.Wheels[Wheel].Travel,Raised)-SpringOffset-Damage::HubDrop(S,Wheel,TrackRadius-.071,Pneumatic);
            const P Link=TruckLink(DamageSize.Y);
            if (Piston) T.SetScale3D(P(1.,1.,FMath::Clamp(1.-Travel/Link.Z,.11,1.94)));
            else
            {
                const double Bend=(Wheel%2?1.:-1.)*Travel/Link.Y;
                T.SetRotation(FQuat(X,FMath::Atan(Bend)));
                T.SetScale3D(P(1.,FMath::Sqrt(1.+Bend*Bend),1.));
            }
        }
        else if (Id>=TriWingL && Id<=TriFloatR)
        {
            T=TridentPose(Id,T.GetTranslation()*.01,S.Deployed,S.Transition,Rotor,S.Speed);
        }
        else if (Id==TowDrum||Id==TowHead||Id==TowLine)
        {
            const double Open=Sat(S.Deployed);
            const P End=S.Rot.UnrotateVector(S.Anchor-S.Pos)-Z*SpringOffset;
            const P Mount=T.GetTranslation().X<0.?TowRear():TowMount();
            const P Delta=(End-Mount)*Open;
            const double Length=Delta.Size();
            const double Tension=Sat(S.Trim);
            const bool Active=Open>.004&&Length>.087&&Length<2000.;
            if (Id==TowDrum) T.SetRotation(FQuat(Y,Active?Length/.146:0.));
            else if (Id==TowHead)
            {
                if (Active)
                {
                    T.AddToTranslation(Delta*100.);
                    T.SetRotation(Delta.ToOrientationQuat());
                }
                T.SetScale3D(P(Active?1.:.791));
            }
            else
            {
                C->SetVisibility(Active);
                if (!Active) continue;
                const P Down=S.Rot.UnrotateVector(-Z);
                const double Droop=FMath::Min(Length*.042,1.47)*FMath::Square(1.-Tension);
                constexpr int Count=(TowSteps+1)*(TowSides+1);
                LinePoints.SetNumUninitialized(Count);
                LineNormals.SetNumUninitialized(Count);
                LineTones.SetNumUninitialized(Count);
                const FColor Warm=FLinearColor(1.f,.71f-.653f*float(Tension),.033f).ToFColor(false);
                P Orthogonal,Second;
                Delta.GetSafeNormal().FindBestAxisVectors(Orthogonal,Second);
                for (int I0=0;I0<=TowSteps;I0++)
                {
                    const double U=double(I0)/TowSteps;
                    const P Center=Delta*U+Down*(4.*U*(1.-U)*Droop);
                    const P Axis=(Delta+Down*(4.*(1.-2.*U)*Droop)).GetSafeNormal();
                    const P Radius=(Second^Axis).GetSafeNormal();
                    for (int J=0;J<=TowSides;J++)
                    {
                        const double Angle=Tau*J/TowSides;
                        const P Direction=Radius*FMath::Cos(Angle)+Second*FMath::Sin(Angle);
                        const int Index=I0*(TowSides+1)+J;
                        LinePoints[Index]=(Center+Direction*(.013+Length*.000092))*100.;
                        LineNormals[Index]=Direction;
                        LineTones[Index]=(J==1||J==4)?Charcoal.Color:Warm;
                    }
                }
                C->UpdateMeshSection(0,LinePoints,LineNormals,{},LineTones,{});
            }
        }
        else if (Id>=ThighL && Id<=BootR)
        {
            T=CyclePose(Id,PedalCenter,SeatPivot,CycleAngle,RiderMotion.Get());
        }
        else if (Id>=CanopyMain && Id<=CanopyLineR)
        {
            const int SideI=(Id==CanopyBrakeR||Id==CanopyArmR||Id==CanopyLineR)?1:0;
            const double Sign=SideI?1.:-1.;
            const double Open=S.Grounded?Sat(S.Deployed):1.;
            const double Pull=FMath::Clamp(S.Trim+.91*S.Lean*Sign,-.217,1.);
            const FQuat Flap(P(-.061*Sign,1.,-.392*Sign).GetSafeNormal(),-.526*Pull);
            const FQuat Arm(Y,1.397*Pull);
            const P Pivot=BrakePivot[SideI];
            const P Shoulder=ArmPivot[SideI];
            auto Fold=[&](P Q){return Z*1.38+(Q-Z*1.38)*Lerp(.33,1.,Open);};
            if (Id==CanopyArmL||Id==CanopyArmR)
            {
                C->SetVisibility(HasDriver&&!Cockpit);
                T.SetRotation(Arm);
            }
            else if (Id==CanopyLineL||Id==CanopyLineR)
            {
                const P Upper=Fold(Pivot+Flap.RotateVector(T.GetTranslation()*.01-Pivot));
                const P Palm=Shoulder+Arm.RotateVector(CanopyHand(Sign)-Shoulder);
                const P Lead=Upper-Palm;
                C->SetVisibility(Open>.029);
                T=FTransform(Lead.ToOrientationQuat(),Palm*100.,P(Lead.Size(),1.,1.));
            }
            else
            {
                C->SetVisibility(Open>.029);
                T.SetTranslation(Fold(T.GetTranslation()*.01)*100.);
                T.SetScale3D(P(Lerp(.33,1.,Open)));
                if (Id!=CanopyMain) T.SetRotation(Flap);
            }
        }
        else switch (Id)
        {
            case SprintNose: case SprintTail: break;
            case SprintFoil: T.SetRotation(Sprint::Wing(AxleSlide)); break;
            case Headlamps: case ReverseLamp: case BrakeLamp: if (!Sliding&&!Bike) continue; break;
            case ExternalSteer: case SteeringWheel: T.SetRotation(Handwheel); break;
            case LampPod: case LampLens: T.SetRotation(Period::LampAngle(Readout?Readout->Opening:double(LampMask&1))); break;
            case Prop: T.SetRotation(FQuat(X,Rotor)); break;
            case PropOther: T.SetRotation(FQuat(X,-Rotor)); break;
            case AirFan: case AirFanOther:
                T.SetRotation(FQuat(X,Id==AirFan?Rotor:-Rotor)); break;
            case TiltPodL: case TiltPodR: case TiltBladeL: case TiltBladeR:
                T=TiltPose(Id,T.GetTranslation()*.01,S.Transition,Rotor); break;
            case FoilLeg: case FoilWing: T=FoilPose(Id,S.Trim,PedalDrivenFoil); break;
            case FoilScrew:
                T.AddToTranslation(FoilPose(FoilWing,S.Trim,PedalDrivenFoil).GetTranslation());
                T.SetRotation(FQuat(X,Rotor)); break;
            case PlaningFlap: T.SetRotation(FQuat(Y,.132*Sat(S.Trim)-.071)); break;
            case MainRotor: T.SetRotation(FQuat(Z,Rotor)); break;
            case CounterRotor: T.SetRotation(FQuat(Z,-Rotor)); break;
            case TailRotor: T.SetRotation(FQuat(Y,4.*Rotor)); break;
            case AileronL: case AileronR:
                T.SetRotation(FQuat(Y,FMath::Clamp(Angular.X*(Id==AileronL?.149:-.149),-.343,.343))); break;
            case FloatShoe: T.AddToTranslation(Z*47.*Ease(S.GearDown)); break;
            case FloatStrut: T.SetScale3D(P(1.,1.,1.-.88*Ease(S.GearDown))); break;
            case SpeedBrake:
                T.SetRotation(T.GetRotation()*FQuat(Y,1.14*Ease(S.Trim))); break;
            case Elevator:
                T.SetRotation(FQuat(Y,FMath::Clamp(-Angular.Y*.191,-.383,.383))); break;
            case Rudder:
                T.SetRotation(FQuat(Z,FMath::Clamp(-Angular.Z*.241,-.375,.375))); break;
            case Flame:
                C->SetVisibility(S.Boosting);
                T.SetScale3D(P(.89+.11*FMath::Sin(Rotor*13.),1.,1.)); break;
            case BeaconBlue: C->SetVisibility(Flash<.14f||(Flash>.23f&&Flash<.41f)); break;
            case BeaconRed: C->SetVisibility((Flash>.5f&&Flash<.64f)||(Flash>.73f&&Flash<.91f)); break;
            case WingL: case WingR:
                C->SetVisibility(S.Deployed>.01f);
                T.SetScale3D(P(1.,.28+.72*S.Deployed,.43+.57*S.Deployed));
                T.SetRotation(FQuat(Z,(Id==WingL?-1.:1.)*(1.-S.Deployed)*1.57)); break;
            case TurboFanL: case TurboFanR:
                T.SetRotation(FQuat(Y,-1.571*S.Transition)); break;
            case Magnetic:
                C->SetVisibility(S.PrevSpecial); break;
            case TankRollL: case TankRollR:
                T.SetRotation(FQuat(Y,S.Wheels[Id==TankRollL?0:1].Spin)); break;
            case Pedals:
                T.SetRotation(FQuat(Y,CycleAngle)); break;
            case Sailcloth: case Jib:
                T.SetRotation(FQuat(Z,FMath::DegreesToRadians(S.Trim)*(Id==Jib?.53:1.)));
                T.SetScale3D(P(1.,.17+.83*S.Deployed,1.)); break;
            case Radar:
                T.SetRotation(FQuat(Z,DrumAngle)); break;
            case Burner:
                T.SetScale3D(P(1.,1.,.14+Sat(S.Rotor)*(.967+.124*FMath::Sin(Flash*Tau*7.)))); break;
            case Stabilizer: T.AddToTranslation(Z*(45.*(1.-Ease(S.GearDown)))); break;
            case Turret: case TurretCrew:
                T.SetRotation(FQuat(Z,FMath::DegreesToRadians(S.TurretYaw))); break;
            case Windmill:
                T.SetRotation(FQuat(X,Flash*Tau)); break;
            case Drum:
                T.SetRotation(FRotator(11,0,0).Quaternion()*FQuat(X,DrumAngle)); break;
            case RotaryBeacon:
                T.SetRotation(FQuat(Z,Flash*Tau*2.)); break;
            case Parachute:
                C->SetVisibility(S.Deployed>.01f);
                T.SetScale3D(P(FMath::Max(.01,double(S.Deployed)))); break;
            default: if (!Bike) continue;
        }
        if (SpringOffset!=0.&&!(Id>=RimFL&&Id<=RimRR)&&!Caliper&&!RearUnsprung(Id))
            T.AddToTranslation(Z*(100.*SpringOffset));
        if (Bike)
        {
            T.SetTranslation(Lean.RotateVector(T.GetTranslation())+Z*(100.*RideLift));
            T.SetRotation(Lean*T.GetRotation());
        }
        C->SetRelativeTransform(T);
    }
}

void FVehicleArt::Occupied(bool IsOccupied)
{
    if (HasDriver==IsOccupied) return;
    HasDriver=IsOccupied;
    if (!HasDriver&&Cockpit) SetCockpit(false);
    for (int32 I=0;I<Parts.Num();I++)
    {
        const int32 Id=Channels[I];
        if (Id>=SidecarCrew&&Id<=SidecarArmR)
        {
            if (auto* C=Parts[I].Get()) C->SetVisibility(HasDriver);
            continue;
        }
        if (!RiderPart(Id)) continue;
        if (auto* C=Parts[I].Get()) C->SetVisibility(HasDriver&&!Cockpit);
    }
}

void FVehicleArt::SetCockpit(bool bInside)
{
    bInside=bInside&&HasDriver;
    if (Cockpit==bInside) return;
    Cockpit=bInside;
    if (Readout)
    {
        if (Readout->Screen.IsValid()) Readout->Screen->SetVisibility(bInside);
        if (!bInside&&Readout->GlassUnit.IsValid()) Readout->GlassUnit->SetVisibility(false);
        if (!bInside) Readout->DoorImage(nullptr);
        if (!bInside&&Readout->Wipers.IsValid()) Readout->Wipers->SetVisibility(false);
        for (auto& Part:Readout->Controls) if (auto* C=Part.Get()) C->SetVisibility(bInside);
    }
    for (int32 I=0;I<Parts.Num();I++)
    {
        if (auto* C=Parts[I].Get())
        {
            if (Channels[I]==Outside||Channels[I]==ExternalSteer||Channels[I]==BikerBars||Channels[I]==SteeredBulbs) C->SetVisibility(!bInside);
            if (RiderPart(Channels[I]))
                C->SetVisibility(!bInside&&HasDriver);
            if (Channels[I]==Interior||Channels[I]==SteeringWheel) C->SetVisibility(bInside);
        }
    }
}

void FVehicleArt::Clear()
{
    RepairVisuals();
    if (Readout)
    {
        Readout->Workshop.Clear();
        if (Readout->Screen.IsValid()) Readout->Screen->DestroyComponent();
        if (Readout->GlassUnit.IsValid()) Readout->GlassUnit->DestroyComponent();
        if (Readout->Wipers.IsValid()) Readout->Wipers->DestroyComponent();
        for (auto& Part:Readout->Controls) if (auto* C=Part.Get()) C->DestroyComponent();
    }
    Readout.Reset();
    PreviousVelocity=O;
    CanDent=false;
    for (auto& Part:Parts) if (auto* C=Part.Get()) C->DestroyComponent();
    Parts.Reset(); Binds.Reset(); Channels.Reset();
    RiderMotion.Reset();
    LandingMotion.Reset();
    PendingImpacts.Reset();
    Lean=FQuat::Identity;
    SplitOffset=0.; RideLift=0.;
    LampMask=1; SwitchTime=0.f; SpringOffset=0.; IsHydrocar=false;
    Rotor=0; Flash=0; DrumAngle=0; Cockpit=false; HasDriver=true; HasWings=false; IsTrident=false; IsSidecar=false;
    CrankPhase=0.; PedalDrivenFoil=false; PedalCycle=false; SuctionPhase=0.; HarvestPhase=0.;
    CargoLevel=CargoTilt=0.f; CargoPart=INDEX_NONE;
}
}
