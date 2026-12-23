#include "Session.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Actor.h"

namespace OD {
// The same camera and render target follow the current seat across vehicle
// changes. The cabin mesh reverses U, leaving the camera's projection normal.
void FSession::Rearview(float Dt) {
    FRacer& DriverSeat=Racers[ViewSeat()];
    auto& Model=DriverSeat.Art;
    const bool Active=Opt.Camera==2&&MirrorRate>0&&!DriverSeat.Foot.Active&&!LookBack&&
        (Screen==EScreen::Drive||Screen==EScreen::Replay||Screen==EScreen::Spectate)&&Model.HasCabinMirror();
    if(!Active) {
        if(MirrorTimer>=0)Model.Mirror(nullptr);
        MirrorTimer=-1;
        return;
    }
    auto* Rear=MirrorCapture.Get();
    if(!Rear) {
        Rear=NewObject<USceneCaptureComponent2D>(Scene);
        Rear->bCaptureEveryFrame=false;
        Rear->bCaptureOnMovement=false;
        Rear->CaptureSource=ESceneCaptureSource::SCS_SceneColorHDR;
        Rear->FOVAngle=88.f;
        Rear->MaxViewDistanceOverride=120000.f;
        Rear->LODDistanceFactor=2.6f;
        Rear->ShowFlags.SetDynamicShadows(false);
        Rear->ShowFlags.SetMotionBlur(false);
        Rear->ShowFlags.SetPostProcessing(false);
        Rear->ShowFlags.SetScreenSpaceReflections(false);
        Rear->ShowFlags.SetAntiAliasing(false);
        auto* Surface0=NewObject<UTextureRenderTarget2D>(Rear);
        Surface0->RenderTargetFormat=RTF_RGBA16f;
        Surface0->ClearColor=FLinearColor(.12f,.19f,.26f);
        Surface0->InitAutoFormat(384,120);
        Surface0->UpdateResourceImmediate(true);
        Rear->TextureTarget=Surface0;
        Rear->RegisterComponent();
        MirrorCapture=Rear;
    }
    auto* Glass=MirrorMaterial.Get();
    if(!Glass) {
        auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Materials/M_Rearview.M_Rearview"));
        if(!Base){MirrorRate=0;return;}
        Glass=UMaterialInstanceDynamic::Create(Base,Rear);
        Glass->SetTextureParameterValue(TEXT("RearCamera"),Rear->TextureTarget);
        MirrorMaterial=Glass;
    }
    Model.Mirror(Glass,CamFov);
    const float Interval=1.f/(MirrorRate==1?18.f:36.f);
    if(MirrorTimer>=0) {
        MirrorTimer+=Dt;
        if(MirrorTimer<Interval)return;
        MirrorTimer=FMath::Fmod(MirrorTimer,Interval);
    } else MirrorTimer=0;
    const auto& S=DriverSeat.S;
    const auto& V=DriverSeat.V;
    const double Height=FMath::Clamp(V.Height*.93,1.16,3.4);
    const FVector P=S.Pos+S.Rot.RotateVector(FVector(-V.Length*.26,0,Height));
    const FQuat Q=S.Rot*FRotator(-4.5,180.,0.).Quaternion();
    Rear->HiddenActors.Reset();
    Rear->HiddenActors.Add(DriverSeat.Actor);
    Rear->SetWorldLocationAndRotation(P*100.,Q);
    Rear->CaptureScene();
}
}
