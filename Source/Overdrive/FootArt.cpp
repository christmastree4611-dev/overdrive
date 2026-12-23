#include "Foot.h"
#include "CombatPrivate.h"
#include "PilotRig.h"
#include "Session.h"
#include "Geo.h"

namespace OD
{
struct FFootRig
{
    TWeakObjectPtr<AActor> Root;
    TWeakObjectPtr<UProceduralMeshComponent> Bones[RacingSuit::Parts];
    FPilotLook Style;
    FVector PreviousVelocity=FVector::ZeroVector;
    double PreviousYaw=0.,PitchLoad=0.,RollLoad=0.,Turn=0.,Wet=0.;
    bool HasMotion=false;

    void Build(FSession& Game,const FPilotLook& Look)
    {
        Style=Look;
        Root=Game.Anchor();
        if (!Root.IsValid()) return;
        Coachwork::FMesh Meshes[RacingSuit::Parts];
        RacingSuit::BuildSuit(Meshes,Look);
        for (int I=0;I<RacingSuit::Parts;I++)
        {
            auto* Mesh=Surface(Root.Get());
            int Index=0;
            for (const auto& Pair:Meshes[I].Sections)
            {
                if (Pair.Value.ProcIndexBuffer.IsEmpty()) continue;
                Mesh->SetProcMeshSection(Index,Pair.Value);
                Mesh->SetMaterial(Index++,Material(Pair.Key));
            }
            Bones[I]=Mesh;
        }
    }
    void Apply(const RacingSuit::FSample& Sample)
    {
        RacingSuit::FPose Pose;
        Pose.Evaluate(Sample);
        for (int I=0;I<RacingSuit::Parts;I++)
            if (auto* Mesh=Bones[I].Get()) Mesh->SetRelativeTransform(Pose.Bone[I]);
    }
    void FilterMotion(const FFoot& State,FQuat Facing,double Dt)
    {
        if (!HasMotion||Dt>.35)
        {
            HasMotion=true;
            PreviousVelocity=State.Vel;
            PreviousYaw=State.Yaw;
            Wet=State.Swimming?1.:0.;
            Turn=PitchLoad=RollLoad=0.;
        }
        const double Blend=1.-FMath::Exp(-13.*FMath::Max(0.,Dt));
        const double Step=FMath::Max(Dt,.002);
        const FVector Load=Facing.UnrotateVector(State.Vel-PreviousVelocity)/Step;
        const double Rate=FMath::FindDeltaAngleDegrees(PreviousYaw,double(State.Yaw))/Step;
        Turn=FMath::Lerp(Turn,FMath::Clamp(Rate*.004,-1.,1.),Blend);
        PitchLoad=FMath::Lerp(PitchLoad,FMath::Clamp(Load.X*.042,-1.,1.),Blend);
        RollLoad=FMath::Lerp(RollLoad,FMath::Clamp(Load.Y*.059,-1.,1.),Blend);
        Wet=State.Seated?0.:FMath::Lerp(Wet,State.Swimming?1.:0.,Blend);
        PreviousVelocity=State.Vel;
        PreviousYaw=State.Yaw;
    }
};

void FFoot::Clear()
{
    if (Rig&&Rig->Root.IsValid()) Rig->Root->Destroy();
    *this=FFoot();
}

void FFoot::Render(FSession& Game,FRacer& Driver,float Dt)
{
    if (Game.Headless) return;
    Driver.Art.Occupied(!Active);
    if (!Active) return;
    const FPilotLook Look=Driver.Art.DriverLook();
    if (!Rig||!Rig->Root.IsValid()||!(Rig->Style==Look))
    {
        if (Rig&&Rig->Root.IsValid()) Rig->Root->Destroy();
        Rig=MakeShared<FFootRig>();
        Rig->Build(Game,Look);
        if (!Rig->Root.IsValid()) return;
    }
    const FQuat Facing=FRotator(0,Yaw,0).Quaternion();
    Rig->Root->SetActorLocationAndRotation(Pos*100.,Facing);
    Rig->FilterMotion(*this,Facing,Dt);
    RacingSuit::FSample Sample;
    Sample.Time=Game.Total;
    Sample.Glance=Seated?11.*FMath::Sin(Game.Total*.47):FMath::Clamp(FMath::FindDeltaAngleDegrees(Yaw,Heading),-49.f,49.f);
    Sample.Seated=Seated;
    if (Seated)
    {
        Rig->Apply(Sample);
        return;
    }
    Sample.Floor=Facing.UnrotateVector(Support);
    Sample.Travel=Facing.UnrotateVector(Vel).GetSafeNormal2D(.0001,FVector::ForwardVector);
    Sample.Speed=Vel.Size2D();
    Sample.Phase=Phase;
    Sample.Wave=Stride;
    Sample.Pitch=Pitch;
    Sample.Crouch=Crouch;
    Sample.Landing=Landing;
    Sample.Leap=(Grounded||Swimming)?0.:FMath::Clamp(double(Air)*7.,0.,1.);
    Sample.Lift=FMath::Clamp(Vel.Z*.141,-1.,1.);
    Sample.Grounded=Grounded;
    Sample.Wet=Rig->Wet;
    Sample.PitchLoad=Rig->PitchLoad;
    Sample.RollLoad=Rig->RollLoad;
    Sample.TurnRate=Rig->Turn;
    Sample.Exhausted=FMath::Clamp(1.-Stamina,0.,1.);
    if (Hands.Slot>=0&&!Swimming)
    {
        Sample.Aim=Hands.Raised;
        Sample.Recoil=Hands.Kick;
        const bool Twin=Arsenal::FHandFrame::Twin(Hands.Slot);
        for (int I=0;I<2;I++)
        {
            if (!I&&!Twin&&Arsenal::FHandFrame::Single(Hands.Slot)) continue;
            const auto Aim=Arsenal::Carry(*this,Hands.Slot,Twin&&!I?-1:1,Hands.Direction);
            auto& Palm=Sample.Palms[I];
            const bool SupportHand=!I&&!Twin;
            const auto At=SupportHand?Aim.Local(.163-.095*Hands.Reload,-.079,-.09*Hands.Reload):Aim.Grip;
            Palm.Attached=true;
            Palm.Grip=Facing.UnrotateVector(At-Pos);
            Palm.Frame=Facing.Inverse()*Aim.Q;
            if (SupportHand) Palm.Frame=Palm.Frame*FQuat(FVector::ForwardVector,-.561);
        }
    }
    Rig->Apply(Sample);
}
}
