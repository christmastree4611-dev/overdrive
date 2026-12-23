#include "IslandEditor.h"
#include "DashShared.h"
#include "TextEntry.h"
namespace OD {
void FIslandEditor::Filter(FSession& G,int Selection) {
    Vehicles.Reset();
    if(!ForStart&&ClassIndex==0&&Query.IsEmpty()){Vehicles.Add(-2);Vehicles.Add(-1);}
    for(int I=0;I<G.Fleet.Num();++I) {
        const auto& V=G.Fleet[I];
        if(ClassIndex&&V.RaceClass!=Classes[ClassIndex])continue;
        if(!Query.IsEmpty()&&!V.Name.Contains(Query)&&!V.Class.Contains(Query)&&!V.Id.Contains(Query)&&!V.RaceClass.ToString().Contains(Query))continue;
        Vehicles.Add(I);
    }
    VehicleIndex=FMath::Max(0,Vehicles.IndexOfByKey(Selection));
    VehicleScroll=FMath::Clamp(VehicleIndex-5,0,FMath::Max(0,Vehicles.Num()-12));
}
void FIslandEditor::SelectCar(FSession& G,bool First) {
    ForStart=First;ClassIndex=0;VehicleMenu=true;Searching=false;Query.Reset();
    Classes.Reset();Classes.Add(NAME_None);
    for(const auto& V:G.Fleet)Classes.AddUnique(V.RaceClass);
    const auto& Current=First?G.Draft.Vehicle:G.Draft.Markers[G.Edit].Change;
    Filter(G,Current.IsEmpty()?-2:Current==TEXT("?")?-1:G.Id(Current));
}
void FIslandEditor::ChooseCar(FSession& G) {
    if(!Vehicles.IsValidIndex(VehicleIndex))return;
    const int Car=Vehicles[VehicleIndex];SavePoint(G);
    auto& Plan=G.Draft;
    if(ForStart&&Car>=0) {
        Plan.Vehicle=G.Fleet[Car].Id;
        Radius=Suggested(G.Fleet[Car]);Plan.Markers[0].Radius=Radius;
        if(Plan.Markers.Num()==1)Placement=G.Fleet[Car].Air()?EPlacement::Height:G.Fleet[Car].Sea()?EPlacement::Sea:EPlacement::Road;
        if(Plan.Tag==TEXT("airshow")&&G.Fleet[Car].Kind!=EKind::Plane&&G.Fleet[Car].Kind!=EKind::Jet)Plan.Tag.Reset();
    } else {
        Plan.Markers[G.Edit].Change=Car==-2?FString():Car==-1?FString(TEXT("?")):G.Fleet[Car].Id;
        if(Car>=0)Radius=Suggested(G.Fleet[Car]);
    }
    VehicleMenu=Searching=false;Refresh(G);
}
bool FIslandEditor::VehicleKeys(FSession& G) {
    auto* PC=G.PC;
    auto Tap=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    const bool Cancel=Tap(EKeys::Escape)||Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::RightMouseButton);
    const bool Enter=Tap(EKeys::Enter)||Tap(EKeys::Gamepad_FaceButton_Bottom);
    if(Searching) {
        if(Cancel||Enter||Tap(EKeys::Tab)){Searching=false;return true;}
        if(EditLabel(PC,Query,ReplaceQuery,19))Filter(G);
        return true;
    }
    if(Cancel){VehicleMenu=false;return true;}
    if(Enter){ChooseCar(G);return true;}
    if(Tap(EKeys::Tab)||Tap(EKeys::Gamepad_FaceButton_Left)){Searching=true;ReplaceQuery=true;return true;}
    if(Tap(EKeys::BackSpace)){Query.Reset();ClassIndex=0;Filter(G);return true;}
    int ClassStep=int(Tap(EKeys::Right)||Tap(EKeys::D)||Tap(EKeys::Gamepad_RightShoulder)||Tap(EKeys::Gamepad_DPad_Right))-
        int(Tap(EKeys::Left)||Tap(EKeys::A)||Tap(EKeys::Gamepad_LeftShoulder)||Tap(EKeys::Gamepad_DPad_Left));
    const int Step=int(Tap(EKeys::Down)||Tap(EKeys::S)||Tap(EKeys::Gamepad_DPad_Down)||Tap(EKeys::MouseScrollDown))-
        int(Tap(EKeys::Up)||Tap(EKeys::W)||Tap(EKeys::Gamepad_DPad_Up)||Tap(EKeys::MouseScrollUp))+
        12*(int(Tap(EKeys::PageDown)||Tap(EKeys::Gamepad_RightTrigger))-int(Tap(EKeys::PageUp)||Tap(EKeys::Gamepad_LeftTrigger)));
    if(Tap(EKeys::LeftMouseButton)) {
        float X,Y;int W,H;PC->GetViewportSize(W,H);
        if(W>0&&H>0&&PC->GetMousePosition(X,Y)) {
            const float Scale=FMath::Min(W/1440.f,H/900.f);
            X=(X-W*.5f)/Scale;Y=(Y-H*.5f)/Scale+352;
            if(FMath::Abs(X)>397||Y<0||Y>704){VehicleMenu=false;return true;}
            if(Y>61&&Y<109){
                if(X>45){Searching=true;ReplaceQuery=true;return true;}
                ClassStep=X< -166?-1:1;
            }
            if(Y>=122&&Y<122+12*42) {
                const int Hit=VehicleScroll+int((Y-122)/42);
                if(Vehicles.IsValidIndex(Hit)){VehicleIndex=Hit;ChooseCar(G);return true;}
            }
        }
    }
    if(ClassStep){ClassIndex=Wrap(ClassIndex+ClassStep,Classes.Num());Filter(G);}
    if(Step&&!Vehicles.IsEmpty()) {
        VehicleIndex=Wrap(VehicleIndex+Step,Vehicles.Num());
        VehicleScroll=FMath::Clamp(VehicleIndex-5,0,FMath::Max(0,Vehicles.Num()-12));
        G.Tone(440,.023);
    }
    return true;
}
void FIslandEditor::DrawCars(FSession& G,AODHUD& H,UCanvas* C) {
    using namespace Dash;
    FPage D(H,C);
    const float X=D.W*.5f-397,Y=D.Ht*.5f-352;
    D.Box(0,0,D.W,D.Ht,Dim(Ink,.67));D.Box(X,Y,794,704,Panel);D.Box(X,Y,794,4,Mint);
    D.Text(ForStart?FString(TEXT("Start vehicle")):FString::Printf(TEXT("Transform at gate %d"),G.Edit+1),X+24,Y+16,32,White);
    D.Text(FString::Printf(TEXT("%d / %d"),Vehicles.IsEmpty()?0:VehicleIndex+1,Vehicles.Num()),X+770,Y+23,22,Ash,1);
    D.Box(X+23,Y+61,402,48,Dim(White,.08));D.Box(X+444,Y+61,327,48,Searching?Mint:Dim(White,.08));
    D.Text(TEXT("<"),X+40,Y+70,24,Mint);D.Text(TEXT(">"),X+408,Y+70,24,Mint,1);
    D.Text(ClassIndex?Classes[ClassIndex].ToString():FString(TEXT("All classes")),X+222,Y+74,20,White,.5,330);
    D.Text(Searching?Query+TEXT("_"):Query.IsEmpty()?FString(TEXT("Tab    Search by name or class")):Query,X+458,Y+74,19,Searching?Ink:White,0,300);
    for(int I=VehicleScroll;I<FMath::Min(VehicleScroll+12,Vehicles.Num());++I) {
        const int Index=Vehicles[I];
        const float Row=Y+122+(I-VehicleScroll)*42;
        const bool Focus=I==VehicleIndex;
        D.Box(X+23,Row,748,39,Focus?Lemon:Dim(White,I%2?.046:.025));
        if(Index<0) {
            D.Text(Index==-2?TEXT("Keep current vehicle"):TEXT("Random vehicle"),X+67,Row+7,22,Focus?Ink:White);
            continue;
        }
        const auto& V=G.Fleet[Index];
        D.Box(X+38,Row+11,16,16,FLinearColor::FromSRGBColor(V.Paint));
        D.Text(V.Name,X+67,Row+7,22,Focus?Ink:White,0,285);
        D.Text(V.Class,X+372,Row+9,19,Focus?Ink:Ash,0,240);
        D.Text(FString::Printf(TEXT("%.0f km/h"),V.TopSpeed*3.6f),X+754,Row+9,19,Focus?Ink:Ash,1);
    }
    if(!Vehicles.Num())D.Text(TEXT("No matches. Press Backspace to reset filters."),X+397,Y+270,22,White,.5f);
    D.Text(Searching?TEXT("Enter  Finish search      Esc  Leave search"):TEXT("A / D  Class     PgUp / PgDn  Page     Enter  Apply     Esc  Cancel"),X+397,Y+650,19,Mint,.5f,738);
}
}
