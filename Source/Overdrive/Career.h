#pragma once
#include "CoreMinimal.h"

namespace OD {
struct FSession;
struct FCourse;
struct FEventHistory {
    int Runs=0,Gold=0,BestPlace=0,Medal=0;
    float BestLap=0;
};
struct FTimeCard {
    FString Vehicle;
    float Value=0;
    int Flags=0;
};
struct FChampionship {
    FString Id,Title,Description;
    TArray<int32> Races;
    int32 Round=0,Points[8]={},Wins[8]={},Best=0,Starts=0;
    int32 Rank(int Seat) const;
    void Reset();
    bool Complete() const {return Round>=Races.Num();}
};
struct FDriverBook {
    TArray<FChampionship> Cups;
    TMap<FString,FEventHistory> History;
    TMap<FString,TArray<FTimeCard>> Tables;
    int XP=0,Finishes=0,Wins=0,Perfect=0,AirRecord=0;
    int Running=-1,Delta=0,LastMedal=0,RoundReward=0;
    int StartedWith=0,PreviousChoice=0;
    int OldField=0,OldGates=0,OldPenalty=0,OldCombat=0;
    bool InRace=false,OldStock=false,RecordsPage=false;
    bool Active() const {return Cups.IsValidIndex(Running);}
    void Build(const FSession& G);
    void Save(const FSession& G) const;
    void Load(const FSession& G);
    void Start(FSession& G,int Choice);
    void Finish(FSession& G);
    void Leave(FSession& G);
    void ProcessRows(FSession& G);
    void ResultAction(FSession& G,int Choice);
    int Crowns() const;
    int Level() const;
    int Threshold(int DriverLevel) const;
    int Awards() const;
    float Progress() const;
    FString Title() const;
    FString MedalLabel(int I) const;
    FString CardKey(const FCourse& C,int Laps,int GateRule,int RecoveryRule) const;
};
}
