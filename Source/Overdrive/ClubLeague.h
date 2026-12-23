#pragma once
#include "CoreMinimal.h"
namespace OD {
struct FSession;
namespace Dash { struct FPage; }
// Table indices always use host order, even on a guest whose local seat is 0.
struct FLeagueTable {
    uint8 Series=0,Round=0,Field=0,Awarded=0,Seconds=0;
    uint8 Points[16]{},Wins[16]{},Gain[16]{},Place[16]{};
    bool Valid(const FSession& G)const;
};
struct FClubLeague {
    FLeagueTable Table;
    float Deadline=0;
    bool ShowTable=true;
    bool Active()const {return Table.Series!=0;}
    bool Locked()const {return Table.Field>0;}
    bool Final(const FSession& G)const;
    int Seat(const FSession& G,int Local)const;
    int Grid(int Slot,int Size)const;
    FString Title(const FSession& G)const;
    FString Name(const FSession& G,int Slot)const;
    TArray<int> Standing()const;
    void Start(FSession& G,int Index);
    void GridReady(FSession& G);
    void Tick(FSession& G);
    void Receive(FSession& G,const FLeagueTable& Incoming);
    void Next(FSession& G);
    void Action(FSession& G,int Index);
    void Rows(FSession& G)const;
    void Draw(Dash::FPage& D,FSession& G,float X,float Y)const;
    void Log(FSession& G)const;
};
}
