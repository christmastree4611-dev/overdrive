#include "DeckStyle.h"
#include "Dom/JsonObject.h"
#include "TrackProps.h"

namespace OD {
const TCHAR* FDeckStyle::MaterialName(int Index) {
    static constexpr const TCHAR* Names[]={TEXT("Stunt"),TEXT("Asphalt"),TEXT("Dirt"),TEXT("Gravel"),TEXT("Sand"),TEXT("Snow"),TEXT("Ice"),TEXT("Grass")};
    static_assert(UE_ARRAY_COUNT(Names)==Finishes);
    return Names[Index%Finishes];
}
const TCHAR* FDeckStyle::EdgeName(int Index) {
    static constexpr const TCHAR* Names[]={TEXT("Auto"),TEXT("Both sides"),TEXT("Open"),TEXT("High walls"),TEXT("Left only"),TEXT("Right only")};
    static_assert(UE_ARRAY_COUNT(Names)==Barriers);
    return Names[Index%Barriers];
}
bool FDeckStyle::Read(const TSharedPtr<FJsonObject>& Source) {
    *this=FDeckStyle();
    auto Choice=[&](const TCHAR* Field,uint8& Item,int Count,auto Name,int First=0) {
        if(!Source->HasField(Field))return true;
        FString Text;
        if(!Source->TryGetStringField(Field,Text))return false;
        for(int K=0;K<Count;++K)if(Text.Equals(Name(K),ESearchCase::IgnoreCase)){Item=uint8(K+First);return true;}
        return false;
    };
    auto Scalar=[&](const TCHAR* Field,uint8& Value,double Min,double Max) {
        if(!Source->HasField(Field))return true;
        double V=0;
        if(!Source->TryGetNumberField(Field,V)||!FMath::IsFinite(V)||V<Min||V>Max)return false;
        Value=uint8(FMath::RoundToInt(V*100));
        return true;
    };
    return Choice(TEXT("surface"),Material,Finishes,MaterialName)&&Choice(TEXT("rails"),Edge,Barriers,EdgeName)
        &&Choice(TEXT("neon"),Neon,FTrackProp::Paints,FTrackProp::Tone,1)
        &&Scalar(TEXT("gravity"),Gravity,.1,2.)&&Scalar(TEXT("adhesion"),Magnet,0.,1.);
}
void FDeckStyle::Write(const TSharedPtr<FJsonObject>& Dest)const {
    if(Material)Dest->SetStringField(TEXT("surface"),MaterialName(Material));
    if(Edge)Dest->SetStringField(TEXT("rails"),EdgeName(Edge));
    if(Neon)Dest->SetStringField(TEXT("neon"),FTrackProp::Tone(Neon-1));
    if(Gravity)Dest->SetNumberField(TEXT("gravity"),Gravity*.01);
    if(Magnet!=100)Dest->SetNumberField(TEXT("adhesion"),Magnet*.01);
}
}
