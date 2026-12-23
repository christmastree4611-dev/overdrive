#include "IslandEditor.h"
#include "Session.h"
#include "Navigation.h"
#include "Algo/Reverse.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"

namespace OD {
FIslandEditor& FSession::Chart() {
    if(!IslandTool)IslandTool=MakeShared<FIslandEditor>();
    return *IslandTool;
}
float FIslandEditor::Suggested(const FSpec& V) {
    return V.Kind==EKind::Heli?32.f:V.Air()?FMath::Clamp(.61f*V.TopSpeed,38.f,190.f):
           V.Kind==EKind::Sub?20.f:V.Sea()?34.f:V.Width>3.7?21.f:V.TopSpeed<27?10.f:16.f;
}
void FIslandEditor::SavePoint(FSession& G) {
    if(G.Undo.Num()>=64)G.Undo.RemoveAt(0);
    G.Undo.Add(G.Draft);G.Redo.Reset();
}
void FIslandEditor::Toggle(FSession& G) {
    if(G.Online||G.Race)return;
    const bool NewIsland=!Alternate.IsSet();
    if(NewIsland) {
        Alternate=FBlueprintTrack();Alternate->OnMap=!G.Draft.OnMap;
        if(!Alternate->OnMap)Alternate->Parts.AddDefaulted();
        const int Old=G.SaveSlot;
        for(int I=0;I<24;++I) {
            G.SaveSlot=(Old+I+1)%24;
            if(!IFileManager::Get().FileExists(*G.WorkshopFile())){OtherSlot=G.SaveSlot;break;}
        }
        G.SaveSlot=Old;
    }
    Swap(G.Draft,Alternate.GetValue());Swap(G.Undo,Past);Swap(G.Redo,Future);
    Swap(G.Edit,OtherEdit);Swap(G.SaveSlot,OtherSlot);
    G.WorkshopPage=0;G.SelectAnchor=-1;G.Cursor=0;VehicleMenu=Dragging=Recording=false;
    if(G.Draft.OnMap&&NewIsland){Begin(G,false);return;}
    G.WorkshopPreview();G.Refresh();
}
void FIslandEditor::Begin(FSession& G,bool Clear) {
    if(Clear)SavePoint(G);
    G.Draft=FBlueprintTrack();auto& Plan=G.Draft;
    Plan.OnMap=true;Plan.Vehicle=G.Me().V.Id;
    Plan.Title=FString::Printf(TEXT("Island Run %02d"),G.SaveSlot+1);
    Plan.Description=TEXT("An original checkpoint route across Port Aurora.");
    const auto& S=G.Me().S;
    Radius=Suggested(G.Me().V);
    auto& First=Plan.Markers.AddDefaulted_GetRef();
    First.P=S.Pos;First.Radius=Radius;First.Q=S.Rot;
    const bool Air=G.Me().V.Air()&&S.Pos.Z>20.;
    Placement=Air?EPlacement::Height:G.Me().V.Kind==EKind::Sub?EPlacement::Submerged:
              G.Me().V.Sea()?EPlacement::Sea:EPlacement::Road;
    PlaneZ=Air?S.Pos.Z:Placement==EPlacement::Submerged?FMath::Min(-3.,S.Pos.Z):85.;
    Follow=false;Azimuth=S.Rot.Rotator().Yaw;Elevation=Air?39.f:58.f;
    Range=Air?450.f:190.f;Pivot=S.Pos+FRotator(0,Azimuth,0).Vector()*Range*.23;
    G.Edit=G.Cursor=0;G.SelectAnchor=-1;Recenter=false;VehicleMenu=Dragging=Recording=false;
    Refresh(G);
}
void FIslandEditor::Load(FSession& G,FBlueprintTrack Copy) {
    if(Copy.OnMap!=G.Draft.OnMap)Toggle(G);
    SavePoint(G);G.Draft=MoveTemp(Copy);G.Cursor=G.Edit=0;G.SelectAnchor=-1;G.WorkshopPage=0;
    Recenter=true;Dragging=Recording=VehicleMenu=false;
    if(G.Draft.OnMap) {
        Radius=G.Draft.Markers[0].Radius;const auto& V=G.Fleet[G.Id(G.Draft.Vehicle)];
        Placement=V.Air()?EPlacement::Height:V.Kind==EKind::Sub?EPlacement::Submerged:V.Sea()?EPlacement::Sea:EPlacement::Road;
        PlaneZ=G.Draft.Markers[0].P.Z;
    }
    if(G.Screen!=EScreen::Creator)G.Menu(EScreen::Creator);
    else {G.WorkshopPreview();G.Refresh();}
}
void FIslandEditor::Frame(FSession& G,bool Whole) {
    if(!G.Draft.Markers.IsValidIndex(G.Edit))return;
    const auto& A=G.Draft.Markers[G.Edit];
    Pivot=A.P;Range=FMath::Clamp(A.Radius*9.f,70.f,750.f);
    if(Whole&&G.Draft.Markers.Num()>1) {
        FBox Bounds(ForceInit);
        for(const auto& M:G.Draft.Markers)Bounds+=M.P;
        Pivot=Bounds.GetCenter();Azimuth=-90.f;Elevation=80.f;
        int W=1440,H=900;
        if(G.PC&&!G.Headless)G.PC->GetViewportSize(W,H);
        W=FMath::Max(W,1);H=FMath::Max(H,1);
        const double Scale=FMath::Min(W/1440.,H/900.);
        const double F=W*.5/FMath::Tan(FMath::DegreesToRadians(32.5));
        const double Left=394.*Scale-.5*W,Right=.5*W-60.*Scale;
        const double Top=.5*H-190.*Scale,Bottom=.5*H-178.*Scale;
        const FQuat Q=FRotator(-Elevation,Azimuth,0).Quaternion();
        double Required=94.;
        for(const auto& M:G.Draft.Markers) {
            const auto D=Q.UnrotateVector(M.P-Pivot);
            Required=FMath::Max(Required,(F*D.Y-Right*D.X)/(Right-F*.158));
            Required=FMath::Max(Required,(Left*D.X-F*D.Y)/(F*.158-Left));
            Required=FMath::Max(Required,FMath::Max(F*D.Z/Top,-F*D.Z/Bottom)-D.X);
        }
        Range=FMath::Clamp(float(Required*1.035),90.f,23500.f);
    }
    NextPick=0;
}
void FIslandEditor::Arrange(FSession& G,bool Rebuild) {
    if(Rebuild&&G.Draft.Tag==TEXT("pads")&&!G.Draft.Markers.ContainsByPredicate([](const FGate& A){return A.Touchdown;}))G.Draft.Tag.Reset();
    if(Rebuild)G.Study=G.Draft.Build();
    G.Edit=FMath::Clamp(G.Edit,0,FMath::Max(0,G.Draft.Markers.Num()-1));
    if(!G.Draft.Markers.IsValidIndex(G.SelectAnchor))G.SelectAnchor=-1;
    if(Recenter){Frame(G,true);Recenter=false;}
    Reason.Reset();G.Warning.Reset();
    if(G.Draft.Markers.Num()<2)Reason=TEXT("Click the world to place the next checkpoint");
    else if(G.Study.Length<20.f)Reason=TEXT("Extend the route to at least 20 m");
    else if(G.Study.Length>250000.f)Reason=TEXT("Route exceeds 250 km");
    else if(G.Draft.Closed&&G.Draft.Markers.Num()<3)Reason=TEXT("Circuits need three or more checkpoints");
    else if(G.Draft.Mode==EMode::Knockout&&!G.Draft.Closed)Reason=TEXT("Elimination needs a circuit");
    int Car=G.Id(G.Draft.Vehicle);
    for(int I=0;I<G.Study.Gates.Num()&&Reason.IsEmpty();++I) {
        const auto& M=G.Study.Gates[I];
        const auto& V=G.Fleet[Car];
        const bool Last=I==G.Study.Gates.Num()-1;
        const FString Prefix=FString::Printf(TEXT("Gate %d    /    "),I+1);
        if(I&&FVector::DistSquared(M.P,G.Study.Gates[I-1].P)<4.)Reason=Prefix+TEXT("too close to the previous gate");
        else if(M.P.Size()>23000.||M.P.Z< -65.)Reason=Prefix+TEXT("outside the playable world");
        else if(M.Touchdown&&(!I||V.Kind!=EKind::Heli||V.Ability==TEXT("airship")||V.Ability==TEXT("jetpack")))Reason=Prefix+TEXT("approach the landing in a helicopter");
        else if(G.Study.Tag==TEXT("pads")&&(V.Kind!=EKind::Heli||M.HasBank()||!M.Change.IsEmpty()||!M.Launch.IsNearlyZero()||G.Draft.Mode!=EMode::Trial))Reason=TEXT("Landing events use one helicopter and time trial rules");
        else if(M.HasBank()&&V.Kind!=EKind::Plane&&V.Kind!=EKind::Jet)Reason=Prefix+TEXT("bank targets need a fixed-wing plane");
        else if(Last&&!G.Draft.Closed&&(!M.Change.IsEmpty()||!M.Launch.IsNearlyZero()))G.Warning=TEXT("The finish line ignores a vehicle change or launch");
        else if(I&&G.Warning.IsEmpty()&&M.Radius<V.Width*.58f)G.Warning=Prefix+TEXT("narrower than the current vehicle");
        else if(G.Warning.IsEmpty()&&M.P.Z< -1.5&&V.Kind!=EKind::Sub&&V.Ability!=TEXT("dive"))G.Warning=Prefix+TEXT("requires a diving vehicle");
        if(!M.Change.IsEmpty()&&M.Change!=TEXT("?"))Car=G.Id(M.Change);
    }
    NextPick=0;
}
void FIslandEditor::Refresh(FSession& G,bool FrameSelection) {
    Arrange(G,true);
    if(FrameSelection)Frame(G,false);
    G.Refresh();
}
void FIslandEditor::Test(FSession& G) {
    Arrange(G,true);
    if(!Reason.IsEmpty()){G.Notify(Reason);return;}
    FCourse Course;
    if(!G.ExternalCourse(G.Draft.ToJson(),Course)) {G.Notify(TEXT("Check the gate positions and launch settings"));return;}
    G.Selected=G.Id(Course.Vehicle);
    G.LoadRoute(MoveTemp(Course),true);
}
void FIslandEditor::Rows(FSession& G) {
    auto& Plan=G.Draft;
    if(!Plan.Markers.IsValidIndex(G.Edit))return;
    auto Row=[&](FString Name,FString Val={}){G.Rows.Add(Name);G.Values.Add(Val);};
    auto Distance=[](double D){return FString::Printf(TEXT("%.1f m"),D);};
    auto Degrees=[](double D){return FString::Printf(TEXT("%.0f deg"),D);};
    auto Speed=[](double M){return M>0?FString::Printf(TEXT("%.0f m/s"),M):FString(TEXT("Off"));};
    auto Number=[](int N){return FString::FromInt(N);};
    const auto& M=Plan.Markers[G.Edit];
    const auto& Placed=G.Study.Gates[G.Edit];
    const auto Angle=Placed.Q.Rotator();
    const TCHAR* Snaps[]={TEXT("Road centre"),TEXT("Surface"),TEXT("5 m grid"),TEXT("Free height"),TEXT("Sea level"),TEXT("Underwater")};
    Row(TEXT("Playtest"),TEXT("F5"));
    Row(TEXT("Checkpoint"),FString::Printf(TEXT("%d / %d"),G.Edit+1,Plan.Markers.Num()));
    Row(TEXT("Placement"),Snaps[int(Placement)]);
    Row(TEXT("Follow roads"),Follow?TEXT("On"):TEXT("Off"));
    Row(TEXT("Insert after"),TEXT("Insert"));
    Row(TEXT("Start vehicle"),G.Fleet[G.Id(Plan.Vehicle)].Name);
    Row(TEXT("Transform"),!G.Edit?FString(TEXT("Start")):M.Change.IsEmpty()?FString(TEXT("None")):M.Change==TEXT("?")?FString(TEXT("Random")):G.Fleet[G.Id(M.Change)].Name);
    Row(TEXT("Gate radius"),Distance(M.Radius));Row(TEXT("Altitude"),Distance(M.P.Z));
    Row(TEXT("Bank target"),M.HasBank()?Degrees(M.BankTarget):FString(TEXT("Off")));
    Row(TEXT("Heading"),Degrees(Angle.Yaw));Row(TEXT("Pitch"),Degrees(Angle.Pitch));Row(TEXT("Roll"),Degrees(Angle.Roll));
    Row(TEXT("Orientation"),M.FixedRotation?TEXT("Manual"):TEXT("Route"));
    Row(TEXT("Launch speed"),Speed(M.Launch.X));Row(TEXT("Upward speed"),Speed(M.Launch.Y));
    Row(TEXT("East"),Distance(M.P.X));Row(TEXT("South"),Distance(M.P.Y));
    Row(TEXT("Race type"),ModeName(Plan.Mode));
    Row(TEXT("Layout"),Plan.Closed?TEXT("Circuit"):TEXT("Sprint"));
    Row(TEXT("Laps"),Plan.Closed?Number(Plan.CircuitLaps):FString(TEXT("1")));
    Row(TEXT("Record a drive"),TEXT("F6"));
    const auto& Spots=G.Nav->Landmarks;
    Row(TEXT("View location"),Spots.IsValidIndex(TravelSpot)?Spots[TravelSpot].Name:FString());
    Row(TEXT("Frame whole route"),TEXT("Home"));Row(TEXT("Reverse route"));
    Row(TEXT("Delete selection"),TEXT("Delete"));Row(TEXT("Copy"),TEXT("Ctrl + C"));Row(TEXT("Paste"),Number(Clipboard.Num()));
    Row(TEXT("Undo"),Number(G.Undo.Num()));Row(TEXT("Redo"),Number(G.Redo.Num()));
    Row(TEXT("Save slot"),Number(G.SaveSlot+1));Row(TEXT("Load slot"),G.SlotTitle());
    Row(TEXT("Name track"),TEXT("F2"));Row(TEXT("Save as new"),TEXT("Ctrl + Shift + S"));
    Row(TEXT("New island route"));Row(TEXT("Modular track"),TEXT("M"));
    Row(TEXT("Close by road"));Row(TEXT("Turnarounds"),Plan.Tag==TEXT("rebound")?TEXT("Rebound"):TEXT("Normal"));
    Row(TEXT("Duplicate"),TEXT("Ctrl + D"));
    Row(TEXT("Helicopter landing"),M.Touchdown?TEXT("Touchdown"):TEXT("Off"));
}
}
