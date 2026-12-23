#pragma once

#include "VehicleDesign.h"
#include "VehicleService.h"
#include "VehicleTyreShape.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

namespace OD::Coachwork::BoxStop {
// Pit-only geometry. Keep the driver's rim design, sidewall, tread and exact
// axle dimensions on the incoming set. All timing is a function of service
// progress so a replay seek and a remote seat see the same wheel positions.
struct FWorkshop
{
    using FMeshRef=TWeakObjectPtr<UProceduralMeshComponent>;
    TArray<FMeshRef> Spare;
    FMeshRef Brakes;
    int32 Compound=-1;
    FTyreSet Fresh;

    void Clear()
    {
        for (const auto& Ref:Spare) if (auto* C=Ref.Get()) C->DestroyComponent();
        Spare.Reset();
        if (auto* C=Brakes.Get()) C->DestroyComponent();
        Brakes.Reset();
    }

    static UProceduralMeshComponent* Component(UProceduralMeshComponent* Template)
    {
        auto* C=NewObject<UProceduralMeshComponent>(Template->GetOwner());
        C->SetMobility(EComponentMobility::Movable);
        C->SetupAttachment(Template->GetAttachParent());
        C->SetCanEverAffectNavigation(false);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetGenerateOverlapEvents(false);
        return C;
    }

    void Prepare(const TArray<FMeshRef>& Parts,const TArray<FTransform>& Binds,const TArray<int32>& Channels,
        double Progress,int32 Incoming)
    {
        const bool Refit=Incoming!=Compound;
        if (Refit)
        {
            Compound=Incoming;
            Fresh.Fit(Incoming);
        }
        if (Progress<=.055||Progress>=.912)
        {
            if (!Spare.IsEmpty()) Clear();
            return;
        }
        const auto Marks=Tyre::Markings(Fresh,0);
        if (Spare.IsEmpty())
        {
            Spare.SetNum(Parts.Num());
            FMesh Rotor;
            for (int32 I=0;I<Parts.Num();I++)
            {
                if (Channels[I]<RimFL||Channels[I]>RimRR) continue;
                auto* Source=Parts[I].Get();
                if (!Source) continue;
                Hub(Rotor,Binds[I].GetTranslation()*.01);
                auto* C=Component(Source);
                for (int32 K=0;K<Source->GetNumSections();K++)
                {
                    if (const auto* Section=Source->GetProcMeshSection(K))
                    {
                        C->SetProcMeshSection(K,*Section);
                        C->SetMaterial(K,Source->GetMaterial(K));
                    }
                }
                C->SetRelativeTransform(Binds[I]);
                C->RegisterComponent();
                C->SetCustomPrimitiveDataVector4f(4,Marks);
                Spare[I]=C;
            }
            if (!Rotor.Sections.IsEmpty()&&Parts[0].IsValid())
            {
                auto* C=Component(Parts[0].Get());
                int32 Index=0;
                for (auto& Pair:Rotor.Sections)
                {
                    C->SetProcMeshSection(Index,Pair.Value);
                    C->SetMaterial(Index++,Material(Pair.Key));
                }
                C->SetVisibility(false);
                C->RegisterComponent();
                Brakes=C;
            }
        }
        else if (Refit)
        {
            for (const auto& Ref:Spare) if (auto* C=Ref.Get()) C->SetCustomPrimitiveDataVector4f(4,Marks);
        }
        if (auto* C=Brakes.Get())
        {
            const bool Bare=Progress>.337&&Progress<.663;
            if (Bare!=C->IsVisible()) C->SetVisibility(Bare);
        }
    }

    void Exchange(int32 Part,FTransform& Wheel,double Progress,double Lift,double Radius,double Spin)
    {
        if (Spare.IsEmpty()) return;
        if (auto* C=Spare[Part].Get())
        {
            C->SetRelativeTransform(Transfer(Wheel,Progress,Lift,true,Radius,Spin));
            Wheel=Transfer(Wheel,Progress,Lift,false,Radius,Spin);
        }
    }
};
}
