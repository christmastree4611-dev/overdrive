#pragma once
#include "CoreMinimal.h"
#include "UObject/StrongObjectPtr.h"
class UTexture2D;
namespace OD {
struct FIsland;
struct FSession;
struct FMapSpot {
    FString Name;
    FVector P;
    FQuat Q;
    int32 Event=-1;
    bool Harbor=false;
};
struct FNavigation {
    struct FNode {
        FVector P;
        TArray<int32,TInlineAllocator<4>> Adjacent;
        int32 Road;
    };
    static constexpr double WorldX=26600,WorldY=15160,MidX=1600;
    int32 FocusRow=-1,FocusCategory=-1,Pointed=-1;
    bool Drag=false,Reticle=false,PointerIn=false;
    FVector2D Center{MidX,0},Grab{0,0},Aim{0,0};
    double Magnification()const {return Zoom==0?1.:Zoom==1?2.5:Zoom==2?6.:14.;}
    FVector2D FromMap(FVector2D Pixel)const {return Origin+Pixel/Scale;}
    void AimView(int Row);
    bool Plot(FSession& Game,const FVector2D& World,bool GoThere);
    TArray<FMapSpot> Landmarks;
    TArray<FMapSpot> Spots;
    TArray<FNode> Nodes;
    TArray<FVector> Line;
    TStrongObjectPtr<UTexture2D> Contours;
    bool Active=false,OnRoad=false;
    FVector Target=FVector::ZeroVector;
    FString Name;
    int32 TargetEvent=-1,Nearby=-1,Category=0,Zoom=0;
    float NextFix=0,Distance=0;
    FVector2D ScreenPos=FVector2D::ZeroVector,Origin=FVector2D::ZeroVector,Size=FVector2D::ZeroVector;
    double Scale=0;
    int Closest(const FVector& P) const;
    void Build(const FSession& Game);
    void Terrain(const FIsland& Island);
    void Places(const FSession& Game);
    bool Route(const FVector& Begin,const FVector& End,const TSet<int32>* Avoid=nullptr);
    void Select(FSession& Game,const FMapSpot& Spot);
    void Fix(FSession& Game);
};
}
