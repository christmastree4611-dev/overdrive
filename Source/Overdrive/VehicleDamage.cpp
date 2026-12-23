#include "VehicleArt.h"
#include "VehicleDesign.h"
#include "VehicleDamageGeometry.h"
#include "VehicleWheelDamage.h"
#include "VehicleTornPanel.h"
#include "GameFramework/Actor.h"

namespace OD {
using namespace Coachwork;

struct FPanelWear
{
    // The bonnet and boot each rotate about their actual inboard edge,
    // including on short-wheelbase cars. The spring represents the remaining
    // hinge resistance. A crushed latch allows the leading edge to lift.
    struct FLatch
    {
        TWeakObjectPtr<UProceduralMeshComponent> Unit;
        P Hinge=O;
        double Sign=1.,Angle=0.,Rate=0.,Slack=0.,Phase=0.;
        void Bind(UProceduralMeshComponent* C,bool Front)
        {
            Unit=C;
            Sign=Front?1.:-1.;
            double Best=1.e8;
            for (int32 I=0;I<C->GetNumSections();I++)
            {
                const auto* Mesh=C->GetProcMeshSection(I);
                if (!Mesh) continue;
                for (const auto& Vertex:Mesh->ProcVertexBuffer)
                {
                    const P Q=Vertex.Position;
                    const double Score=Sign*Q.X+.1*FMath::Abs(Q.Y)-.01*Q.Z;
                    if (Score<Best) {Best=Score;Hinge=P(Q.X,0.,Q.Z);}
                }
            }
        }
        void Step(const FState& S,float Dt,double Ride)
        {
            auto* C=Unit.Get();
            if (!C) return;
            const int Offset=Sign>0?0:2;
            const double A=S.Bend(Offset),B=S.Bend(Offset+1);
            const double Open=Ease((FMath::Max(A,B)+.28*FMath::Min(A,B)-.32)/.61);
            const double Wind=Sat(S.Speed*S.Speed/1444.);
            const double Gravity=S.Rot.GetUpVector().Z;
            Rate+=FMath::Max(0.,Open-Slack)*6.;
            Slack=Open;
            if (Open<=0.) Angle=Rate=0.;
            else for (double Left=FMath::Min(.1,double(Dt));Left>.00001;)
            {
                const double H=FMath::Min(Left,1./120.);
                Left-=H;
                Phase+=H*(9.+S.Speed*.47);
                const double Lift=(Sign>0?.24+.32*Wind:.64-.19*Wind)+.23*(1.-Gravity);
                const double Target=Open*(Lift+.084*Wind*FMath::Sin(Phase));
                Rate+=H*(89.*(Target-Angle)-7.1*Rate);
                Angle=FMath::Clamp(Angle+Rate*H,0.,Open*(Sign>0?.76:1.12));
            }
            const FQuat Rotation(Y,-Sign*Angle);
            C->SetRelativeTransform(FTransform(Rotation,Hinge-Rotation.RotateVector(Hinge)+Z*(Ride*100.)));
        }
    } Lids[2];
    // These pieces attach beside the body, never to an animated wheel or a
    // cockpit-only mesh. They are instantiated only after a tear.
    struct FLooseEnd
    {
        Damage::FTornStrip Strip;
        TWeakObjectPtr<UProceduralMeshComponent> Unit;
        void Clear()
        {
            if (auto* C=Unit.Get()) C->DestroyComponent();
            Unit.Reset();
            Strip={};
        }
        void Step(const FState& S,float Dt,double Ride)
        {
            if (auto* C=Unit.Get())
            {
                Strip.Advance(S,Dt);
                C->SetRelativeTransform(Strip.Pose(Ride));
            }
        }
        void Rebuild(const Damage::FStripSearch& Search,FMesh& Backing,UProceduralMeshComponent* Root,double Ride)
        {
            FMesh Loose;
            if (!Root||!Search.Build(Loose,Backing,Strip)) { Clear(); return; }
            const auto* Surface=Loose.Sections.Find(EMat::Gloss);
            if (!Surface) { Clear(); return; }
            auto* C=Unit.Get();
            if (!C)
            {
                C=NewObject<UProceduralMeshComponent>(Root->GetOwner());
                C->SetMobility(EComponentMobility::Movable);
                C->SetupAttachment(Root->GetAttachParent());
                C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                C->SetGenerateOverlapEvents(false);
                C->SetCanEverAffectNavigation(false);
                C->SetCastShadow(false);
                C->SetMaterial(0,Material(EMat::Gloss));
                Unit=C;
            }
            C->SetRelativeTransform(Strip.Pose(Ride));
            C->SetProcMeshSection(0,*Surface);
            if (!C->IsRegistered()) C->RegisterComponent();
        }
    } Ends[2];
    Damage::FShape Shape;
    TArray<Damage::FSheet> Sheets;
    TArray<Damage::FTyreSheet> Tyres;
    float Corners[4]{};
    TWeakObjectPtr<UProceduralMeshComponent> Overlay;
    float Applied=0,Time=.36f;
    FPanelWear(P Size,bool HasGlass):Shape(Size,HasGlass){}
};

void FVehicleArt::RepairVisuals()
{
    if (!Wear) return;
    for (auto& End:Wear->Ends) End.Clear();
    if (auto* C=Wear->Overlay.Get()) C->DestroyComponent();
    Wear.Reset();
}

void FVehicleArt::UpdateWear(const FState& S,float Dt)
{
    const P Delta=PreviousVelocity-S.Vel;
    PreviousVelocity=S.Vel;
    const float Level=FMath::Clamp(S.Damage,0.f,1.f);
    if (!CanDent || Parts.IsEmpty() || (!Wear&&Level<.004f))
    {
        PendingImpacts.Reset();
        return;
    }
    if (!Wear)
    {
        // Store only the rest vertices of affected shell parts, on the first
        // actual impact. Wheels, riders, control surfaces and the HUD stay live.
        Wear=MakeShared<FPanelWear>(DamageSize,Kind!=EKind::Bike);
        UMaterialInterface* Window=Material(EMat::Glass);
        UMaterialInterface* Laminate=Material(EMat::Laminate);
        UMaterialInterface* Lamp=Material(EMat::Lamp);
        UMaterialInterface* Neon=Material(EMat::Neon);
        UMaterialInterface* Gloss=Material(EMat::Gloss);
        for (int32 Id=0;Id<Parts.Num();Id++)
        {
            const int32 Channel=Channels[Id];
            if (Channel!=Body&&Channel!=Outside&&Channel!=BrakeLamp&&Channel!=Headlamps&&
                Channel!=ReverseLamp&&Channel!=DoorLens&&!IsLid(Channel)) continue;
            auto* C=Parts[Id].Get();
            if (!C) continue;
            if (IsLid(Channel)) Wear->Lids[Channel==HoodLid?0:1].Bind(C,Channel==HoodLid);
            for (int32 Index=0;Index<C->GetNumSections();Index++)
            {
                const auto* Mesh=C->GetProcMeshSection(Index);
                auto* Coat=C->GetMaterial(Index);
                if (!Mesh||!Coat||Mesh->ProcVertexBuffer.IsEmpty()) continue;
                const bool Pane=Coat==Window||Coat==Laminate;
                if (Channel==Outside&&(!Pane||Kind==EKind::Bike)) continue;
                auto& Sheet=Wear->Sheets.AddDefaulted_GetRef();
                Sheet.Part=Id;
                Sheet.Material=Index;
                Sheet.Glass=Pane&&Channel==Outside;
                Sheet.Lid=IsLid(Channel);
                Sheet.Lamp=Coat==Lamp||Coat==Neon||Channel==Headlamps;
                Sheet.Paint=Coat==Gloss||Coat->GetName().StartsWith(TEXT("M_Coat"));
                Sheet.Keep(*Mesh);
            }
        }
    }
    for (auto& End:Wear->Ends) End.Step(S,Dt,SpringOffset);
    for (auto& Lid:Wear->Lids) Lid.Step(S,Dt,SpringOffset);
    Wear->Time+=Dt;
    const float Difference=Level-Wear->Applied;
    double Force=0.;
    P CornerBias=O;
    bool CornerChange=false;
    for (int I=0;I<4;I++)
    {
        const double Added=S.CornerDamage[I]-Wear->Corners[I];
        if (FMath::Abs(Added)<.0001) continue;
        CornerChange=true;
        if (Added<=0.) continue;
        Force+=Added;
        CornerBias+=P(I<2?1.:-1.,I%2?1.:-1.,0.)*Added;
    }
    if (FMath::Abs(Difference)<.0001f&&!CornerChange)
    {
        PendingImpacts.Reset();
        return;
    }
    if ((Difference>0||Force>0.) && (Wear->Time<.118f || (Difference<.028f&&Wear->Time<.334f))) return;
    if (CornerChange)
    {
        TArray<P> Points;
        for (int32 Id=0;Id<Parts.Num();Id++)
        {
            const int32 Channel=Channels[Id];
            if (Channel<RimFL||Channel>RimRR) continue;
            const int Corner=Damage::Corner(Channel-RimFL,IsSidecar);
            if (FMath::Abs(S.CornerDamage[Corner]-Wear->Corners[Corner])<.0001f) continue;
            auto* C=Parts[Id].Get();
            if (!C) continue;
            const double Radius=Binds[Id].GetTranslation().Z;
            if (S.Bend(Corner)>0.&&!Wear->Tyres.ContainsByPredicate(
                [Id](const Damage::FTyreSheet& Item){return Item.Part==Id;}))
            {
                for (int32 Index=0;Index<C->GetNumSections();Index++)
                {
                    const auto* Mesh=C->GetProcMeshSection(Index);
                    Damage::FTyreSheet Sheet;
                    if (!Mesh||!Sheet.Keep(*Mesh,Radius)) continue;
                    Sheet.Part=Id;
                    Sheet.Section=Index;
                    Wear->Tyres.Add(MoveTemp(Sheet));
                }
            }
            for (const auto& Tyre:Wear->Tyres)
            {
                if (Tyre.Part!=Id) continue;
                Tyre.Reshape(Points,Radius,S.RadiusScale(Corner,Pneumatic),PedalCycle);
                C->UpdateMeshSection(Tyre.Section,Points,{},{},{},{});
            }
        }
        for (int I=0;I<4;I++) Wear->Corners[I]=S.CornerDamage[I];
    }
    auto& Shape=Wear->Shape;
    const double AddedDamage=Difference>0.?double(Difference):FMath::Min(Force/2.8,.24);
    if (Difference<0)
    {
        Shape.Repair(Level/FMath::Max(Wear->Applied,.0001f));
    }
    else if (!PendingImpacts.IsEmpty())
    {
        double Total=0.;
        for (const auto& Pair:PendingImpacts) Total+=Pair.Value;
        for (const auto& Pair:PendingImpacts)
        {
            const double Scale=Pair.Value/FMath::Max(.0001,Total);
            Shape.Strike(Pair.Key,Scale*AddedDamage);
        }
    }
    else if (Force>.0001&&CornerBias.SizeSquared()>Force*Force*.032)
    {
        // A remote snapshot or a replay may carry no contact manifold.
        // Use the suspension damage split to preserve which corner was hit.
        P Where=DamageSize*CornerBias/Force;
        Where.Y*=.837;
        Where.Z=DamageSize.Z*.374;
        Shape.Strike(Where,AddedDamage);
    }
    else
    {
        // Touchdowns, network deltas and indirect impacts can arrive without
        // a contact manifold. Use the lost velocity in local body axes.
        const P Impulse=S.Rot.UnrotateVector(Delta);
        P Where=O;
        if (S.CrashTime>0&&S.Rot.GetUpVector().Z<.193)
        {
            Where=P(DamageSize.X*.133,0,DamageSize.Z);
        }
        else
        {
            const P Travel=Impulse.SizeSquared()>.13?Impulse:S.Rot.UnrotateVector(S.Vel);
            const double Reach=FMath::Max3(.001,FMath::Abs(Travel.X)/DamageSize.X,FMath::Abs(Travel.Y)/DamageSize.Y);
            Where=P(Travel.X/Reach,Travel.Y/Reach,DamageSize.Z*.393);
            if (Where.Size2D()<.01) Where.X=DamageSize.X;
        }
        Shape.Strike(Where,AddedDamage);
    }
    PendingImpacts.Reset();
    Wear->Time=0;
    Wear->Applied=Level;
    Damage::FSurface Result;
    Damage::FStripSearch Searches[2];
    const bool Road=Kind==EKind::Car||Kind==EKind::Amphibian;
    if (Road)
    {
        Searches[0].Begin(Shape,true);
        Searches[1].Begin(Shape,false);
    }
    TArray<Damage::FPanel> Panels;
    for (auto& Sheet:Wear->Sheets)
    {
        auto* C=Parts[Sheet.Part].Get();
        if (!C) continue;
        const auto* Mesh=C->GetProcMeshSection(Sheet.Material);
        if (!Mesh) continue;
        const P Origin=Binds[Sheet.Part].GetTranslation()*.01;
        if (!Shape.Deform(Sheet,*Mesh,Origin,Result,Panels)) continue;
        if (Road&&Sheet.Paint&&!Sheet.Lid) for (auto& Search:Searches) Search.Collect(Sheet,*Mesh,Result,Origin);
        C->UpdateMeshSection(Sheet.Material,Result.Positions,Result.Normals,{},Result.Colors,{});
    }
    FMesh Cracks;
    Shape.Fracture(Cracks,Panels);
    if (Road) for (int I=0;I<2;I++) Wear->Ends[I].Rebuild(Searches[I],Cracks,Parts[0].Get(),SpringOffset);
    if (const auto* Surface=Cracks.Sections.Find(EMat::Glass))
    {
        auto* Overlay=Wear->Overlay.Get();
        if (!Overlay&&Parts[0].IsValid())
        {
            auto* Root=Parts[0].Get();
            Overlay=NewObject<UProceduralMeshComponent>(Root->GetOwner());
            Overlay->SetMobility(EComponentMobility::Movable);
            Overlay->SetupAttachment(Root->GetAttachParent());
            Overlay->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Overlay->SetGenerateOverlapEvents(false);
            Overlay->SetCanEverAffectNavigation(false);
            Overlay->SetCastShadow(false);
            Overlay->SetRelativeLocation(Z*(SpringOffset*100.));
            Overlay->SetMaterial(0,Material(EMat::Glass));
            Overlay->RegisterComponent();
            Wear->Overlay=Overlay;
        }
        if (Overlay) Overlay->SetProcMeshSection(0,*Surface);
    }
    else if (auto* Overlay=Wear->Overlay.Get()) Overlay->ClearAllMeshSections();
    if (Level<.0001f) RepairVisuals();
}
}
