#pragma once
#include "DriveTypes.h"

class AODHUD;
class UCanvas;

namespace OD
{
struct FSession;

struct FTrickFlight
{
    int32 Landing=0; // -1 bail, 0 airborne, 1 landed, 2 clean, 3 perfect.
    int32 Rolls=0, Backflips=0, Frontflips=0, Spins=0;
    float AirTime=0, Roll=0, Pitch=0, Yaw=0;
    float Distance=0, Tilt=0, Slip=0, Impact=0;
    float ManualSeconds=0, LipSpeed=0;
    bool Bunny=false, Bowl=false;
    int32 Turns() const { return Rolls+Backflips+Frontflips+Spins; }
};

// One tracker per racer. Angles are integrated in the moving vehicle frame
// to avoid the wrapping and axis changes of Euler angles.
struct FTricks : FTrickFlight
{
    int32 Score=0, Last=0, Chain=0, Best=0, Completed=0;
    int32 Hops=0, Returns=0, Manuals=0;
    float LongestManual=0;
    float Notice=0;
    bool Active=false, BikeMode=false;
    void Step(const FState& S,const FControls& Applied,double Collision,float Dt,bool Bicycle=false);
    void Reset(bool ClearScore=true);

private:
    FTrickFlight Banked;
    FQuat Previous=FQuat::Identity;
    FVector Launch=FVector::ZeroVector, Position=FVector::ZeroVector, Velocity=FVector::ZeroVector;
    FVector Rotation=FVector::ZeroVector;
    float Contact=0, Grace=0, Rise=0, ComboTime=0;
    float Balance=0, BalanceDistance=0, FrontDrop=0, Charge=0;
    bool Ready=false, Guided=false, Intent=false;
    void Ride(const FState& S,bool Dry,bool Flight,double Collision,float Dt);
    void Bank(float Points,bool Clean);
    void Rotate(const FQuat& Q);
    void Finish(bool Failed);
};
void DrawTricks(FSession& Game,AODHUD& HUD,UCanvas* Canvas);
}
