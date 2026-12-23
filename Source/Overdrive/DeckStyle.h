#pragma once
#include "DriveTypes.h"
class FJsonObject;
namespace OD {
// Zero-valued choices leave pre-existing courses exactly as authored.
struct FDeckStyle {
    uint8 Material=0,Edge=0,Neon=0;
    uint8 Gravity=0,Magnet=100; // Percentage of normal. Gravity 0 uses the component's preset.
    static constexpr int Finishes=8,Barriers=6;
    static const TCHAR* MaterialName(int Index);
    static const TCHAR* EdgeName(int Index);
    ESurface Surface()const {
        constexpr ESurface Values[]={ESurface::Stunt,ESurface::Asphalt,ESurface::Dirt,ESurface::Gravel,
            ESurface::Sand,ESurface::Snow,ESurface::Ice,ESurface::Grass};
        return Values[Material%Finishes];
    }
    bool HasRail(double Side) const {return Edge!=2&&(Edge!=4||Side<0)&&(Edge!=5||Side>0);}
    bool Read(const TSharedPtr<FJsonObject>& Source);
    void Write(const TSharedPtr<FJsonObject>& Dest)const;
};
}
