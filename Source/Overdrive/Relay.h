#pragma once
#include "CoreMinimal.h"

class UCanvas;
class AODHUD;
namespace OD {
struct FSession;
struct FRacer;
struct FArenaFrame;
struct FRelay {
    bool Active=false;
    int Carrier[2]={0,1},Leg[2]={},Perfect[2]={};
    float Takeover[2]={},Quality[2]={};
    TArray<int> Order[2],Zones;
    static int GridSize(const FSession& G);
    void Begin(FSession& G);
    int Next(int Side) const;
    int Place(const FSession& G,int Side) const;
    int Driver(const FSession& G) const;
    bool Running(int I) const {return I==Carrier[0]||I==Carrier[1];}
    bool Racing(int I) const {return !Active||Running(I);}
    void Stage(FSession& G,int I,int At);
    void Pass(FSession& G,FRacer& Runner);
    void Finish(FSession& G,FRacer& Runner);
    void HUD(FSession& G,AODHUD& H,UCanvas* Canvas) const;
    void Save(FArenaFrame& F) const;
    void Receive(FSession& G,const FArenaFrame& F,int Seat);
    void Announce(FSession& G,int Team);
};
}
