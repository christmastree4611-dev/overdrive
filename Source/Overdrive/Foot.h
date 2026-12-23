#pragma once
#include "CoreMinimal.h"

class AODHUD;
class UCanvas;

namespace OD
{
struct FSession;
struct FRacer;
struct FFootRig;

struct FCarried
{
    int32 Slot=-1;
    FVector Direction=FVector::ForwardVector;
    float Raised=0, Reload=0, Kick=0, Spin=0;
    bool Aim=false, Trigger=false;
};

// One pedestrian and one parked vehicle per driver. Pos is the contact point
// between the boots on land and the waterline under the shoulders while afloat.
struct FFoot
{
    FVector Pos=FVector::ZeroVector, Vel=FVector::ZeroVector;
    float Yaw=0, Heading=0, Pitch=-9; // degrees, body and camera aim
    float Phase=0, Landing=0, Stride=0, Stamina=1, Crouch=0;
    bool Active=false, Grounded=false, Swimming=false, Sprint=false, Seated=false;
    FCarried Hands;
    bool Read(FSession& Game,float Dt);
    void Step(FSession& Game,FRacer& Driver,float Dt);
    void Camera(FSession& Game,float Dt);
    void Draw(FSession& Game,AODHUD& HUD,UCanvas* Canvas);
    void Render(FSession& Game,FRacer& Driver,float Dt);
    void Clear();
    bool CanEnter(const FRacer& Driver) const;
    bool Exit(FSession& Game,FRacer& Driver);
    bool Enter(FSession& Game,FRacer& Driver);
    bool UsingPad() const {return Pad;}

    // Camera-relative input. Fixed steps consume buffered button presses.
    float Ahead=0, Side=0, Jump=0;
    bool Fast=false, Duck=false, Walk=false;

private:
    TSharedPtr<FFootRig> Rig;
    FVector Support=FVector::UpVector;
    float Grace=0, Hold=0, Recovery=0, Air=0, Idle=0;
    float Distance=4.2f, Bob=0, ViewY=0;
    bool Tired=false, Pad=false;
    void Park(FRacer& Driver) const;
};
}
