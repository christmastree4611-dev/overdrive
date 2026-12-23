#pragma once
#include "Course.h"

class AODHUD;
class UCanvas;

namespace OD {
struct FSession;
enum class EPlacement : uint8 { Road, Surface, Grid, Height, Sea, Submerged, Count };
namespace MapRows {
enum { Play,Point,Placement,Roads,Add,Start,Vehicle,Radius,Altitude,Bank,Heading,Pitch,Roll,AutoFacing,
       Push,Lift,X,Y,Type,Circuit,Laps,Record,Travel,Frame,Reverse,Delete,Copy,Paste,Undo,Redo,
       Save,Load,Name,SaveAs,New,Module,FinishRoad,Rule,Duplicate,Touchdown };
}
struct FIslandEditor {
    // Modular and open-world work can be kept side by side.
    TOptional<FBlueprintTrack> Alternate;
    TArray<FBlueprintTrack> Past,Future;
    int OtherEdit=0,OtherSlot=0;
    TArray<FGate> Clipboard;
    EPlacement Placement=EPlacement::Road;
    bool Recording=false,Auto=true,Follow=false,VehicleMenu=false,ForStart=false;
    int ClassIndex=0,VehicleIndex=0,VehicleScroll=0,TravelSpot=0;
    TArray<FName> Classes;
    TArray<int32> Vehicles;
    float Radius=16,PlaneZ=85,Range=196,Azimuth=0,Elevation=57;
    FVector Pivot=FVector::ZeroVector,Point=FVector::ZeroVector;
    FVector2D Pointer=FVector2D::ZeroVector,StartMouse=FVector2D::ZeroVector;
    FVector PressPoint=FVector::ZeroVector,LastPos=FVector::ZeroVector;
    TArray<FVector> Positions,Trail;
    TArray<FVector2D> Handles;
    FVector Tangent=FVector::ZeroVector;float Travel=0;
    FString Material;
    int Hover=-1,Anchor=-1;
    bool Valid=false,Dragging=false,Moved=false,HeightDrag=false,DragCopy=false,Recenter=true;
    float NextPick=0;
    void Toggle(FSession& G);
    void Begin(FSession& G,bool Clear);
    void Load(FSession& G,FBlueprintTrack Copy);
    void Refresh(FSession& G,bool Frame=false);
    void Rows(FSession& G);
    void Action(FSession& G,int Row,int D,bool Confirm);
    void Camera(FSession& G);
    bool Keys(FSession& G);
    bool Mouse(FSession& G);
    void Draw(FSession& G,AODHUD& H,UCanvas* C);
    void StartDrive(FSession& G,bool NewRoute);
    bool Drive(FSession& G);
    void DriveHUD(FSession& G,AODHUD& H,UCanvas* C);
    void EndDrive(FSession& G,bool Close);
    bool ChangeVehicle(FSession& G,int Index);
    void Frame(FSession& G,bool Whole);
    bool Pick(FSession& G,const FVector& Ray,FVector& Out);
    void Arrange(FSession& G,bool Rebuild);
    void Add(FSession& G,FVector Position,bool WithRoads=true);
    void SavePoint(FSession& G);
    bool Trace(FSession& G,const FVector& Start,const FVector& End,TArray<FGate>& Out)const;
    void SelectCar(FSession& G,bool First);
    void Filter(FSession& G,int Selection=-1);
    bool VehicleKeys(FSession& G);
    void ChooseCar(FSession& G);
    void Test(FSession& G);
    void Guide(FSession& G,int Direction,bool Multi);
    void PreviewDrive(FSession& G);
    bool CommitGate(FSession& G,bool Manual);
    void Inspect(FSession& G);
    void DrawCars(FSession& G,AODHUD& H,UCanvas* C);
    bool Available(const FSession& G,FVector2D P)const;
    FString Reason,Query;
    bool Searching=false,ReplaceQuery=false;
    static float Suggested(const FSpec& V);
    static int Wrap(int Value,int Size) {return Size?(Value%Size+Size)%Size:0;}
};
}
