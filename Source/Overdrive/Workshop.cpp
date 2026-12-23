#include "Session.h"
#include "WorkshopThemes.h"
#include "IslandEditor.h"
#include "OverdriveGame.h"
#include "Geo.h"
#include "GameFramework/PlayerController.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "InputCoreTypes.h"

namespace OD {
namespace Creation {
const TCHAR* Conditions[]={TEXT("None"),TEXT("Light"),TEXT("Medium"),TEXT("Heavy")};
static int Ring(int N,int Count) {return (N%Count+Count)%Count;}
static FString Units(double D,const TCHAR* Suffix=TEXT(" m")) {return FString::Printf(TEXT("%.1f%s"),D,Suffix);}
static FVector OffsetStep(int Snap) {
    return Snap==1?FVector(5):FVector(.5);
}
}
void FSession::WorkshopRows() {
    if(Draft.OnMap){Chart().Rows(*this);return;}
    using namespace Creation;
    if(Draft.Parts.IsEmpty())Draft.Parts.AddDefaulted();
    Edit=FMath::Clamp(Edit,0,Draft.Parts.Num()-1);
    auto& P=Draft.Parts[Edit];
    auto Add=[&](FString K,FString Value={}) {Rows.Add(K);Values.Add(Value);};
    auto Num=[](int N){return FString::FromInt(N);};
    if(WorkshopPage==2){ObjectRows();return;}
    if(WorkshopPage==3){CurveRows();return;}
    if(WorkshopPage==1) {
        const auto& StartCar=Fleet[Id(GenVehicle)];
        Add(TEXT("Build track"),FString::Printf(TEXT("%.2f km"),Generated.Length*.001f));
        Add(TEXT("Seed"),Num(Seed));Add(TEXT("Target length"),FString::Printf(TEXT("%.1f km"),GenSize*.6f));
        Add(TEXT("Layout"),GenCircuit?TEXT("Circuit"):TEXT("Sprint"));
        Add(TEXT("Difficulty"),Num(GenLevel+1)+TEXT(" / 4"));
        Add(TEXT("Vehicle class"),StartCar.RaceClass.ToString());Add(TEXT("Start vehicle"),StartCar.Name);
        Add(TEXT("Elevation"),Conditions[GenAltitude]);Add(TEXT("Jumps"),Conditions[GenJumps]);Add(TEXT("Turn severity"),Conditions[GenTurns]);
        Add(TEXT("Track width"),Num(GenWidth)+TEXT(" m"));Add(TEXT("Stunts"),Conditions[GenStunts]);
        Add(TEXT("Transform every"),GenShifts?Num(GenShifts)+TEXT(" sections"):FString(TEXT("Never")));
        Add(TEXT("Vehicle pool"),GenClassOnly?TEXT("Same class"):TEXT("Mixed"));
        Add(TEXT("Location"),Places[GenTheme]);Add(TEXT("Decorations"),Conditions[GenDecor]);Add(TEXT("Obstacles"),Conditions[GenHazards]);
        Add(TEXT("Surface"),Roadsets[GenSurface]);
        Add(TEXT("Guardrails"),FDeckStyle::EdgeName(GenRails));
        Add(TEXT("Track lights"),GenNeon==0?TEXT("Classic"):GenNeon==1?TEXT("Location"):FTrackProp::Tone(GenNeon-2));
        Add(TEXT("Shuffle seed"));Add(TEXT("Cancel"));return;
    }
    Add(TEXT("Playtest"));Add(TEXT("Generator"),Num(Seed));Add(TEXT("Section"),Num(Edit+1)+TEXT(" / ")+Num(Draft.Parts.Num()));Add(TEXT("Shape"),P.Type);
    Add(TEXT("Length"),Units(P.Length));Add(TEXT("Width"),Units(P.Width));Add(TEXT("Bend / phase"),Units(P.Angle,TEXT(" deg")));Add(TEXT("Bank / arch"),Units(P.Bank,TEXT(" deg")));
    Add(TEXT("Transform"),P.Change.IsEmpty()?FString(TEXT("None")):P.Change==TEXT("?")?FString(TEXT("Roulette")):Fleet[Id(P.Change)].Name);
    Add(TEXT("Insert after"));Add(TEXT("Duplicate selection"));Add(TEXT("Delete selection"));Add(TEXT("Save track"),Num(SaveSlot+1));
    Add(TEXT("Load track"),SlotTitle());Add(TEXT("Undo"),Num(Undo.Num()));Add(TEXT("Redo"),Num(Redo.Num()));
    Add(TEXT("Save slot"),Num(SaveSlot+1)+TEXT(" / 24"));
    Add(TEXT("Placement"),Snap==0?TEXT("Socket"):Snap==1?TEXT("Grid"):TEXT("Free"));
    Add(TEXT("Forward gap"),Units(P.Shift.X));Add(TEXT("Right offset"),Units(P.Shift.Y));Add(TEXT("Up offset"),Units(P.Shift.Z));
    Add(TEXT("Entry yaw"),Units(P.Yaw,TEXT(" deg")));Add(TEXT("Entry pitch"),Units(P.Tilt,TEXT(" deg")));
    Add(TEXT("Start vehicle"),Fleet[Id(Draft.Vehicle)].Name);
    Add(TEXT("Origin X"),Units(Draft.Start.X));Add(TEXT("Origin Y"),Units(Draft.Start.Y));Add(TEXT("Altitude"),Units(Draft.Start.Z));Add(TEXT("Heading"),Units(Draft.Heading,TEXT(" deg")));
    Add(TEXT("Reconnect section"));Add(TEXT("Copy selection"));Add(TEXT("Paste"),Num(Clipboard.Num()));
    Add(TEXT("Objects"),Num(P.Objects.Num())+TEXT("   /   O"));
    Add(P.Type==TEXT("Bezier")?TEXT("Edit curve"):TEXT("Insert curve"),TEXT("B"));
    Add(Study.Closed?TEXT("Circuit laps"):TEXT("Join finish to start"),Study.Closed?Num(Draft.CircuitLaps):TEXT("Auto curve"));
    Add(TEXT("Name track"),TEXT("F2"));Add(TEXT("Save as new"),TEXT("Ctrl + Shift + S"));
    Add(TEXT("Race type"),ModeName(Draft.Mode));Add(TEXT("New empty track"));Add(TEXT("Island checkpoints"),TEXT("M"));Add(TEXT("Record a drive"),TEXT("F6"));
    Add(TEXT("Surface   /   U"),FDeckStyle::MaterialName(P.Style.Material));
    Add(TEXT("Guardrails"),FDeckStyle::EdgeName(P.Style.Edge));
    Add(TEXT("Track lights"),P.Style.Neon?FTrackProp::Tone(P.Style.Neon-1):TEXT("Classic"));
    Add(TEXT("Local gravity"),P.Style.Gravity?FString::Printf(TEXT("%.2f g"),P.Style.Gravity*.01f):FString(TEXT("Auto")));
    Add(TEXT("Magnetic grip"),Num(P.Style.Magnet)+TEXT("%"));
    Add(TEXT("Restore section defaults"));
    Add(TEXT("Test selection"),TEXT("Shift + F5"));
    Add(TEXT("Free camera"),TEXT("F"));
    Add(TEXT("Frame whole course"),TEXT("Home"));
}
void FSession::WorkshopExit() {
    PreviewRoad.Build(Scene,{});
    if(Highlight.IsValid()) Highlight->DestroyComponent();
    Highlight.Reset();
    Survey=false;NamingTrack=false;WorkshopPage=0;Generated={};Study=FCourse();SelectAnchor=-1;PathDrag=false;DragObject=false;PickSection=-1;
}
void FSession::WorkshopPreview(bool Rebuild) {
    if(Draft.OnMap) {
        if(!PreviewRoad.Tiles.IsEmpty())PreviewRoad.Build(Scene,{});
        if(Highlight.IsValid())Highlight->ClearAllMeshSections();
        Chart().Arrange(*this,Rebuild);
        return;
    }
    if(Draft.Parts.Num()==0)Draft.Parts.AddDefaulted();
    Edit=FMath::Clamp(Edit,0,Draft.Parts.Num()-1);
    if(WorkshopPage==1){
        if(Rebuild)PreviewRoad.Build(Scene,Generated.Tiles);
    }else if(Rebuild) {
        Study=Draft.Build();
        PreviewRoad.Build(Scene,Study.Tiles);
        Warning.Reset();
        if(Study.Tiles.Num()>20000)Warning=TEXT("Course is too long");
        if(Study.Gates.Num()<2)Warning=TEXT("Add more road before the finish");
        for(int I=0;I<Draft.Parts.Num()&&Warning.IsEmpty();++I) {
            auto& P=Draft.Parts[I];
            auto& V=Fleet[Id(P.Change.IsEmpty()?Draft.Vehicle:P.Change)];
            FString Detail;
            if(P.Type==TEXT("Bezier")&&!P.Path.Valid())Detail=TEXT("space the curve handles farther apart");
            else if(P.Style.Magnet<55&&(P.Type==TEXT("Wall")||P.Type==TEXT("Loop")||P.Type==TEXT("Roll")))Detail=TEXT("low adhesion may release the car");
            else if(P.Shift.Size()>30)Detail=TEXT("check the gap to the previous section");
            else if(P.Width<V.Width*1.8)Detail=TEXT("vehicle may not fit");
            else if((P.Type==TEXT("Curve")||P.Type==TEXT("Spline"))&&FMath::Abs(P.Angle)>0 && P.Length/FMath::DegreesToRadians(FMath::Abs(P.Angle))<FMath::Max(32.f,P.Width))Detail=TEXT("turn radius is very tight");
            else if(P.Type==TEXT("Jump") && I+1<Draft.Parts.Num() && Draft.Parts[I+1].Type==TEXT("Curve"))Detail=TEXT("add a straight after the jump");
            else if(V.Air()||V.Sea())Detail=TEXT("this vehicle may leave the deck");
            if(!Detail.IsEmpty()) Warning=FString::Printf(TEXT("Section %d  /  %s"),I+1,*Detail);
        }
        if(!Study.Tiles.IsEmpty())for(int I=0;I<Study.Tiles.Num();I+=8) {
            auto& T=Study.Tiles[I];
            if(T.P.Z<0 || T.P.Size()>23000){Warning=TEXT("Course leaves the playable area");break;}
            if(T.P.Z<220 && T.P.Z<Island.HeightAt(T.P.X,T.P.Y)-1.){Warning=TEXT("Course intersects terrain or a building");break;}
        }
    }
    auto& Tiles=WorkshopPage==1?Generated.Tiles:Study.Tiles;
    if(!Scene||Tiles.Num()<2)return;
    int Lo=SelectAnchor>=0?FMath::Min(Edit,SelectAnchor):Edit, Hi=SelectAnchor>=0?FMath::Max(Edit,SelectAnchor):Edit;
    FBox Bounds(ForceInit);
    FGeo Trim;
    for(int J=0;J+1<Tiles.Num();++J) {
        auto& A=Tiles[J];auto& B=Tiles[J+1];
        if(WorkshopPage==1 || (A.Piece>=Lo&&A.Piece<=Hi))Bounds+=A.P;
        if(WorkshopPage==1||A.Piece<Lo||A.Piece>Hi||A.Gap)continue;
        for(int Sign:{-1,1}) {
            FVector U=A.P+A.Q.GetUpVector()*1.27+A.Q.GetRightVector()*(A.Half*Sign);
            FVector W=B.P+B.Q.GetUpVector()*1.27+B.Q.GetRightVector()*(A.Half*Sign);
            Trim.Beam(U,W,.16,FColor(225,255,31));
        }
    }
    if(Bounds.IsValid){PreviewPivot=Bounds.GetCenter();PreviewRadius=FMath::Clamp(Bounds.GetExtent().Size()*1.4,38.,11000.);}
    if(WorkshopPage==2)FrameObject(Trim);
    if(WorkshopPage==3)PathOriginAt(Edit,PathOrigin);
    if(!Highlight.IsValid())Highlight=Surface(Scene,false);
    Highlight->ClearAllMeshSections();
    Trim.Upload(Highlight.Get(),0,EMat::Lamp);
}
void FSession::WorkshopCamera() {
    if(Draft.OnMap){Chart().Camera(*this);return;}
    FVector D=FVector(FMath::Cos(PreviewAngle)*FMath::Cos(PreviewHeight),FMath::Sin(PreviewAngle)*FMath::Cos(PreviewHeight),FMath::Sin(PreviewHeight));
    CamPos=PreviewPivot+D*(PreviewRadius*1.65*PreviewZoom);
    CamRot=(PreviewPivot-CamPos).ToOrientationQuat()*FQuat(FVector::UpVector,-.25);
    if(Survey){CamPos=SurveyEye;CamRot=SurveyAngles.Quaternion();}
    CamFov=70;
    Dome->SetWorldLocation(CamPos*100);
    PreviewRoad.Advance(Total,Delta);PreviewRoad.Render();
}
bool FSession::WorkshopKeys() {
    auto Tap=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    bool Ctrl=PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl);
    bool Shift=PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift);
    if(NamingTrack){HandleName();return true;}
    if(Draft.OnMap)return Chart().Keys(*this);
    if(Survey)return SurveyKeys();
    if(!WorkshopPage&&!Ctrl&&(Tap(EKeys::F)||Tap(EKeys::Gamepad_Special_Left))){EnterSurvey();return true;}
    if(!WorkshopPage&&Tap(EKeys::Home)){FocusRoad();return true;}
    if(!WorkshopPage&&Shift&&Tap(EKeys::F5)){SectionRun();return true;}
    if(!Ctrl&&!WorkshopPage&&Tap(EKeys::U)){Cursor=Cursor<40?40:2;Refresh();return true;}
    if(!Ctrl&&!WorkshopPage&&Tap(EKeys::M)){Chart().Toggle(*this);return true;}
    if(!WorkshopPage&&Tap(EKeys::F6)){Chart().StartDrive(*this,true);return true;}
    if(Tap(EKeys::F2)&&WorkshopPage!=1){StartNaming(false);return true;}
    if(Ctrl&&Shift&&Tap(EKeys::S)&&WorkshopPage!=1){StartNaming(true);return true;}
    if(WorkshopPage==3&&CurvePointer())return true;
    if(!Ctrl&&Tap(EKeys::B)&&!WorkshopPage){OpenCurve();return true;}
    if(WorkshopPointer())return true;
    if(!Ctrl&&Tap(EKeys::O)&&WorkshopPage==0){OpenObjects();return true;}
    if(WorkshopPage && (Tap(EKeys::Escape)||Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::RightMouseButton)||(!Ctrl&&Tap(EKeys::O)&&WorkshopPage==2)||(!Ctrl&&Tap(EKeys::B)&&WorkshopPage==3))){
        const bool ResetGeometry=WorkshopPage==1;
        Generated={};Cursor=WorkshopPage==1?1:WorkshopPage==3?32:31;WorkshopPage=0;Refresh();WorkshopPreview(ResetGeometry);return true;
    }
    if(WorkshopPage==3) {
        if(Tap(EKeys::LeftBracket)||Tap(EKeys::RightBracket)){CurveAction(0,Tap(EKeys::RightBracket)?1:-1,true);return true;}
        if(Ctrl&&Tap(EKeys::Z)){CurveAction(10,1,true);return true;}
        if(Ctrl&&Tap(EKeys::Y)){CurveAction(11,1,true);return true;}
        if(Tap(EKeys::F5)||(Ctrl&&Tap(EKeys::S))) {
            WorkshopPage=0;WorkshopAction(Tap(EKeys::F5)?0:12,1,true);
            if(Screen==EScreen::Creator){WorkshopPage=3;Refresh();}
            return true;
        }
    }
    if(WorkshopPage==2) {
        if(Tap(EKeys::LeftBracket)||Tap(EKeys::RightBracket)){ObjectAction(1,Tap(EKeys::RightBracket)?1:-1,true);return true;}
        if(Tap(EKeys::Insert)){ObjectAction(0,1,true);return true;}
        if(Tap(EKeys::Delete)){ObjectAction(15,1,true);return true;}
        if(Ctrl&&Tap(EKeys::D)){ObjectAction(13,1,true);return true;}
        if(Ctrl&&Tap(EKeys::C)){ObjectAction(16,1,true);return true;}
        if(Ctrl&&Tap(EKeys::V)){ObjectAction(17,1,true);return true;}
        if((Ctrl&&(Tap(EKeys::S)||Tap(EKeys::Z)||Tap(EKeys::Y)))||Tap(EKeys::F5)) {
            const int Cmd=Tap(EKeys::F5)?0:Tap(EKeys::S)?12:Tap(EKeys::Z)?14:15;
            WorkshopPage=0;WorkshopAction(Cmd,1,true);
            if(Screen==EScreen::Creator){WorkshopPage=2;WorkshopPreview(false);Refresh();}
            return true;
        }
    }
    if(!WorkshopPage) {
        if(Ctrl) {
            const FKey Keys[]={EKeys::C,EKeys::V,EKeys::D,EKeys::Z,EKeys::Y,EKeys::S,EKeys::O};
            const int Ids[]={29,30,10,14,15,12,13};
            for(int I=0;I<7;++I)if(Tap(Keys[I])){WorkshopAction(Ids[I],1,true);return true;}
        }
        if(Tap(EKeys::F5)){WorkshopAction(0,1,true);return true;}
        if(Tap(EKeys::Delete)){WorkshopAction(11,1,true);return true;}
        if(Tap(EKeys::Insert)){WorkshopAction(9,1,true);return true;}
        if(Tap(EKeys::LeftBracket)||Tap(EKeys::RightBracket)) {
            if(Shift&&SelectAnchor<0)SelectAnchor=Edit;
            else if(!Shift)SelectAnchor=-1;
            Edit=FMath::Clamp(Edit+(Tap(EKeys::RightBracket)?1:-1),0,Draft.Parts.Num()-1);
            WorkshopPreview(false);Refresh();return true;
        }
    }
    bool Orbit=PC->IsInputKeyDown(EKeys::MiddleMouseButton);
    if(Orbit) {
        float DX,DY;PC->GetInputMouseDelta(DX,DY);
        PreviewAngle+=DX*.008;PreviewHeight=FMath::Clamp(PreviewHeight+DY*.007f,-.9f,1.54f);
    }
    PreviewAngle+=Delta*(PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX)*1.5+PC->IsInputKeyDown(EKeys::E)-PC->IsInputKeyDown(EKeys::Q));
    if(Tap(EKeys::Add)||Tap(EKeys::Equals)||(Ctrl&&Tap(EKeys::MouseScrollUp))){PreviewZoom=FMath::Max(.22f,PreviewZoom*.82f);return true;}
    if(Tap(EKeys::Subtract)||Tap(EKeys::Hyphen)||(Ctrl&&Tap(EKeys::MouseScrollDown))){PreviewZoom=FMath::Min(4.f,PreviewZoom*1.2f);return true;}
    return Orbit;
}
void FSession::WorkshopAction(int C,int D,bool Accept) {
    if(Draft.OnMap){Chart().Action(*this,C,D,Accept);return;}
    if(!WorkshopPage&&C==46){if(Accept)SectionRun();return;}
    if(!WorkshopPage&&C==47){if(Accept)EnterSurvey();return;}
    if(!WorkshopPage&&C==48){if(Accept)FocusRoad();return;}
    if(!WorkshopPage&&C==38){if(Accept)Chart().Toggle(*this);return;}
    if(!WorkshopPage&&C==39){if(Accept)Chart().StartDrive(*this,true);return;}
    using namespace Creation;
    auto Adjust=[&](int& V,int Min,int Max){V=Min+Ring(V-Min+D,Max-Min+1);};
    auto Remember=[&](){Undo.Add(Draft);if(Undo.Num()>64)Undo.RemoveAt(0);Redo.Reset();};
    auto Cycle=[&](FString& Vehicle,bool AllowOff) {
        if(AllowOff) {
            if(Vehicle.IsEmpty()&&D>0){Vehicle=TEXT("?");return;}
            if(Vehicle==TEXT("?")) {if(D<0){Vehicle.Reset();return;}Vehicle.Reset();}
            else if(D<0&&Id(Vehicle)==0&&!Vehicle.IsEmpty()){Vehicle=TEXT("?");return;}
        }
        int N=Vehicle.IsEmpty()?-1:Id(Vehicle);
        for(int Count=0;Count<=Fleet.Num();Count++) {
            N=Ring(N+D+(AllowOff?1:0),Fleet.Num()+(AllowOff?1:0))-(AllowOff?1:0);
            if(N<0){Vehicle.Reset();return;}
            if(!Fleet[N].Air()&&!Fleet[N].Sea()&&Fleet[N].Kind!=EKind::Hover){Vehicle=Fleet[N].Id;return;}
        }
    };
    if(WorkshopPage==2){ObjectAction(C,D,Accept);return;}
    if(WorkshopPage==3){CurveAction(C,D,Accept);return;}
    if(C==34||C==35){if(Accept)StartNaming(C==35);return;}
    if(C==36){
        Remember();
        int ModeIndex=int(Draft.Mode)>=21?int(Draft.Mode)-8:int(Draft.Mode);
        do {Adjust(ModeIndex,0,15);}while(ModeIndex==4||ModeIndex==11||(ModeIndex==7&&!Study.Closed));
        Draft.Mode=EditableMode(ModeIndex>=13?ModeIndex+8:ModeIndex);WorkshopPreview();Refresh();return;
    }
    if(C==37){
        if(Accept){Remember();Draft=FBlueprintTrack();Draft.Parts.AddDefaulted();Edit=Cursor=0;SelectAnchor=-1;WorkshopPreview();Refresh();}
        return;
    }
    if(C==32){OpenCurve();return;}
    if(C==33) {
        if(Study.Closed){Remember();Adjust(Draft.CircuitLaps,1,30);WorkshopPreview();Refresh();}
        else if(Accept)CloseCircuit();
        return;
    }
    if(C==31){OpenObjects();return;}
    if(WorkshopPage) {
        switch(C) {
        case 0:if(Accept){
            Remember();Draft=NewCourse();WorkshopPage=0;Generated={};SelectAnchor=-1;Cursor=0;Edit=0;
            PreviewZoom=1;WorkshopPreview();
        }break;
        case 1:Adjust(Seed,0,99999);break;
        case 2:Adjust(GenSize,2,24);break;
        case 3:GenCircuit=!GenCircuit;break;
        case 4:Adjust(GenLevel,0,3);break;
        case 5: {
            TArray<FName> Classes;
            for(const auto& V:Fleet)if(!V.Air()&&!V.Sea()&&V.Kind!=EKind::Hover)Classes.AddUnique(V.RaceClass);
            const auto Class=Classes[Ring(Classes.IndexOfByKey(Fleet[Id(GenVehicle)].RaceClass)+D,Classes.Num())];
            for(const auto& V:Fleet)if(V.RaceClass==Class){GenVehicle=V.Id;break;}
        }break;
        case 6:Cycle(GenVehicle,false);break;
        case 7:Adjust(GenAltitude,0,3);break;
        case 8:Adjust(GenJumps,0,3);break;
        case 9:Adjust(GenTurns,0,3);break;
        case 10:Adjust(GenWidth,7,40);break;
        case 11:Adjust(GenStunts,0,3);break;
        case 12:Adjust(GenShifts,0,10);break;
        case 13:GenClassOnly=!GenClassOnly;break;
        case 14:Adjust(GenTheme,0,UE_ARRAY_COUNT(Places)-1);break;
        case 15:Adjust(GenDecor,0,3);break;
        case 16:Adjust(GenHazards,0,3);break;
        case 17:Adjust(GenSurface,0,UE_ARRAY_COUNT(Roadsets)-1);break;
        case 18:Adjust(GenRails,0,FDeckStyle::Barriers-1);break;
        case 19:Adjust(GenNeon,0,FTrackProp::Paints+1);break;
        case 20:if(Accept)Seed=FMath::RandRange(0,99999);break;
        case 21:WorkshopPage=0;Cursor=1;WorkshopPreview();break;
        }
        if(WorkshopPage==1){Generated=NewCourse().Build();WorkshopPreview();}
        else Generated={};
        Refresh();return;
    }
    if(C==0) {
        if(Accept&&Study.Gates.Num()>=2) {
            if(Draft.Parts.ContainsByPredicate([](const auto& P){return P.Type==TEXT("Bezier")&&!P.Path.Valid();})){Notify(TEXT("Repair the marked curve first"));return;}
            if(Study.Tiles.Num()>20000){Notify(TEXT("Shorten the course before playtesting"));return;}
            Selected=Id(Draft.Vehicle);
            LoadRoute(Study,true);
        }
        return;
    }
    int Lo=SelectAnchor>=0?FMath::Min(Edit,SelectAnchor):Edit,Hi=SelectAnchor>=0?FMath::Max(Edit,SelectAnchor):Edit;
    bool Rebuild=false;
    if(C==1){WorkshopPage=1;Cursor=0;GenVehicle=Draft.Vehicle;Generated=NewCourse().Build();PreviewZoom=.76f;Rebuild=true;}
    else if(C==2){SelectAnchor=-1;Adjust(Edit,0,Draft.Parts.Num()-1);}
    else if(C==16||((C==12||C==13)&&!Accept))Adjust(SaveSlot,0,23);
    else if(C==12) {
        SaveLayout();
    } else if(C==13) {
        FString Raw;
        FBlueprintTrack Imported;
        FCourse Check;
        if(FFileHelper::LoadFileToString(Raw,*WorkshopFile())&&ExternalCourse(Raw,Check,&Imported)) {
            if(Imported.OnMap){const int Slot=SaveSlot;Chart().Load(*this,MoveTemp(Imported));SaveSlot=Slot;Refresh();Notify(TEXT("Track loaded"));return;}
            Remember();Draft=MoveTemp(Imported);SelectAnchor=-1;Edit=0;Rebuild=true;Notify(TEXT("Track loaded"));
        }else Notify(TEXT("Slot is empty or invalid"));
    } else if(C==14||C==15) {
        auto& From=C==14?Undo:Redo;auto& To=C==14?Redo:Undo;
        if(From.Num()){To.Add(Draft);Draft=From.Pop();SelectAnchor=-1;Rebuild=true;}
    } else if(C==17)Adjust(Snap,0,2);
    else if(C>=40&&C<=45) {
        if(C==45&&!Accept)return;
        Remember();Rebuild=true;
        auto Style=Draft.Parts[Edit].Style;
        if(C==40)Style.Material=Ring(Style.Material+D,FDeckStyle::Finishes);
        if(C==41)Style.Edge=Ring(Style.Edge+D,FDeckStyle::Barriers);
        if(C==42)Style.Neon=Ring(Style.Neon+D,FTrackProp::Paints+1);
        if(C==43)Style.Gravity=Ring(FMath::RoundToInt(Style.Gravity*.1f)+D,21)*10;
        if(C==44)Style.Magnet=Ring(FMath::RoundToInt(Style.Magnet*.1f)+D,11)*10;
        for(int J=Lo;J<=Hi;++J){
            auto& Target=Draft.Parts[J].Style;
            if(C==40)Target.Material=Style.Material;
            if(C==41)Target.Edge=Style.Edge;
            if(C==42)Target.Neon=Style.Neon;
            if(C==43)Target.Gravity=Style.Gravity;
            if(C==44)Target.Magnet=Style.Magnet;
            if(C==45)Target=FDeckStyle();
        }
    }
    else if(C==29) {Clipboard.Reset();Clipboard.Append(Draft.Parts.GetData()+Lo,Hi-Lo+1);Notify(TEXT("Sections copied"));}
    else {
        Remember();Rebuild=true;
        if(C==9||C==10||C==30) {
            TArray<FPiece> Insert;
            if(C==9)Insert.AddDefaulted();
            if(C==10)Insert.Append(Draft.Parts.GetData()+Lo,Hi-Lo+1);
            if(C==30)Insert=Clipboard;
            int PropsCount=Draft.ObjectCount();
            for(const auto& Part:Insert)PropsCount+=Part.Objects.Num();
            if(Draft.Parts.Num()+Insert.Num()>200||PropsCount>256){Undo.Pop();Notify(TEXT("Track limit    /    200 sections and 256 objects"));return;}
            if(Insert.Num()){Draft.Parts.Insert(Insert,Hi+1);Edit=Hi+1;SelectAnchor=-1;}
        } else if(C==11) {
            if(Draft.Parts.Num()>Hi-Lo+1)Draft.Parts.RemoveAt(Lo,Hi-Lo+1);
            Edit=Lo;SelectAnchor=-1;
        } else if(C==23)Cycle(Draft.Vehicle,false);
        else if(C>=24&&C<=26)Draft.Start[C-24]=FMath::Clamp(Draft.Start[C-24]+D*(Snap==2?.5:20.),C==26?0.:-8000.,C==26?2500.:8000.);
        else if(C==27)Draft.Heading=FMath::UnwindDegrees(Draft.Heading+D*(Snap==2?1.f:15.f));
        else for(int J=Lo;J<=Hi;++J) {
            auto& P=Draft.Parts[J];
            if(C==3) {
                int K=0;for(int I=0;I<UE_ARRAY_COUNT(Shapes);I++)if(P.Type==Shapes[I])K=I;
                P.Type=Shapes[Ring(K+D,UE_ARRAY_COUNT(Shapes))];P.Angle=P.Bank=0;P.Length=160;
                if(P.Type==TEXT("Curve")||P.Type==TEXT("Spline")){P.Angle=60;P.Bank=24;P.Length=210;}
                if(P.Type==TEXT("Helix")){P.Angle=360;P.Bank=38;P.Length=1020;}
                if(P.Type==TEXT("Loop")||P.Type==TEXT("Wall")||P.Type==TEXT("Roll"))P.Length=350;
                if(P.Type==TEXT("Jump"))P.Length=185;
                if(P.Type==TEXT("Plunge")){P.Length=1200;P.Angle=60;}
                if(P.Type==TEXT("Bezier"))P.Length=P.Path.Length();
            }
            if(C==4) {
                const float NewLength=FMath::Clamp(P.Length+D*(Snap==2?1:10),P.Type==TEXT("Plunge")?650.f:20.f,3000.f);
                if(P.Type==TEXT("Bezier")) {
                    auto Path=P.Path;
                    for(auto& Pt:Path.Point)Pt*=NewLength/FMath::Max(1.f,P.Length);
                    if(Path.Valid()){P.Path=Path;P.Length=Path.Length();}
                } else P.Length=NewLength;
            }
            if(C==5)P.Width=FMath::Clamp(P.Width+D*(Snap==2?.5f:2.f),6.f,48.f);
            if(C==6&&P.Type==TEXT("Bezier"))Notify(TEXT("Press B to edit the curve handles"));
            else if(C==6)P.Angle=FMath::Clamp(P.Angle+D*(Snap==2?1:5),-720.f,720.f);
            if(C==7)P.Bank=FMath::Clamp(P.Bank+D*(Snap==2?1:5),-92.f,92.f);
            if(C==8)Cycle(P.Change,true);
            if(C>=18&&C<=22) {
                if(!Snap)Snap=1;
                if(C<=20)P.Shift[C-18]=FMath::Clamp(P.Shift[C-18]+D*OffsetStep(Snap).X,-225.,225.);
                if(C==21)P.Yaw=FMath::UnwindDegrees(P.Yaw+D*(Snap==1?5.f:1.f));
                if(C==22)P.Tilt=FMath::Clamp(P.Tilt+D*(Snap==1?5.f:1.f),-90.f,90.f);
            }
            if(C==28){P.Shift=FVector::ZeroVector;P.Tilt=P.Yaw=0;}
        }
    }
    WorkshopPreview(Rebuild);Refresh();
}
}
