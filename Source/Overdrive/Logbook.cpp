#include "Career.h"
#include "Session.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

namespace OD {
namespace Ledger {
static FString File(const FSession& G) {
    return G.SaveRoot()/(G.Bench?TEXT("SeriesCheck.ini"):TEXT("DriverBook.ini"));
}
static void Put(FConfigFile& F,const TCHAR* Group,const FString& Key,const TArray<int>& Numbers) {
    TArray<FString> Fields;
    for(int N:Numbers)Fields.Add(FString::FromInt(N));
    F.SetString(Group,*Key,*FString::Join(Fields,TEXT(",")));
}
static TArray<int> Parse(const FString& Line) {
    TArray<FString> Fields;Line.ParseIntoArray(Fields,TEXT(","),false);
    TArray<int> Values;
    for(const auto& X:Fields)Values.Add(FMath::Clamp(FCString::Atoi(*X),0,99000000));
    return Values;
}
}
void FDriverBook::Save(const FSession& G) const {
    if(G.Bench&&G.Test!=TEXT("series"))return;
    FConfigFile File;
    Ledger::Put(File,TEXT("Driver"),TEXT("Totals"),{XP,Finishes,Wins,Perfect,AirRecord});
    for(auto& Cup:Cups) {
        TArray<int> Scores={Cup.Round,Cup.Best,Cup.Starts};
        for(int I=0;I<8;++I){Scores.Add(Cup.Points[I]);Scores.Add(Cup.Wins[I]);}
        Ledger::Put(File,TEXT("Championships"),Cup.Id,Scores);
    }
    for(auto& Pair:History) {
        const auto& V=Pair.Value;
        Ledger::Put(File,TEXT("Medals"),Pair.Key,{V.Runs,V.Gold,V.BestPlace,V.Medal,FMath::RoundToInt(V.BestLap*1000)});
    }
    for(auto& Pair:Tables) {
        TArray<FString> Fields;
        for(auto& Record:Pair.Value) Fields.Add(FString::Printf(TEXT("%s,%.4f,%d"),*Record.Vehicle,Record.Value,Record.Flags));
        File.SetString(TEXT("Rankings"),*Pair.Key,*FString::Join(Fields,TEXT("|")));
    }
    FString To=Ledger::File(G), Temp=To+TEXT(".new");
    auto& Files=IFileManager::Get();
    Files.MakeDirectory(*FPaths::GetPath(To),true);
    if(!File.Write(Temp)||!Files.Move(*To,*Temp,true,false,false,true))
        UE_LOG(LogTemp,Warning,TEXT("Overdrive could not update the local race records."));
}
void FDriverBook::Load(const FSession& G) {
    if(G.Bench&&G.Test!=TEXT("series"))return;
    const FString Path=Ledger::File(G);
    const int64 Bytes=IFileManager::Get().FileSize(*Path);
    if(Bytes<=0||Bytes>8*1024*1024)return;
    FConfigFile File;File.Read(Path);
    FString Text;
    if(File.GetString(TEXT("Driver"),TEXT("Totals"),Text)) {
        auto N=Ledger::Parse(Text);
        if(N.Num()==5){XP=N[0];Finishes=N[1];Wins=N[2];Perfect=N[3];AirRecord=N[4];}
    }
    for(auto& C:Cups) {
        if(!File.GetString(TEXT("Championships"),*C.Id,Text))continue;
        auto N=Ledger::Parse(Text);
        if(N.Num()!=19||N[0]>C.Races.Num())continue;
        C.Round=N[0];C.Best=FMath::Clamp(N[1],0,8);C.Starts=N[2];
        for(int I=0;I<8;++I){C.Points[I]=FMath::Min(N[3+2*I],C.Round*15);C.Wins[I]=FMath::Min(N[4+2*I],C.Round);}
    }
    for(int I=0;I<G.BuiltInEvents;++I) {
        auto& Name=G.Library.Events[I].Title;
        if(!File.GetString(TEXT("Medals"),*Name,Text))continue;
        auto N=Ledger::Parse(Text);
        if(N.Num()==5)History.Add(Name,FEventHistory{N[0],N[1],N[2],FMath::Min(3,N[3]),N[4]*.001f});
    }
    if(auto* Section=File.FindSection(TEXT("Rankings")))for(auto& Pair:*Section) {
        TArray<FString> Entries;Pair.Value.GetValue().ParseIntoArray(Entries,TEXT("|"),true);
        FString Key=Pair.Key.ToString().ToUpper();
        if(Key.Len()>24||Entries.Num()>5)continue;
        TArray<FTimeCard> Board;
        for(auto& Row:Entries) {
            TArray<FString> Fields;Row.ParseIntoArray(Fields,TEXT(","),false);
            if(Fields.Num()!=3||G.Fleet[G.Id(Fields[0])].Id!=Fields[0])continue;
            float V=FCString::Atof(*Fields[1]);
            if(FMath::IsFinite(V)&&V>0.f)Board.Add({Fields[0],V,FCString::Atoi(*Fields[2])&31});
        }
        if(Board.Num())Tables.Add(Key,MoveTemp(Board));
    }
}
}
