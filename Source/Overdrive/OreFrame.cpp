#include "OreFrame.h"
#include "IslandPrivate.h"

namespace OD {
void FIsland::CaptureOre(FOreFrame& Frame)const {
    check(QuarryActive());
    for(int I=0;I<FQuarry::Count;++I) {
        const auto& Ore=Data->Quarry.Loads[I];
        const auto Local=Ore.P-FQuarry::Center();
        auto Pack=[](double V){return int16(FMath::Clamp(FMath::RoundToInt(V),-32767,32767));};
        const auto Q=Ore.Q;
        Frame.Stones[I]={Pack(Local.X*100.),Pack(Local.Y*100.),Pack(Local.Z*100.),
            Pack(Q.X*32767.),Pack(Q.Y*32767.),Pack(Q.Z*32767.),Pack(Q.W*32767.),
            Pack(Ore.Delivered?FMath::Min(1000.,Ore.Age*1000.):-1.)};
    }
}
void FIsland::PlaybackOre(const FOreFrame& A,const FOreFrame& B,float U) {
    if(!QuarryActive())ResetQuarry(1371,true);
    if(!Data)return;
    auto& Yard=Data->Quarry;
    Yard.Score=0;
    for(int I=0;I<FQuarry::Count;++I) {
        const auto& X=A.Stones[I];const auto& Y=B.Stones[I];
        auto& Ore=Yard.Loads[I];
        Ore.P=FMath::Lerp(X.Point(),Y.Point(),U);
        Ore.Q=FQuat::Slerp(X.Rot(),Y.Rot(),U);
        Ore.Delivered=(U<.5f?X:Y).Age>=0;
        Ore.Age=FMath::Max(0.,FMath::Lerp(double(X.Age),double(Y.Age),double(U))*.001);
        Yard.Score+=Ore.Delivered;
    }
    Yard.Dirty=true;
}
}
