#include "TrackProps.h"
#include "Dom/JsonObject.h"
namespace OD {
const TCHAR* FTrackProp::Type(EProp Prop) {
    static const TCHAR* Names[]={TEXT("Arch"),TEXT("Beacon"),TEXT("Flags"),TEXT("Arrow"),TEXT("Hoop"),TEXT("Crate"),TEXT("Divider"),TEXT("Pendulum"),TEXT("Rotor"),TEXT("Crosswind"),TEXT("Boost"),TEXT("Brake"),TEXT("Refill"),TEXT("Repair"),TEXT("Bounce")};
    static_assert(UE_ARRAY_COUNT(Names)==int(EProp::Count));
    return Names[int(Prop)];
}
const TCHAR* FTrackProp::Tone(int Paint) {
    static const TCHAR* Names[]={TEXT("Aqua"),TEXT("Lime"),TEXT("Ember"),TEXT("Gold"),TEXT("Cherry"),TEXT("Purple"),TEXT("Ice"),TEXT("White")};
    return Names[Paint%Paints];
}
FColor FTrackProp::Tint() const {
    static const FColor Colors[]={{22,248,216},{195,253,32},{255,66,24},{255,180,24},{254,38,117},{149,85,255},{29,158,255},{240,248,255}};
    return Colors[Color%Paints];
}
bool FTrackProp::Read(const TSharedPtr<FJsonObject>& Row,TArray<FTrackProp>& Items,double Unit,double Degrees,bool Flip) {
    if(!Row->HasField(TEXT("objects")))return true;
    const TArray<TSharedPtr<FJsonValue>>* List;
    if(!Row->TryGetArrayField(TEXT("objects"),List)||List->Num()>32)return false;
    for(const auto& Value:*List) {
        const TSharedPtr<FJsonObject>* Object;
        if(!Value->TryGetObject(Object)||!Object||!*Object)return false;
        const auto& J=*Object;
        FTrackProp P;
        FString Name;
        if(!J->TryGetStringField(TEXT("type"),Name))return false;
        P.Kind=EProp::Count;
        for(int I=0;I<int(EProp::Count);++I)if(Name.Equals(Type(EProp(I)),ESearchCase::IgnoreCase))P.Kind=EProp(I);
        if(P.Kind==EProp::Count)return false;
        auto ReadValue=[&](const TCHAR* K,float& A,double Low,double High,double Factor=1.) {
            if(!J->HasField(K))return true;
            double V=0;
            if(!J->TryGetNumberField(K,V)||!FMath::IsFinite(V)||V*Factor<Low||V*Factor>High)return false;
            A=V*Factor;return true;
        };
        const double Hand=Flip?-1.:1.;
        if(!ReadValue(TEXT("at"),P.Along,0,1)||!ReadValue(TEXT("side"),P.Side,-200,200,Unit*Hand)||
            !ReadValue(TEXT("up"),P.Up,-200,200,Unit)||!ReadValue(TEXT("scale"),P.Scale,.15,6)||
            !ReadValue(TEXT("yaw"),P.Yaw,-360,360,Degrees*Hand)||!ReadValue(TEXT("pitch"),P.Pitch,-360,360,Degrees)||
            !ReadValue(TEXT("roll"),P.Roll,-360,360,Degrees*Hand)||!ReadValue(TEXT("rate"),P.Rate,-4,4)||
            !ReadValue(TEXT("phase"),P.Phase,-360,360,Degrees))return false;
        if(J->TryGetStringField(TEXT("color"),Name)) {
            int C=0;while(C<Paints&&!Name.Equals(Tone(C),ESearchCase::IgnoreCase))++C;
            if(C==Paints)return false;
            P.Color=C;
        }
        Items.Add(P);
    }
    return true;
}
void FTrackProp::Write(const TSharedPtr<FJsonObject>& Row,const TArray<FTrackProp>& Items) {
    if(!Items.Num())return;
    TArray<TSharedPtr<FJsonValue>> List;
    for(const auto& P:Items) {
        auto J=MakeShared<FJsonObject>();
        J->SetStringField(TEXT("type"),Type(P.Kind));
        J->SetStringField(TEXT("color"),Tone(P.Color));
        J->SetNumberField(TEXT("at"),P.Along);
        auto Set=[&](const TCHAR* K,float Value,float Default=0.f) {
            if(Value!=Default)J->SetNumberField(K,Value);
        };
        Set(TEXT("side"),P.Side);Set(TEXT("up"),P.Up);Set(TEXT("scale"),P.Scale,1);
        Set(TEXT("yaw"),P.Yaw);Set(TEXT("pitch"),P.Pitch);Set(TEXT("roll"),P.Roll);
        Set(TEXT("rate"),P.Rate,1);Set(TEXT("phase"),P.Phase);
        List.Add(MakeShared<FJsonValueObject>(J));
    }
    Row->SetArrayField(TEXT("objects"),List);
}
}
