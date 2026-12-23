#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "OverdriveGame.generated.h"

namespace OD { struct FSession; }

UCLASS()
class OVERDRIVE_API AODGameMode : public AGameModeBase {
    GENERATED_BODY()
public:
    AODGameMode();
};

UCLASS()
class OVERDRIVE_API AODDriver : public APawn {
    GENERATED_BODY()
public:
    AODDriver();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void CalcCamera(float DeltaSeconds, FMinimalViewInfo& Out) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    TSharedPtr<OD::FSession> Session;

    UFUNCTION(BlueprintCallable, Category="Overdrive")
    void SpawnVehicle(const FString& VehicleId);
    UFUNCTION(BlueprintCallable, Category="Overdrive")
    void LaunchEvent(int32 EventIndex);
    UFUNCTION(BlueprintCallable, Category="Overdrive")
    void RecoverVehicle();
    UFUNCTION(BlueprintPure, Category="Overdrive")
    float GetSpeedKmh() const;
};

UCLASS()
class OVERDRIVE_API AODHUD : public AHUD {
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
};
