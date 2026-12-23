#include "Session.h"
#include "DriveTow.h"
#include "Arena.h"
#include "Combat.h"
#include "OverdriveGame.h"
#include "Geo.h"
#include "Engine/World.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace OD {
AActor* FSession::Anchor() {
    auto* Actor=Driver->GetWorld()->SpawnActor<AActor>();
    auto* Root=NewObject<USceneComponent>(Actor);
    Actor->SetRootComponent(Root);
    Root->RegisterComponent();
    return Actor;
}
template <typename T>
static T* SceneNode(AActor* Owner) {
    auto* Component=NewObject<T>(Owner);
    Component->SetupAttachment(Owner->GetRootComponent());
    Component->SetMobility(EComponentMobility::Movable);
    Component->RegisterComponent();
    return Component;
}
void FSession::LightScene() {
    Dome=Surface(Scene,false);
    Dome->SetReceivesDecals(false);
    Sun=SceneNode<UDirectionalLightComponent>(Scene);
    Sun->SetDynamicShadowDistanceMovableLight(15500.f);
    Sun->SetDynamicShadowCascades(3);
    Sun->SetLightSourceAngle(1.78f);
    Sun->SetCascadeDistributionExponent(2.24f);
    Sun->SetCascadeTransitionFraction(.18f);
    Sun->SetShadowBias(.42f);
    Sun->ContactShadowLengthInWS=true;
    Sun->ContactShadowLength=28.f;
    Sun->SetEnableLightShaftOcclusion(true);
    Sun->SetBloomThreshold(1.45f);
    Sun->SetBloomMaxBrightness(5.5f);
    Ambient=SceneNode<USkyLightComponent>(Scene);
    Ambient->SetCastShadows(false);
    Fog=SceneNode<UExponentialHeightFogComponent>(Scene);
    Fog->SetStartDistance(1400);
    Fog->SetFogHeightFalloff(.23);
    Fog->SetVolumetricFog(true);
    Fog->SetVolumetricFogDistance(19500.f);
    Fog->SetVolumetricFogStartDistance(370.f);
    Fog->SetVolumetricFogNearFadeInDistance(850.f);
    Fog->SetVolumetricFogScatteringDistribution(.49f);
    Fog->SetVolumetricFogAlbedo(FColor(221,232,248));
    for(int I=0;I<2;++I) {
        auto* Light=Beam[I]=SceneNode<USpotLightComponent>(Scene);
        Light->SetCastShadows(false);Light->SetVisibility(false);
        Light->SetIntensityUnits(ELightUnits::Candelas);Light->SetIntensity(1450);
        Light->SetSourceRadius(6);Light->SetSoftSourceRadius(19);Light->SetAttenuationRadius(6100);
        Light->SetInnerConeAngle(10);Light->SetOuterConeAngle(25);
    }
    for(int I=0;I<3;++I) {
        auto* Light=StudioFill[I]=SceneNode<UPointLightComponent>(Scene);
        Light->SetCastShadows(false);Light->SetVisibility(false);
        Light->SetIntensityUnits(ELightUnits::Candelas);
        Light->SetLightColor(I==0?FLinearColor(1,.91,.81):I==1?FLinearColor(.58,.8,1):FLinearColor(.48,1,.91));
    }
    BrakeLamp=SceneNode<UPointLightComponent>(Scene);
    Neon=SceneNode<UPointLightComponent>(Scene);
    for(auto* Light:{BrakeLamp,Neon}) {
        Light->SetCastShadows(false);Light->SetVisibility(false);
        Light->SetIntensityUnits(ELightUnits::Candelas);Light->SetIntensity(14);
        Light->SetAttenuationRadius(295);Light->SetSourceRadius(20);Light->SetSoftSourceRadius(25);
    }
    BrakeLamp->SetLightColor(FLinearColor(1,.018,.008));
    FGeo Sky;
    constexpr int Columns=64,Bands=32;
    auto Vertex=[](double Az,double Alt){
        return FVector(FMath::Cos(Az)*FMath::Cos(Alt),FMath::Sin(Az)*FMath::Cos(Alt),FMath::Sin(Alt))*17000.;
    };
    for(int I=0;I<Columns;++I)for(int J=0;J<Bands;++J) {
        const double Az=I*UE_DOUBLE_TWO_PI/Columns,Alt=(double(J)/Bands-.5)*UE_DOUBLE_PI;
        const FVector A=Vertex(Az,Alt),B=Vertex(Az+UE_DOUBLE_TWO_PI/Columns,Alt);
        const FVector C=Vertex(Az+UE_DOUBLE_TWO_PI/Columns,Alt+UE_DOUBLE_PI/Bands),D=Vertex(Az,Alt+UE_DOUBLE_PI/Bands);
        Sky.Face(A,B,C,D,FColor(97,159,227),-A.GetSafeNormal());
    }
    Sky.Upload(Dome,0,EMat::Sky);
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_TradeWinds.M_TradeWinds"));
    if(Base) {
        SkyMaterial=UMaterialInstanceDynamic::Create(Base,Scene);
        Dome->SetMaterial(0,SkyMaterial);
    }
    SetWeather();
}
void FSession::VehicleLighting() {
    const FRacer* DisplayCar=Screen==EScreen::Drive&&Meet?MeetModel():nullptr;
    const FRacer& M=DisplayCar?*DisplayCar:Exhibiting()?Exhibit:Racers[ViewSeat()];
    const auto& S=M.S;
    const auto& V=M.V;
    const bool Ground=!V.Sea()&&!V.Air()&&Screen!=EScreen::Creator;
    const FTuning& Tune=M.Appearance;
    const bool Show=Ground&&(Lamps==1 || (Lamps==0&&(Climate.Lamps()||Screen==EScreen::Garage)));
    static const FLinearColor Bulbs[]={{.82,.89,1},{1,.75,.39},{.36,.8,1},{1,.36,.04},{1,.21,.48}};
    static const FLinearColor Glow[]={{0,0,0},{.035,.14,1},{.015,1,.24},{1,.02,.014},{.51,.02,1}};
    auto At=[&](double X,double Y,double Z){return (S.Pos+S.Rot.RotateVector(FVector(X,Y,Z)))*100.;};
    const bool PreviewLit=DisplayCar||Exhibiting()||Screen==EScreen::Garage||Screen==EScreen::Home||Screen==EScreen::Results;
    for(int I=0;I<3;++I) {
        auto* Light=StudioFill[I];if(!Light)continue;
        Light->SetVisibility(PreviewLit);
        if(!PreviewLit)continue;
        const float Size=FMath::Clamp(FMath::Max(V.Width*1.45f,V.Length),2.75f,33.f);
        const double Zoom=FMath::Max(Size*.8,double(V.Height)*1.1);
        const float Bright=(.5f+.5f*Daylight.Night)*Size*Size;
        Light->SetAttenuationRadius(190*Size);
        Light->SetSourceRadius(Size*(I==2?7:13));
        Light->SetSoftSourceRadius(Size*9);
        Light->SetSourceLength(Size*58);
        Light->SetIntensity((I==0?6.8f:I==1?4.2f:3.f)*Bright);
        FVector P=I==0?At(Size*.67,Size*.47,Zoom):I==1?At(-Size*.69,Size*.40,Zoom*.61):At(-Size*.15,-Size*.66,Zoom*.92);
        Light->SetWorldLocationAndRotation(P,S.Rot*FRotator(90,0,0).Quaternion());
    }
    float Dip=1.f;
    if(Show) {
        auto CheckVehicle=[&](const FRacer& Other) {
            if(&M==&Other)return;
            const auto Gap=S.Rot.UnrotateVector(Other.S.Pos-S.Pos);
            if(Gap.X>0&&Gap.X<53&&FMath::Abs(Gap.Y)<Other.V.Width*.5+Gap.X*.205&&FMath::Abs(Gap.Z)<4.)
                Dip=FMath::Min(Dip,FMath::Clamp(float(Gap.X*Gap.X/2100.),.038f,1.f));
        };
        for(auto& Other:Racers)CheckVehicle(Other);
        VisitTraffic(CheckVehicle);
    }
    for(int I=0;I<2;++I) {
        auto* Light=Beam[I];
        if(!Light)continue;
        Light->SetVisibility(Show);
        if(!Show)continue;
        const int Side=I?1:-1;
        Light->SetWorldLocationAndRotation(At(V.Length*.51,Side*V.Width*.315,FMath::Clamp(V.Height*.48f,.48f,1.2f)),
            S.Rot*FRotator(-5.,Side*3.,0).Quaternion());
        Light->SetIntensity(Dip*(1280.f+1020.f*Daylight.Night));
        Light->SetLightColor(Bulbs[Tune.Lights]);
    }
    bool Brake=Ground&&(M.Input.Brake>.22||M.Input.Handbrake)&&S.Gear>=0;
    if(BrakeLamp) {
        BrakeLamp->SetVisibility(Brake);
        if(Brake)BrakeLamp->SetWorldLocation(At(-V.Length*.535,0,V.Height*.35));
    }
    if(Neon) {
        Neon->SetVisibility(Ground&&Tune.Glow>0);
        if(Ground&&Tune.Glow>0) {
            Neon->SetWorldLocation(At(0,0,.26));Neon->SetLightColor(Glow[Tune.Glow]);
            Neon->SetSourceLength(FMath::Clamp(V.Length*68.f,80.f,340.f));
            Neon->SetWorldRotation(S.Rot*FRotator(90,0,0).Quaternion());
        }
    }
}
void FSession::SetWeather(bool TimeOfDay,bool Weather) {
    if(TimeOfDay)Climate.SetTime(NightShift()?1:Opt.Hour);
    if(Weather)Climate.SetRain(NightShift()?0:Opt.Weather);
    Rules.Wet=Climate.Water;
    if(Sun)PaintSky();
}
void FSession::PaintSky() {
    if(SkyMaterial)SkyMaterial->SetScalarParameterValue(TEXT("CloudClock"),float(Climate.Age));
    const bool Lightning=Climate.Strike();
    const bool Changed=FMath::Abs(Climate.Hour-LitAt)>.0013||FMath::Abs(Climate.Rain-LitRain)>.0009f;
    if(!Changed&&Lightning==FlashingSky)return;
    LitAt=Climate.Hour;LitRain=Climate.Rain;FlashingSky=Lightning;
    auto& D=Daylight;
    D.Evaluate(Climate);
    Sun->SetWorldRotation((-D.Direction).Rotation());
    Sun->SetIntensity(Lightning?13.f:D.Sunlight);
    Sun->SetLightColor(D.SunTint);
    const float Rays=D.Gold*(1.f-Climate.Clouds());
    Sun->SetEnableLightShaftBloom(Rays>.08f);
    Sun->SetBloomScale(.14f*Rays);
    Sun->SetVolumetricScatteringIntensity(.75f+1.5f*Rays);
    Fog->SetVolumetricFogExtinctionScale(.63f+.38f*D.Gold);
    Ambient->SetIntensity(D.Fill);
    FogDepth=-1;
    if(SkyMaterial) {
        SkyMaterial->SetScalarParameterValue(TEXT("Night"),D.Night);
        SkyMaterial->SetScalarParameterValue(TEXT("Sunset"),D.Gold*(1.f-Climate.Rain*.65f));
        SkyMaterial->SetScalarParameterValue(TEXT("Wetness"),Climate.Clouds());
        SkyMaterial->SetScalarParameterValue(TEXT("Lightning"),Lightning?3.5f:0.f);
        SkyMaterial->SetVectorParameterValue(TEXT("Horizon"),D.Horizon);
        SkyMaterial->SetVectorParameterValue(TEXT("Zenith"),D.Zenith);
        SkyMaterial->SetVectorParameterValue(TEXT("SunVector"),FLinearColor(D.Direction.X,D.Direction.Y,D.Direction.Z));
    }
    // Only refresh the diffuse environment when its palette changes.
    // Never bake a lightning flash into the cabin or the ambient lighting.
    const float Tone=2.f*D.Night+D.Gold;
    const float Difference=FMath::Abs(Tone-SunCache)+FMath::Abs(Climate.Rain-CloudCache)*.85f;
    if(!Lightning&&(Difference>.64f||(Difference>.19f&&Total-LastCapture>4.f))){
        LastCapture=Total;SunCache=Tone;CloudCache=Climate.Rain;
        Ambient->RecaptureSky();
    }
}
void FSession::WaterView() {
    // Blend through the surface quickly, then let longer wavelengths fall off with depth.
    const float Level=FMath::Clamp(float((-CamPos.Z-.1)*1.9),0.f,1.f);
    Immersion=Level*(.68f+.32f*FMath::Clamp(float(-CamPos.Z/32.),0.f,1.f));
    if(FMath::Abs(Immersion-FogDepth)<.012f&&!(Immersion==0&&FogDepth!=0))return;
    const FLinearColor Ocean=FMath::Lerp(FLinearColor(.024,.23,.27),FLinearColor(.007,.068,.113),FMath::Clamp((Immersion-.68f)*3.1f,0.f,1.f))
        *FMath::Lerp(1.f-.38f*Climate.Clouds(),.31f,Daylight.Night);
    Fog->SetFogDensity(FMath::Lerp(Daylight.Haze,.156f,Immersion));
    Fog->SetFogInscatteringColor(FMath::Lerp(Daylight.Horizon,Ocean,Level));
    Fog->SetStartDistance(FMath::Lerp(1400.f,130.f,Level));
    Fog->SetFogHeightFalloff(FMath::Lerp(.23f,.052f,Level));
    FogDepth=Immersion;
}
void FSession::Camera(float Dt) {
    if(Screen==EScreen::FinishCamera){FlagCamera();return;}
    if(Screen==EScreen::Creator){WorkshopCamera();return;}
    auto& M=Exhibiting()?Exhibit:Racers[ViewSeat()];
    const FState& S=M.S;
    const FSpec& V=M.V;
    bool Studio=Screen==EScreen::Home || Screen==EScreen::Fleet || Screen==EScreen::Garage || Screen==EScreen::Setup || Screen==EScreen::Results;
    M.Art.SetCockpit(!Studio && !M.Foot.Active && Opt.Camera==2);
    if(!Studio&&M.Foot.Active&&TramLine>=0){TramCamera();return;}
    if(!Studio&&M.Foot.Active){if(!GalleryView())M.Foot.Camera(*this,Dt);return;}
    float Speed=S.Vel.Size();
    FQuat Goal=S.Rot;
    FVector Up=S.Rot.GetUpVector();
    const bool Rail=(S.Surface==ESurface::Stunt||(Race&&Route.StuntRoad()))&&(S.Grounded||S.AirTime<.4f);
    if(!Rail) {
        FVector X=S.Rot.GetForwardVector();
        if(!V.Air()) X.Z*=S.Grounded?.45:.19;
        if(!V.Air()&&S.Grounded&&(S.Vel|X)>3) X=FMath::Lerp(X,S.Vel.GetSafeNormal(),.19);
        if(FMath::Abs(X.Z)<.97 && X.SizeSquared()>.1) Goal=FRotationMatrix::MakeFromXZ(X,V.Air()?FMath::Lerp(FVector::UpVector,Up,.44):FVector::UpVector).ToQuat();
    }
    if(Cut || Studio) CamFollow=Goal;
    else CamFollow=FQuat::Slerp(CamFollow,Goal,1-FMath::Exp(-Dt*(Rail?20:8.5))).GetNormalized();
    double Size=FMath::Max3(double(V.Length/4.5f),double(V.Width/4.f),.73);
    if(V.Ability==TEXT("trident"))Size=FMath::Max(Size,FMath::Lerp(Size,2.17,double(FMath::Clamp(S.Transition,0.f,1.f))));
    const float Loaded=Tow&&FTowWorld::Tractor(V)&&!Exhibiting()&&Tow->Coupled(ViewSeat())?1.f:0.f;
    TrailerView=Cut?Loaded:FMath::FInterpTo(TrailerView,Loaded,Dt,5.f);
    const double Shoulder=V.Ability==TEXT("canopy")?2.3:FMath::Clamp(double(V.Height)*.68,.7,4.);
    FVector Focus=S.Pos+Up*Shoulder;
    CamFov=Opt.FOV+FMath::Min(12.f,Speed*.10f)+(V.Pedals()?S.Sprint*2.8f:S.Boosting?5.f:0.f);
    if(Studio&&SuitPreview.Active) {
        Focus=SuitPreview.Pos+FVector::UpVector*.97;
        const double Turn=SuitPreview.Heading+ViewYaw+12.*FMath::Sin(Total*.39);
        CamPos=Focus+FRotator(4,Turn,0).Vector()*3.57;
        CamRot=(Focus-CamPos).ToOrientationQuat()*FQuat(FVector::UpVector,-.069);
        CamFov=48;
    } else if(Studio) {
        const bool Bridge=Screen==EScreen::Home&&Departure==0&&S.Pos.X>9000.&&!V.Air()&&!V.Sea();
        const double A=(Screen==EScreen::Results?3.-1.08*TrailerView:Bridge?.29:.74)+(Bridge?.043:.21)*FMath::Sin(Total*.32)+ViewYaw*.01745;
        const double Distance=FMath::Clamp(7.21*Size+12.8*TrailerView,4.4,85.);
        CamPos=Focus+CamFollow.RotateVector(FVector(FMath::Cos(A)*Distance,FMath::Sin(A)*Distance,Distance*(Bridge?.105:.22)));
        CamRot=(Focus-CamPos).ToOrientationQuat()*FQuat(FVector::UpVector,-.186);
        CamFov=53;
    } else if(Opt.Camera==2 || Opt.Camera==1) {
        FVector Eye=Opt.Camera==2?M.Art.Eye():FVector(V.Length*.32,0,V.Height*.91+.18);
        CamPos=S.Pos+S.Rot.RotateVector(Eye);
        CamRot=S.Rot*FRotator(ViewPitch,ViewYaw+(LookBack?180:0),0).Quaternion();
        CamFov=Opt.FOV+5;
    } else {
        FQuat Look=CamFollow*FRotator(ViewPitch,ViewYaw+(LookBack?180:0),0).Quaternion();
        double Distance=(Opt.Camera==3?10.6:6.45)*FMath::Pow(Size,.86)+FMath::Min(1.4f,.016f*Speed);
        double Rise=(Opt.Camera==3?4.1:1.94)*FMath::Pow(Size,.82);
        // A coupled rig needs room for the entire box and a sightline
        // over its roof, especially when reversing around a corner.
        Distance=FMath::Lerp(Distance,Opt.Camera==3?29.:21.8,double(TrailerView));
        Rise=FMath::Lerp(Rise,Opt.Camera==3?13.8:8.8,double(TrailerView));
        // The bucket disappears under a normal chase view. Lift the sightline
        // in the loading pit so both corners of the cutting edge stay visible.
        const bool Yard=(FieldLive&&V.Ability==TEXT("combine"))||QuarryRace()||(!Race&&Island.QuarryActive()&&V.Height<5.f&&V.Length<9);
        if(Yard){
            Distance=FMath::Max(5.25,double(V.Length)*1.08)*(Opt.Camera==3?1.72:1.);
            Rise=Distance*(Opt.Camera==3?1.66:1.16);
        }
        CamPos=Focus-Look.GetForwardVector()*Distance+Look.GetUpVector()*Rise;
        FVector Aim=Focus+Look.GetForwardVector()*(Distance*(.82-.49*TrailerView))+Look.GetUpVector()*(.05*Size);
        if(Yard)Aim=Focus+Look.GetForwardVector()*(Distance*.46)-Up*(Shoulder*.57);
        CamRot=FRotationMatrix::MakeFromXZ(Aim-CamPos,Look.GetUpVector()).ToQuat();
        if(Opt.Camera==4&&Screen==EScreen::Replay)DirectReplay(Focus,Size,Rail);
        else if(Opt.Camera==4) {
            CamPos=Focus+FVector(10*FMath::Sin(Total*.5),10*FMath::Cos(Total*.5),3.8)*Size;
            CamRot=(Focus-CamPos).ToOrientationQuat();
            CamFov=54;
        }
    }
    if(InStint()&&Screen==EScreen::Drive&&Opt.Camera==0&&FinishCamera&&M.Stint.Phase==FStint::Working) {
        const double Angle=.46*(M.Stint.Service-.5);
        const double Length=FMath::Max(4.,double(V.Length));
        CamPos=S.Pos+FVector(Length*(.78-Angle),-Length*1.15,Length*(.49+Angle*.24));
        CamRot=(S.Pos+FVector(0,0,.72)-CamPos).ToOrientationQuat();
        CamFov=62;
    }
    if(Screen==EScreen::Drive&&Total-ShiftAt<.58f&&Opt.Camera!=2) {
        const float Pulse=FMath::Clamp(1.f-(Total-ShiftAt)/.58f,0.f,1.f);
        CamFov+=7.2f*Pulse*Pulse;
    }
    if(Combat && Armed() && Screen==EScreen::Drive && Combat->Aiming()) {
        if(Combat->Scoping()) {
            const FQuat Sight=FRotator(ViewPitch,ViewYaw+(LookBack?180.f:0.f),0).Quaternion();
            CamRot=(Opt.Camera==1||Opt.Camera==2?S.Rot:CamFollow)*Sight;
            CamPos=Focus+Up*(V.Height*.66f+.26f);
            CamFov=Opt.FOV*.32f;
        } else CamFov*=.68f;
    }
    if(Studio || Opt.Camera==0 || Opt.Camera>=3) CamPos=Island.ClipCamera(Focus,CamPos);
    if(!Rail && !V.Sea() && Opt.Camera!=2 && CamPos.Z<250) {
        auto Ground=Island.Probe(CamPos+FVector::UpVector*1.5,FVector::DownVector,2.5);
        if(Ground.Hit) CamPos.Z=FMath::Max(CamPos.Z,Ground.Point.Z+.27);
    }
    if(Shake>.001f) CamPos+=FVector(FMath::Sin(Total*163),FMath::Cos(Total*152),FMath::Sin(Total*103))*(Shake*.12f);
    if(Dome) Dome->SetWorldLocation(CamPos*100);
    Cut=false;
}
// Test the finite segment to the followed vehicle, in the rival's local
// frame. Keep thin wing and fuselage volumes separate at a formation start.
static bool InChaseView(const FRacer& Other,const FRacer& Follow,const FVector& Eye) {
    const auto& S=Other.S;const auto& V=Other.V;
    const FVector Target=Follow.S.Pos+Follow.S.Rot.GetUpVector()*(Follow.V.Height*.53);
    const FVector Sight=Target-Eye;
    const double MaxReach=Sight.Size()+FMath::Max(V.Length,V.Width)+1.;
    if(FVector::DistSquared(Eye,S.Pos)>MaxReach*MaxReach||(S.Pos-Target|Sight)>0)return false;
    if(V.Air()&&Follow.V.Air()&&(Other.Grace>0||Follow.Grace>0||Other.CameraBlocked)) {
        // Immediately after a shared gate, the next plane can fill the
        // lower screen without intersecting the centre ray to our fuselage.
        const FVector Hub=S.Pos+S.Rot.GetUpVector()*V.Height*.52;
        const double Depth=((Hub-Eye)|Sight)/FMath::Max(1.,Sight.SizeSquared());
        const double Clear=FMath::Clamp(V.Width*.51+V.Height*.42,2.5,17.)+(Other.CameraBlocked?.65:0.);
        if(Depth<.85&&Depth>-.6&&FMath::PointDistToSegmentSquared(Hub,Eye,Target)<Clear*Clear)return true;
    }
    const FVector From=S.Rot.UnrotateVector(Eye-S.Pos);
    const FVector To=S.Rot.UnrotateVector(Target-S.Pos);
    const FVector Ray=To-From;
    const double Margin=Other.CameraBlocked?.31:.12;
    auto Cross=[&](double Length,double Width,double Low,double High) {
        const FBox Hull(FVector(-Length-Margin,-Width-Margin,Low-Margin),FVector(Length+Margin,Width+Margin,High+Margin));
        return Hull.IsInside(From)||FMath::LineBoxIntersection(Hull,From,To,Ray);
    };
    if(!V.Air())return Cross(V.Length*.49,V.Width*.48,.03,V.Height*.93);
    return Cross(V.Length*.49,FMath::Max(.56,V.Width*.145),-.09,V.Height*.88)
        ||Cross(V.Length*.26,V.Width*.48,V.Height*.25,V.Height*.57);
}
void FSession::Animate(float Dt) {
    if(Headless) return;
    PaintSky();
    for(FRacer& R:Racers) if(R.Actor) {
        const double Lift=R.Art.Endurance(InStint(),R.Stint.Service,R.Stint.Set);
        R.Actor->SetActorLocationAndRotation((R.S.Pos+R.S.Rot.GetUpVector()*Lift)*100,R.S.Rot);
        const bool AutoLights=Climate.Lamps();
        const int Mode=&R==&Me()?Lamps:Online&&R.NetSlot>=0?R.RemoteLamps:0;
        const bool Lit=Mode==1||(Mode==0&&(AutoLights||(&R==&Me()&&Screen==EScreen::Garage)));
        R.Art.Lighting(Lit,R.Input.Brake>.05f||R.Input.Handbrake||R.S.Accel<-3.8f,R.S.Gear<0);
        R.Art.Rainfall(Climate.Rain);
        R.Art.Update(R.S,Dt);
        if(FieldLive&& &R==&Me())R.Art.Payload(FieldFill);
    }
    if(Tow)Tow->Render(*this,Dt);
    const int Row=Cursor-(FTuning::Chassis(Me().V)?3:2);
    const bool Fitting=Screen==EScreen::Garage&&!FineTune&&Choices.IsValidIndex(Row)&&Choices[Row]==35;
    if(SuitPreview.Active&&!Fitting)SuitPreview.Clear();
    for(auto& R:Racers) {
        if(!Fitting||&R!=&Me()){R.Foot.Render(*this,R,Dt);continue;}
        // A separate pose keeps the free-drive pedestrian and vehicle untouched.
        auto& PreviewBody=SuitPreview;
        PreviewBody.Active=true;PreviewBody.Grounded=true;
        const FRotator Heading(0,R.S.Rot.Rotator().Yaw,0);
        PreviewBody.Pos=R.S.Pos+Heading.RotateVector(FVector(R.V.Length*.24,R.V.Width*.5+.87,.03));
        const auto Floor=Island.Probe(PreviewBody.Pos+FVector::UpVector*2.,FVector::DownVector,4.);
        if(Floor.Hit)PreviewBody.Pos.Z=Floor.Point.Z+.015;
        PreviewBody.Yaw=Heading.Yaw+70;
        PreviewBody.Heading=PreviewBody.Yaw+13;
        PreviewBody.Render(*this,R,Dt);
    }
    if(Exhibiting()&&Exhibit.Actor){Exhibit.Art.Lighting(Climate.Lamps(),false,false);Exhibit.Art.Rainfall(Climate.Rain);Exhibit.Art.Update(Exhibit.S,Dt);}
    Camera(Dt);
#if !UE_BUILD_SHIPPING
    if(Bench) {
        static FString Scenic;
        if(FParse::Value(FCommandLine::Get(),TEXT("ODView="),Scenic,false)) {
            TArray<FString> V;Scenic.ParseIntoArray(V,TEXT(","));
            if(V.Num()==6) {
                CamPos=FVector(FCString::Atod(*V[0]),FCString::Atod(*V[1]),FCString::Atod(*V[2]));
                CamRot=FRotator(FCString::Atod(*V[4]),FCString::Atod(*V[3]),0).Quaternion();
                CamFov=FMath::Clamp(FCString::Atof(*V[5]),20.f,110.f);
            }
        }
    }
#endif
    if(Race) {
        const bool FollowCam=(Screen==EScreen::Drive||Screen==EScreen::Spectate)&&Opt.Camera!=1&&Opt.Camera!=2;
        const auto& Focus=Racers[ViewSeat()];
        for(auto& R:Racers)if(R.Actor){
            R.CameraBlocked=FollowCam&& &R!=&Focus&&InChaseView(R,Focus,CamPos);
            const bool Retired=Arena?R.Out:(&R!=&Me()&&Screen!=EScreen::Replay&&Screen!=EScreen::Spectate&&
                (R.Out||(R.Done&&Elapsed-R.LastGate>1.6f)));
            const bool Hidden=R.CameraBlocked||Retired;
            if(R.Actor->IsHidden()!=Hidden)R.Actor->SetActorHiddenInGame(Hidden);
        }
    }
    WaterView();
    VehicleLighting();
    Island.Weigh(Me().S.Pos,Me().V.Mass);
    Island.SetStartLights(Count,InStint()&&Screen!=EScreen::Replay);
    Island.Tick(Race&&Route.Mode==EMode::Metro?(Screen==EScreen::Replay?FilmHead:Elapsed)+(CableRace()?FGondola::Dwell:0.f):SimTime,CamPos,Rules.Wet,Daylight.Darkness);
    const float Darkness=Daylight.Darkness;
    Track.Pavement(Rules.Wet,Darkness);PreviewRoad.Pavement(Rules.Wet,Darkness);Park.Pavement(Rules.Wet,Darkness);
    Track.Render();
    if(Arena)Arena->Render(*this,Dt);
    PitCrew();
    Effects(Dt);
    if(Combat && Armed())Combat->Render(*this,Dt);
    UpdateGates();
    Rearview(Dt);
    SoundTick(Dt);
}

void FSession::UpdateGates() {
    int32 Index=Race&&!BowlRace()&&!Racers[ViewSeat()].Stint.InLane()&&!QuarryRace()&&!FieldTask()&&!Arena&&!Finished&&Screen!=EScreen::Replay?Racers[ViewSeat()].Next:-1;
    const auto& Lane=CourseFor(Racers[ViewSeat()]);
    if(Screen==EScreen::FinishCamera&&!Me().Out&&!GapWon()&&!BowlRace())Index=Lane.Gates.Num()-1;
    if(LastGate==Index) return;
    LastGate=Index;
    for(auto* Gate:Gates) if(Gate) Gate->DestroyComponent();
    Gates.Reset();
    if(Index<0) return;
    for(int32 K=0;K<3 && Index+K<Lane.Gates.Num();++K) {
        const auto& G=Lane.Gates[Index+K];
        if(Lane.Returns&&Lane.Leg(Index+K)!=Lane.Leg(Index))break;
        if(K&&Lane.TransferAt(Index+K-1))break;
        bool Finish=Index+K==Lane.Gates.Num()-1;
        bool Exchange=Relay.Active&&G.Change==TEXT("baton");
        bool Transform=!Exchange&&!G.Change.IsEmpty();
        FColor Color=K?FColor(50,121,145):Exchange?FColor(160,255,38):Transform?FColor(224,76,255):(Finish||Lane.Tag==TEXT("pedals"))?FColor(255,195,41):FColor(28,251,207);
        float Radius=GateRadius(G);
        FGeo Glow,Frame;
        bool Air=G.P.Z>22 && !Lane.StuntRoad() && (Lane.Group==EEvent::Flight||Lane.Group==EEvent::Transform||Lane.Group==EEvent::Custom);
        if(!Lane.StageStarts.IsEmpty())Air=Racers[ViewSeat()].V.Air();
        if(Air||Transform||G.P.Z<1.) {
            int32 CountN=52;
            FVector O(0,0,Air||G.P.Z< -3?0:Radius*.12);
            auto V=[&](int32 J){ double A=J*UE_DOUBLE_TWO_PI/CountN;return O+FVector(0,FMath::Cos(A)*Radius,FMath::Sin(A)*Radius);};
            for(int32 J=0;J<CountN;J++) {
                Glow.Beam(V(J),V(J+1),Radius*.018,Color);
                if(J%4==0) Frame.Beam(V(J)*1.06,V(J+1)*1.06,Radius*.028,FColor::White);
            }
            if(G.HasBank()) {
                // The wingtips mark the edge of the central accuracy zone.
                const FQuat Desired=FRotator(0,0,G.BankTarget).Quaternion();
                const FVector Wing=Desired.GetRightVector()*Radius;
                const FVector Top=Desired.GetUpVector()*Radius;
                for(int Side:{-1,1}) {
                    const FColor Bulb=Side<0?FColor(251,49,86):FColor(88,247,146);
                    const FVector Tip=Wing*(Side*.57);
                    const FVector Back=FVector::ForwardVector*Radius*.032;
                    Frame.Beam(Tip+Back,Wing*Side+Back,Radius*.051,FColor(26,37,52));
                    Glow.Beam(Tip,Wing*Side,Radius*.036,Bulb);
                    for(int D:{-1,1})Glow.Beam(Tip,Tip+Wing*(Side*.105)+Top*(.095*D),Radius*.021,Bulb);
                    Glow.Beam(Top*.76,Top*.93+Wing*(Side*.12),Radius*.027,FColor(255,224,61));
                }
            }
        } else {
            double W=FMath::Min(12.f,Radius*.87f);
            for(int I : {-1,1}) {
                Glow.Beam(FVector(0,I*W,.1),FVector(0,I*W,6.1),.14,Color);
                Frame.Box(FVector(0,I*(W+.21),2.9),FQuat::Identity,FVector(.19,.12,2.92),FColor(34,44,59));
                for(int J=0;J<3;++J) {
                    double Z=1.3+J*1.67;
                    Glow.Beam(FVector(0,I*W,Z-.54),FVector(0,I*(W-.73),Z),.11,Color);
                    Glow.Beam(FVector(0,I*(W-.73),Z),FVector(0,I*W,Z+.54),.11,Color);
                }
            }
            if(Lane.Tag==TEXT("pedals")&&!Finish)Glow.Beam(FVector(0,-W,.07),FVector(0,W,.07),.095,Color);
            if(Exchange) {
                for(int Sign:{-1,1}) {
                    const FColor Team=Sign<0?FColor(22,225,191):FColor(255,92,24);
                    Glow.Beam(FVector(0,Sign*.25,.08),FVector(0,Sign*5.65,.08),.083,Team);
                    for(int J=0;J<4;++J)for(double Side:{-1.,1.})Glow.Beam(FVector(-2.-J*3.,Sign*3+Side*1.27,.07),FVector(-.5-J*3.,Sign*3,.07),.07,Team);
                }
            }
            if(Finish) {
                Glow.Beam(FVector(0,-W,6),FVector(0,W,6),.135,Color);
                for(int J=0;J<32;J++)for(int N=0;N<2;N++)
                    Frame.Box(FVector(0,W*((J+.5)/16.-1.),6.6+N*.6),FQuat::Identity,FVector(.1,W/32,.3),(J+N)%2?FColor::White:FColor(18,24,40));
            }
        }
        auto* Mesh=Surface(Scene,false);
        Mesh->SetWorldLocationAndRotation(G.P*100,G.Q);
        Glow.Upload(Mesh,0,K==0?EMat::Lamp:EMat::Unlit);
        Frame.Upload(Mesh,1,EMat::Matte);
        Gates.Add(Mesh);
    }
}

void FSession::Tone(float Hz,float Length) { PitchTone=Hz;Beep=Length; }
}
