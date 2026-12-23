#include "IslandPrivate.h"
#include "Components/SpotLightComponent.h"

namespace OD
{
using namespace Aurora;

void FIslandData::StreetLight(FVector Point,FColor Hue,float Candela,float Reach,int32 Prop,bool Indoor)
{
    const int32 ID=LightSources.Add({Point,Hue,Candela,Reach,Prop,Indoor});
    Index.FindOrAdd(Bucket(Point.X,Point.Y)).Lights.Add(ID);
}

void FIslandData::CreateLamps(AActor* Owner)
{
    for(int32 I=0;I<9;++I)
    {
        USpotLightComponent* Spot=NewObject<USpotLightComponent>(Owner);
        Spot->SetupAttachment(Owner->GetRootComponent());
        Spot->SetMobility(EComponentMobility::Movable);
        Spot->SetAbsolute(true,true,true);
        Spot->SetWorldRotation(FRotator(-90.,0.,0.));
        Spot->SetVisibility(false);
        Spot->SetCastShadows(false);
        Spot->SetAffectTranslucentLighting(false);
        Spot->SetVolumetricScatteringIntensity(0.f);
        Spot->SetIntensityUnits(ELightUnits::Candelas);
        Spot->SetSourceRadius(27.f);
        Spot->SetSoftSourceRadius(34.f);
        Spot->SetInnerConeAngle(29.f);
        Spot->SetOuterConeAngle(67.f);
        Spot->RegisterComponent();
        LampPool.Add({Spot,INDEX_NONE});
    }
}

void FIslandData::ReleaseLamps()
{
    for(const FLampSlot& Slot:LampPool) if(Slot.Spot.IsValid()) Slot.Spot->DestroyComponent();
    LampPool.Reset();
}

void FIslandData::LightStreets(FVector ViewPos,float Darkness)
{
    if(LampPool.IsEmpty()) return;
    const auto Interior=[](FVector P)
    {
        const bool Bore=P.X>2410.&&P.X<3070.&&FMath::Abs(P.Y+2401.)<68.&&P.Z<58.;
        const bool Ferry=P.X>3130.&&P.X<3290.&&P.Y>135.&&P.Y<590.&&P.Z<34.;
        const bool Pumps=FMath::Abs(P.X-2828.)<52.&&FMath::Abs(P.Y-1430.)<27.&&P.Z<14.;
        return Bore || Ferry || Pumps || FVector::DistSquared(P,FShowroom::Stand(1))<123.*123.;
    };
    const bool Enclosed=Interior(ViewPos);
    if(FMath::IsNearlyEqual(LastDarkness,Darkness,.01f))
    {
        if(Darkness<.03f && !Enclosed && !Interior(LastLightPos)) return;
        if(!bLightDirty&&FVector::DistSquared(ViewPos,LastLightPos)<12.) return;
    }
    bLightDirty=false;
    LastDarkness=Darkness;
    LastLightPos=ViewPos;
    struct FCandidate { int32 ID; double Distance; };
    TArray<FCandidate,TInlineAllocator<48>> Candidates;
    if(Darkness>=.03f||Enclosed)
    {
        const FIntPoint Min=Bucket(ViewPos.X-124.,ViewPos.Y-124.);
        const FIntPoint Max=Bucket(ViewPos.X+124.,ViewPos.Y+124.);
        for(int32 Y=Min.Y;Y<=Max.Y;++Y)
            for(int32 X=Min.X;X<=Max.X;++X)
            {
                const FCell* Cell=Index.Find(FIntPoint(X,Y));
                if(!Cell) continue;
                for(int32 ID:Cell->Lights)
                {
                    const auto& Source=LightSources[ID];
                    if(!Source.Indoor&&Darkness<.03f) continue;
                    const double Delta=FVector::DistSquared(Source.P,ViewPos);
                    if(Delta>=124.*124.) continue;
                    if(Source.Prop!=INDEX_NONE&&Loose[Source.Prop].Age>0.f) continue;
                    Candidates.Add({ID,FMath::Sqrt(Delta)});
                }
            }
        Candidates.Sort([](const FCandidate& A,const FCandidate& B){return A.Distance<B.Distance;});
    }

    // Retain occupied slots when two lamps swap distance order. Falloff keeps
    // the last selected lamp dim where the finite pool changes over.
    const int32 Count=FMath::Min(Candidates.Num(),LampPool.Num());
    const double Far=Count<Candidates.Num()?FMath::Max(56.,Candidates[Count].Distance):124.;
    for(FLampSlot& Slot:LampPool)
    {
        if(Slot.Source==INDEX_NONE) continue;
        bool Keep=false;
        for(int32 I=0;I<Count;++I)
            if(Slot.Source==Candidates[I].ID) { Keep=true; break; }
        if(!Keep)
        {
            if(Slot.Spot.IsValid()) Slot.Spot->SetVisibility(false);
            Slot.Source=INDEX_NONE;
        }
    }
    for(int32 I=0;I<Count;++I)
    {
        const int32 ID=Candidates[I].ID;
        const FLampSource& Source=LightSources[ID];
        FLampSlot* Slot=LampPool.FindByPredicate([&](const FLampSlot& Entry){return Entry.Source==ID;});
        if(!Slot) Slot=LampPool.FindByPredicate([](const FLampSlot& Entry){return Entry.Source==INDEX_NONE;});
        if(!Slot||!Slot->Spot.IsValid()) continue;
        USpotLightComponent* Spot=Slot->Spot.Get();
        if(Slot->Source!=ID)
        {
            Slot->Source=ID;
            Spot->SetWorldLocation(Source.P*100.);
            Spot->SetAttenuationRadius(Source.Reach*100.f);
            Spot->SetLightColor(FLinearColor::FromSRGBColor(Source.Hue));
            Spot->SetVisibility(true);
        }
        const float Fade=float(1.-Ramp(Far*.64,Far,Candidates[I].Distance));
        const float Brightness=Source.Indoor?1.f:Darkness*Darkness;
        Spot->SetIntensity(Source.Candela*Brightness*Fade);
    }
}
}
