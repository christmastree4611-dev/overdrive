#pragma once
#include "CoreMinimal.h"
#include "Materials/MaterialInterface.h"

namespace OD {
enum class EMat : uint8 { Matte, Gloss, Metal, Glass, Lamp, Neon, Rubber, Water, Road, Sky, Unlit,
    CoatMetal, CoatSatin, CoatPearl, CoatChrome, Laminate,
    Timber, Slate, Masonry, Paper, Blossom, Crown };
UMaterialInterface* Material(EMat Type);
}
