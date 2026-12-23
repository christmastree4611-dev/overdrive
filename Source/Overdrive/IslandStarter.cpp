#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::StartBoard(FVector Origin,int32 Venue)
{
    if(!Owner) return;
    const FColor Body=RGB(0x13202B),Rim=RGB(0x39474D),Lens=RGB(0x1B2A32);
    const FColor Red=RGB(0xFF3426),Green=RGB(0x26FF80);
    Box(Origin,FVector(1.58,8.94,1.86),Body,EMat::Metal,FVector::ForwardVector,true);
    for(double Direction:{-1.,1.})
        for(int32 K=0;K<5;++K)
        {
            const FVector F=FVector::ForwardVector*Direction;
            const FVector Base=Origin+F*.81+FVector::RightVector*(1.46*(K-2));
            Pole(Base,Base+F*.21,.611,.563,Rim,16);
            Pole(Base+F*.21,Base+F*.242,.542,.01,Lens,16);
            Detail=24;
            PropKey=Venue*6+K;
            Pole(Base+F*.247,Base+F*.301,.527,.01,Red,16,EMat::Lamp);
            PropKey=Venue*6+5;
            Pole(Base+F*.247,Base+F*.301,.527,.01,Green,16,EMat::Lamp);
            Detail=0;
        }
    PropKey=0;
}
}

namespace OD
{
void FIsland::SetStartLights(float Count,bool Race)
{
    if(!Data) return;
    const int32 Phase=!Race?0:Count<=0.f?6:FMath::Clamp(6-FMath::CeilToInt(Count/.6f),0,5);
    if(Phase==Data->StartPhase) return;
    Data->StartPhase=Phase;
    for(int32 I=0;I<12;++I)
    {
        const bool On=Phase==6?I%6==5:I%6<Phase;
        if(auto* Mesh=Data->StartLights[I].Get())
            if(Mesh->IsVisible()!=On) Mesh->SetVisibility(On);
    }
}
}
