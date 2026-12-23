#pragma once
#include "CoreMinimal.h"

namespace OD::RoomMenu {
// Negative IDs are outside the menu row range and the shared footer buttons.
constexpr int Paste=-14,Erase=-15,FirstKey=-20,Columns=8;
constexpr TCHAR Keys[]=TEXT("ABCDEFGHJKLMNPQRSTUVWXYZ23456789");
constexpr int Count=UE_ARRAY_COUNT(Keys)-1;
static_assert(Count==32);
inline bool IsKey(int Id){return Id<=FirstKey&&Id>FirstKey-Count;}
inline FString Format(const FString& Raw) {
    return Raw.Len()<=4?Raw:Raw.Left(4)+TEXT("-")+Raw.Mid(4);
}
}
