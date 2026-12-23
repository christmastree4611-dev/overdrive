#pragma once
#include "CoreMinimal.h"
class FJsonObject;
namespace OD {
enum class EProp : uint8 { Arch, Beacon, Flags, Arrow, Hoop, Box, Divider, Pendulum, Rotor, Jet, Boost, Brake, Refill, Repair, Bounce, Count };
struct FTrackProp {
    EProp Kind=EProp::Arch;
    uint8 Color=0;
    float Along=.5f,Side=0,Up=0,Scale=1,Yaw=0,Pitch=0,Roll=0,Rate=1,Phase=0;
    static const TCHAR* Type(EProp Prop);
    static const TCHAR* Tone(int Paint);
    static constexpr int Paints=8;
    FColor Tint() const;
    static bool Read(const TSharedPtr<FJsonObject>& Row,TArray<FTrackProp>& Items,double Unit=1.,double Degrees=1.,bool Flip=false);
    static void Write(const TSharedPtr<FJsonObject>& Row,const TArray<FTrackProp>& Items);
};
}
