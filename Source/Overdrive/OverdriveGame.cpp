#include "OverdriveGame.h"
#include "Session.h"
#include "Components/SceneComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Engine/Canvas.h"
#include "Camera/CameraTypes.h"

AODGameMode::AODGameMode() {
    DefaultPawnClass=AODDriver::StaticClass();
    HUDClass=AODHUD::StaticClass();
    bStartPlayersAsSpectators=false;
}
AODDriver::AODDriver() {
    PrimaryActorTick.bCanEverTick=true;
    RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Vehicle"));
    SetActorEnableCollision(false);
    bReplicates=false;
}
void AODDriver::BeginPlay() {
    Super::BeginPlay();
    Session=MakeShared<OD::FSession>();
    Session->Start(this);
}
void AODDriver::Tick(float DeltaSeconds) {
    Super::Tick(DeltaSeconds);
    if(Session) Session->Tick(DeltaSeconds);
}
void AODDriver::EndPlay(const EEndPlayReason::Type Reason) {
    if(Session) Session->Stop();
    Session.Reset();
    Super::EndPlay(Reason);
}
void AODDriver::CalcCamera(float Dt,FMinimalViewInfo& Out) {
    if(!Session) { Super::CalcCamera(Dt,Out);return; }
    Out.Location=Session->CamPos*100;
    Out.Rotation=Session->CamRot.Rotator();
    Out.FOV=Session->CamFov;
    Out.bConstrainAspectRatio=false;
    Out.PostProcessBlendWeight=1;
    auto& P=Out.PostProcessSettings;
    P.bOverride_AutoExposureMethod=true; P.AutoExposureMethod=AEM_Manual;
    P.bOverride_AutoExposureApplyPhysicalCameraExposure=true; P.AutoExposureApplyPhysicalCameraExposure=false;
    P.bOverride_AutoExposureBias=true; P.AutoExposureBias=0;
    const float Gold=Session->Daylight.Gold;
    const float Night=Session->Daylight.Night;
    P.bOverride_AmbientOcclusionIntensity=true;P.AmbientOcclusionIntensity=.85f;
    P.bOverride_AmbientOcclusionRadiusInWS=true;P.AmbientOcclusionRadiusInWS=true;
    P.bOverride_AmbientOcclusionRadius=true;P.AmbientOcclusionRadius=78.f;
    P.bOverride_AmbientOcclusionPower=true;P.AmbientOcclusionPower=1.24f;
    P.bOverride_AmbientOcclusionBias=true;P.AmbientOcclusionBias=1.8f;
    P.bOverride_AmbientOcclusionQuality=true;P.AmbientOcclusionQuality=65.f;
    P.bOverride_BloomThreshold=true;P.BloomThreshold=.88f;
    P.bOverride_BloomIntensity=true;P.BloomIntensity=.35f+.08f*Gold+.11f*Night;
    P.bOverride_ColorContrast=true;P.ColorContrast=FVector4(1.,1.,1.,1.045-.023*Night);
    P.bOverride_ColorGainShadows=true;P.ColorGainShadows=FVector4(.979,1.002,1.048,1.);
    P.bOverride_ColorGainHighlights=true;P.ColorGainHighlights=FVector4(1.028+.034*Gold,1.003,.986,1.);
    P.bOverride_FilmShoulder=true;P.FilmShoulder=.32f;
    P.bOverride_VignetteIntensity=true;P.VignetteIntensity=.28;
    P.bOverride_MotionBlurAmount=true;P.MotionBlurAmount=0;
    const float Depth=Session->Immersion;
    P.bOverride_ColorSaturation=true;P.ColorSaturation=FVector4(1.04,1.04,1.04,1.04-Depth*.15);
    P.bOverride_SceneColorTint=true;P.SceneColorTint=FLinearColor(1.f-.68f*Depth,1.f-.07f*Depth,1.f+.1f*Depth);
    P.VignetteIntensity+=Depth*.22f;
    P.BloomIntensity+=Depth*.11f;
}
void AODDriver::SpawnVehicle(const FString& VehicleId) {
    if(Session&&!Session->Race) Session->Choose(Session->Id(VehicleId));
}
void AODDriver::LaunchEvent(int32 EventIndex) {if(Session) Session->BeginRace(EventIndex);}
void AODDriver::RecoverVehicle() {if(Session) Session->Reset(false);}
float AODDriver::GetSpeedKmh() const {return Session&&Session->Racers.Num()?Session->Me().S.Speed*3.6f:0;}
void AODHUD::DrawHUD() {
    Super::DrawHUD();
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("ODClean")))return;
#endif
    auto* User=GetOwningPlayerController();
    auto* DriverPawn=User?Cast<AODDriver>(User->GetPawn()):nullptr;
    if(Canvas&&DriverPawn&&DriverPawn->Session&&DriverPawn->Session->Racers.Num()) DriverPawn->Session->Draw(*this,Canvas);
}
