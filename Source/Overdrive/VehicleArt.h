#pragma once

#include "VehicleTuning.h"
#include "PilotLook.h"

class AActor;
class UMaterialInterface;
class UProceduralMeshComponent;

namespace OD {
namespace Coachwork {struct FBikeRig;struct FUndercarriage;}
struct FPanelWear;
struct FCockpitReadout;
// Owns only visual components attached to Owner. Call Clear before replacing an actor.
struct FVehicleArt
{
    FPilotLook Pilot;
    FPilotLook DriverLook() const {return Pilot.Resolve(AppliedPaint);}
    void Build(AActor* Owner, const FSpec& Spec, FColor Paint, int32 Kit=0, int32 Livery=0, int32 Rims=0,
        int32 Finish=0, int32 Tint=0, int32 Lights=0, int32 Glow=0, int32 Addons=0,
        int32 Tyres=0, int32 Brakes=0, int32 Ride=0, int32 Exhaust=0, int32 Wing=0, int32 Bumper=0, int32 Number=0);
    // The local driver supplies switch and pedal state. Remote cars fall
    // back to acceleration and gearbox state if updates cease.
    void Lighting(bool Lamps,bool Brake,bool Reverse);
    // 0 clear, 1 rain, 2 storm. Only a glazed first-person view allocates water.
    void Weather(int32 Mode);
    // Continuous rainfall from clear (0) through rain (.5) to storm (1).
    void Rainfall(float Intensity01);
    // Returns the purely visual lift above the live chassis pose in metres.
    double Endurance(bool Active,float Service=0.f,int32 Incoming=-1);
    // Seconds against the best lap, negative ahead and positive behind.
    void Split(float DeltaSeconds,bool Valid);
    // Unit fill fraction for the combine bin and utility tipper beds.
    void Payload(float UnitFraction);
    void BuildTraffic(AActor* Owner, const FSpec& Spec, FColor Paint);
    void Update(const FState& S, float Dt);
    // Queue a contact in local vehicle metres, not UE centimetres. DamageDelta
    // is the positive change to FState::Damage caused by this contact.
    void Impact(const FVector& LocalPointMeters,float DamageDelta);
    void SetCockpit(bool bInside);
    bool HasCabinMirror() const;
    // 3.2:1 rear view, horizontal reflection is baked into the mesh UVs.
    void Mirror(UMaterialInterface* Feed,float HorizontalFov=105.f);
    // Leave the vehicle and all windscreen geometry in place when dismounting.
    void Occupied(bool IsOccupied);
    FVector Eye() const { return Lean.RotateVector(EyeOffset)+FVector(0,0,RideLift); }
    void Clear();

private:
    FColor AppliedPaint=FColor::White;
    void UpdateWear(const FState& S,float Dt);
    void RepairVisuals();
    void Instruments(const FState& S,float Dt);
    void Assemble(AActor* Owner,const FSpec& Spec,FColor Color,int32 Kit,int32 Livery,int32 Rims,bool Traffic,
        int32 Finish=0,int32 Tint=0,int32 Lights=0,int32 Glow=0,int32 Addons=0,
        int32 Tyres=0,int32 Brakes=0,int32 Ride=0,int32 Exhaust=0,int32 Wing=0,int32 Bumper=0,int32 Number=0);
    void SetSignals(int32 Mask);
    int32 LampMask=1;
    float SwitchTime=0.f;
    double SpringOffset=0.;
    FVector EyeOffset=FVector::ZeroVector;
    FVector PedalCenter=FVector::ZeroVector;
    FVector SeatPivot=FVector::ZeroVector;
    EKind Kind=EKind::Car;
    ESteerLayout SteeringLayout=ESteerLayout::Front;
    TArray<TWeakObjectPtr<UProceduralMeshComponent>> Parts;
    TArray<FTransform> Binds;
    TArray<int32> Channels;
    TArray<FVector> LinePoints,LineNormals;
    TArray<FColor> LineTones;
    TArray<TPair<FVector,float>> PendingImpacts;
    TSharedPtr<FPanelWear> Wear;
    TSharedPtr<FCockpitReadout> Readout;
    TSharedPtr<Coachwork::FBikeRig> RiderMotion;
    TSharedPtr<Coachwork::FUndercarriage> LandingMotion;
    FVector DisplayCenter=FVector::ZeroVector;
    double DisplaySize=0.,RevLimit=1.;
    FVector PreviousVelocity=FVector::ZeroVector,DamageSize=FVector::OneVector;
    bool CanDent=false;
    bool Pneumatic=false;
    FQuat Lean=FQuat::Identity;
    double SplitOffset=0.,RideLift=0.;
    float Rotor=0, Flash=0, DrumAngle=0;
    double WheelFactor[2]={1.,1.};
    double FrontPairCenter=0.;
    double RearPairCenter=0.;
    double TrackRadius=0.;
    FVector BrakePivot[2]={FVector::ZeroVector,FVector::ZeroVector};
    FVector ArmPivot[2]={FVector::ZeroVector,FVector::ZeroVector};
    bool Cockpit=false;
    bool HasDriver=true;
    bool HasWings=false;
    bool IsTrident=false;
    bool IsHydrocar=false;
    bool IsSidecar=false;
    bool PedalDrivenFoil=false;
    bool PedalCycle=false;
    double CrankPhase=0.;
    double SuctionPhase=0.;
    double HarvestPhase=0.;
    float CargoLevel=0.f;
    float CargoTilt=0.f;
    int32 CargoPart=INDEX_NONE;
};
}
