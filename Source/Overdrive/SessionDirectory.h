#pragma once
#include "CoreMinimal.h"
#include "ClubLeague.h"

namespace OD { struct FTuning; }
namespace OD::LinkWire {
constexpr int Port=35791, Seats=16, Batch=5;
constexpr uint32 Version=0x4F44011A;
struct FDriverLabel {
    uint8 Text[16]{};
    static bool Allowed(uint32 C) {
        return (C>='0'&&C<='9')||(C>='A'&&C<='Z')||(C>='a'&&C<='z')||C==' '||C=='-'||C=='_'||C=='.';
    }
    void Set(const FString& S) {
        int Index=0;
        for(TCHAR C:S)if(Allowed(C)&&Index<16)Text[Index++]=uint8(C);
        while(Index<16)Text[Index++]=0;
    }
    FString Read()const {
        FString S;
        for(uint8 C:Text){if(!Allowed(C))break;S.AppendChar(TCHAR(C));}
        return S.TrimStartAndEnd();
    }
};
inline FString CleanName(const FString& S) { FDriverLabel Name;Name.Set(S);return Name.Read(); }
// Discrete garage settings only. Each instance derives physics locally
// from the same fleet definitions, with the host choosing the race rules.
struct FGarageCard {
    int16 Model=-1;
    int8 Fields[37]={};
    void Pack(int32 Car, FTuning Value);
    bool Unpack(FTuning& Out) const;
    bool Same(const FGarageCard& Other) const {
        return Model==Other.Model&&!FMemory::Memcmp(Fields,Other.Fields,sizeof(Fields));
    }
};
struct FDrivers {
    uint32 Magic=Version,Code=0,Identity=0,Epoch=0,Sequence=0;
    uint8 Count=0;
    FDriverLabel Names[Seats];
    uint16 Ping[Seats]{};
    FGarageCard Builds[Seats];
    FLeagueTable Table;
};
}
