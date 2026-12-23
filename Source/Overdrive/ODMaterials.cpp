#include "ODMaterials.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
namespace OD {
UMaterialInterface* Material(EMat Type) {
    static const TCHAR* Names[]={TEXT("Matte"),TEXT("Gloss"),TEXT("Metal"),TEXT("Glass"),TEXT("Lamp"),TEXT("Neon"),TEXT("Rubber"),TEXT("Water"),TEXT("Road"),TEXT("Sky"),TEXT("Unlit"),
        TEXT("CoatMetal"),TEXT("CoatSatin"),TEXT("CoatPearl"),TEXT("CoatChrome"),TEXT("Laminate"),
        TEXT("Timber"),TEXT("Slate"),TEXT("Masonry"),TEXT("Paper"),TEXT("Blossom"),TEXT("Crown")};
    static_assert(UE_ARRAY_COUNT(Names)==static_cast<int32>(EMat::Crown)+1);
    static TWeakObjectPtr<UMaterialInterface> Cache[UE_ARRAY_COUNT(Names)];
    auto& Slot=Cache[(int32)Type];
    if (!Slot.IsValid()) {
        FString Path=FString::Printf(TEXT("/Game/Materials/M_%s.M_%s"),Names[(int32)Type],Names[(int32)Type]);
        Slot=LoadObject<UMaterialInterface>(nullptr,*Path);
        if (!Slot.IsValid() && Type==EMat::Laminate) Slot=Material(EMat::Glass);
        if (!Slot.IsValid() && Type>=EMat::Timber) Slot=Material(Type==EMat::Paper?EMat::Lamp:EMat::Matte);
        if (!Slot.IsValid() && Type>=EMat::CoatMetal && Type<=EMat::CoatChrome) {
            Slot=Material(Type==EMat::CoatChrome||Type==EMat::CoatMetal?EMat::Metal:Type==EMat::CoatSatin?EMat::Matte:EMat::Gloss);
        }
        if (!Slot.IsValid()) Slot=UMaterial::GetDefaultMaterial(MD_Surface);
    }
    return Slot.Get();
}
}
