#pragma once
#include "CoreMinimal.h"
#include "CombatNet.h"

class AODHUD;
class UCanvas;

namespace OD
{
struct FSession;
struct FCombatState;

// Owned by a session. Input is sampled once per frame, projectiles and
// inventory advance only on simulation ticks, presentation is read-only.
struct FCombat
{
    void Read(FSession& Game);
    void Step(FSession& Game,float Dt);
    void Draw(FSession& Game,AODHUD& HUD,UCanvas* Canvas);
    void Render(FSession& Game,float Dt);
    void Clear(FSession& Game);
    void ForgetDriver(int32 Leaving);
    bool WheelOpen() const { return bWheel; }
    bool Aiming() const { return bAim; }
    bool Scoping() const { return bAim&&bSniper; }
    bool Showing() const;

    FCombatCommand Command(const FSession& Game) const;
    void ReceiveCommand(FSession& Game,int32 Driver,const FCombatCommand& Input);
    FCombatPose Pose(const FSession& Game,int32 Driver) const;
    void ReceivePose(FSession& Game,int32 Local,const FCombatPose& Pose);
    bool Effects(FCombatEffects& Out);
    void ReceiveEffects(FSession& Game,const FCombatEffects& In);

private:
    TSharedPtr<FCombatState> State;
    bool bWheel=false, bAim=false, bSniper=false;
};
}
