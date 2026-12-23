#include "IslandEditor.h"
#include "Session.h"
#include "Navigation.h"
#include "Algo/Reverse.h"
#include "Misc/FileHelper.h"
#include "GameFramework/PlayerController.h"

namespace OD {
bool FIslandEditor::Trace(FSession& G,const FVector& Start,const FVector& End,TArray<FGate>& Out)const {
    if(!G.Nav||FVector::Dist2D(Start,End)<22.)return false;
    // Retain the player's waypoint even when trying alternative routes.
    auto Preserve=MoveTemp(G.Nav->Line);
    // Prefer a new block on the return leg. A shared approach or a bridge
    // stays usable when it is the only practical way through.
    TSet<FIntVector> Used;
    auto Cell=[](const FVector& P){return FIntVector(FMath::RoundToInt(P.X/22.),FMath::RoundToInt(P.Y/22.),FMath::RoundToInt(P.Z/6.));};
    const auto& Prior=G.Draft.Markers;
    for(int I=1;I<Prior.Num();++I) {
        const FVector A=Prior[I-1].P,B=Prior[I].P;
        if(FMath::Abs(B.Z-A.Z)>70.)continue;
        const int N=FMath::Clamp(FMath::CeilToInt(FVector::Dist(A,B)/10.),1,140);
        for(int K=0;K<=N;++K)Used.Add(Cell(FMath::Lerp(A,B,double(K)/N)));
    }
    TSet<int32> Avoid;
    if(!Used.IsEmpty())for(int I=0;I<G.Nav->Nodes.Num();++I)if(Used.Contains(Cell(G.Nav->Nodes[I].P)))Avoid.Add(I);
    const bool Found=G.Nav->Route(Start,End,&Avoid);
    auto Path=MoveTemp(G.Nav->Line);
    G.Nav->Line=MoveTemp(Preserve);
    if(!Found||Path.Num()<2)return false;
    // Pull a cord around the bends, keeping the straight stretches sparse.
    TArray<int> Keep;Keep.Add(0);
    for(int I=1;I+1<Path.Num();++I) {
        const int Prev=Keep.Last();
        if(FVector::DistSquared(Path[Prev],Path[I])<15.*15.)continue;
        const auto A=Path[Prev],B=Path[I+1];
        bool Important=FVector::DistSquared(A,B)>230.*230.;
        for(int K=Prev+1;!Important&&K<=I;++K)
            Important=FMath::PointDistToSegmentSquared(Path[K],A,B)>3.8*3.8;
        if(Important&&FVector::DistSquared(Path[I],End)>16.*16.)Keep.Add(I);
    }
    Keep.Add(Path.Num()-1);
    for(int I=1;I<Keep.Num();++I) {
        const FVector A=Path[Keep[I-1]],B=Path[Keep[I]];
        int Count=FMath::Clamp(FMath::CeilToInt(FVector::Dist(A,B)/220.),1,150);
        for(int J=1;J<=Count;++J) {
            if(J==Count&&I+1==Keep.Num())break;
            FGate Gate;Gate.P=FMath::Lerp(A,B,double(J)/Count);
            Gate.Radius=FMath::Clamp(Radius,8.f,22.f);
            Out.Add(Gate);
        }
    }
    return true;
}
void FIslandEditor::Add(FSession& G,FVector Position,bool WithRoads) {
    auto& Markers=G.Draft.Markers;
    if(!Markers.IsValidIndex(G.Edit))return;
    const FVector Prev=Markers[G.Edit].P;
    if(FVector::DistSquared(Prev,Position)<4.){G.Notify(TEXT("Place the new gate at least two metres away"));return;}
    TArray<FGate> Work;
    if(Follow&&WithRoads&&Placement==EPlacement::Road&&!Trace(G,Prev,Position,Work)){
        G.Notify(TEXT("No connecting road found. Use direct placement."));return;
    }
    FGate Next;Next.P=Position;Next.Radius=Radius;Work.Add(Next);
    if(Markers.Num()+Work.Num()>2048){G.Notify(TEXT("Checkpoint limit reached"));return;}
    SavePoint(G);Markers.Insert(Work,G.Edit+1);G.Edit+=Work.Num();G.SelectAnchor=-1;
    Refresh(G);
}
void FIslandEditor::Guide(FSession& G,int Direction,bool Multi) {
    if(Multi&&G.SelectAnchor<0)G.SelectAnchor=G.Edit;
    if(!Multi)G.SelectAnchor=-1;
    G.Edit=Wrap(G.Edit+Direction,G.Draft.Markers.Num());
    Radius=G.Draft.Markers[G.Edit].Radius;
    if(Placement==EPlacement::Height||Placement==EPlacement::Submerged)PlaneZ=G.Draft.Markers[G.Edit].P.Z;
    Frame(G,false);G.Refresh();
}
void FIslandEditor::Action(FSession& G,int Row,int D,bool Confirm) {
    auto& Plan=G.Draft;auto& Gates=Plan.Markers;
    if(!Gates.IsValidIndex(G.Edit))return;
    auto& M=Gates[G.Edit];
    const bool Shift=G.PC&&(G.PC->IsInputKeyDown(EKeys::LeftShift)||G.PC->IsInputKeyDown(EKeys::RightShift));
    const double Step=D*(Shift?10.:1.);
    const int Lo=G.SelectAnchor>=0?FMath::Min(G.Edit,G.SelectAnchor):G.Edit;
    const int Hi=G.SelectAnchor>=0?FMath::Max(G.Edit,G.SelectAnchor):G.Edit;
    if(Row==MapRows::Play){if(Confirm)Test(G);return;}
    if(Row==MapRows::Point){Guide(G,D,Shift);return;}
    if(Row==MapRows::Module){if(Confirm)Toggle(G);return;}
    if(Row==MapRows::New){if(Confirm)Begin(G,true);return;}
    if(Row==MapRows::Name||Row==MapRows::SaveAs){if(Confirm)G.StartNaming(Row==MapRows::SaveAs);return;}
    if(Row==MapRows::Frame){Frame(G,true);return;}
    if(Row==MapRows::Travel) {
        auto& Landmarks=G.Nav->Landmarks;
        if(!Landmarks.Num())return;
        if(!Confirm)TravelSpot=Wrap(TravelSpot+D,Landmarks.Num());
        Pivot=Landmarks[TravelSpot].P;Azimuth=Landmarks[TravelSpot].Q.Rotator().Yaw;Range=265.f;Elevation=61.f;
        NextPick=0;G.Refresh();return;
    }
    if(Row==MapRows::Save||Row==MapRows::Load) {
        if(!Confirm){G.SaveSlot=Wrap(G.SaveSlot+D,24);G.Refresh();return;}
        if(Row==MapRows::Save){
            if(!Reason.IsEmpty()){G.Notify(Reason);return;}
            G.SaveLayout();G.Refresh();return;
        }
        FString Source;FCourse Course;FBlueprintTrack Copy;
        if(!FFileHelper::LoadFileToString(Source,*G.WorkshopFile())||!G.ExternalCourse(Source,Course,&Copy)) {
            G.Notify(TEXT("Slot is empty or invalid"));return;
        }
        const int Slot=G.SaveSlot;Load(G,MoveTemp(Copy));G.SaveSlot=Slot;G.Refresh();G.Notify(TEXT("Track loaded"));return;
    }
    if(Row==MapRows::Record){if(Confirm)StartDrive(G,false);return;}
    if(Row==MapRows::Undo||Row==MapRows::Redo) {
        auto& From=Row==MapRows::Undo?G.Undo:G.Redo;auto& To=Row==MapRows::Undo?G.Redo:G.Undo;
        if(From.Num()){To.Add(Plan);Plan=From.Pop();G.SelectAnchor=-1;Refresh(G);}
        return;
    }
    if(Row==MapRows::Placement) {
        Placement=EPlacement(Wrap(int(Placement)+D,int(EPlacement::Count)));
        if(Placement==EPlacement::Height)PlaneZ=M.P.Z>25.?float(M.P.Z):110.f;
        if(Placement==EPlacement::Submerged)PlaneZ=M.P.Z< -1.?float(M.P.Z):-14.f;
        if(Placement!=EPlacement::Road)Follow=false;
        if(Placement==EPlacement::Height||Placement==EPlacement::Submerged)Pivot.Z=PlaneZ;
        if(Placement==EPlacement::Sea)Pivot.Z=0.;
        NextPick=0;G.Refresh();return;
    }
    if(Row==MapRows::Roads){Follow=!Follow;if(Follow)Placement=EPlacement::Road;G.Refresh();return;}
    if(Row==MapRows::Vehicle||Row==MapRows::Start) {
        if(Row==MapRows::Vehicle&&!G.Edit){G.Notify(TEXT("Choose the start vehicle for gate 1"));return;}
        SelectCar(G,Row==MapRows::Start);return;
    }
    if(Row==MapRows::Add) {
        if(!Confirm)return;
        FVector Destination=Point;
        if(!Valid&&!Pick(G,(Pivot-G.CamPos).GetSafeNormal(),Destination)){
            G.Notify(TEXT("No suitable surface at this location"));return;
        }
        if(FVector::DistSquared(M.P,Destination)<16.) {
            const auto Aim=M.P+G.Study.Gates[G.Edit].X()*FMath::Max(48.f,Radius*3.f);
            if(!Pick(G,(Aim-G.CamPos).GetSafeNormal(),Destination)){G.Notify(TEXT("Pan towards the next gate first"));return;}
        }
        if(Placement==EPlacement::Height||Placement==EPlacement::Submerged)Destination.Z=PlaneZ;
        if(Placement==EPlacement::Sea)Destination.Z=0;
        Add(G,Destination);return;
    }
    if(Row==MapRows::Copy||Row==MapRows::Duplicate) {
        Clipboard.Reset();Clipboard.Append(Gates.GetData()+Lo,Hi-Lo+1);
        if(Row==MapRows::Copy){G.Notify(TEXT("Checkpoints copied"));G.Refresh();return;}
    }
    if(Row==MapRows::Duplicate||Row==MapRows::Paste) {
        if(!Clipboard.Num()||Gates.Num()+Clipboard.Num()>2048){G.Notify(TEXT("No space or clipboard empty"));return;}
        FVector Origin=Row==MapRows::Paste&&Valid?Point:Gates[Hi].P+G.Study.Gates[Hi].X()*FMath::Max(46.f,Radius*3.1f);
        auto Items=Clipboard;for(auto& Item:Items)Item.P+=Origin-Clipboard[0].P;
        SavePoint(G);Gates.Insert(Items,Hi+1);G.SelectAnchor=Items.Num()>1?Hi+1:-1;G.Edit=Hi+Items.Num();Refresh(G);return;
    }
    if(Row==MapRows::Delete) {
        if(!Confirm)return;
        if(Hi-Lo+1>=Gates.Num()){G.Notify(TEXT("Keep one checkpoint for the start"));return;}
        SavePoint(G);Gates.RemoveAt(Lo,Hi-Lo+1);Gates[0].Change.Reset();G.Edit=FMath::Min(Lo,Gates.Num()-1);G.SelectAnchor=-1;
        Refresh(G);return;
    }
    if(Row==MapRows::FinishRoad) {
        TArray<FGate> Work;
        if(!Confirm)return;
        if(Gates.Num()<2||!Trace(G,Gates.Last().P,Gates[0].P,Work)||Gates.Num()+Work.Num()>2048){G.Notify(TEXT("No return road found"));return;}
        SavePoint(G);Gates.Append(Work);Plan.Closed=true;G.Edit=Gates.Num()-1;G.SelectAnchor=-1;Refresh(G);Frame(G,true);return;
    }
    if(Row==MapRows::Reverse) {
        if(!Confirm)return;
        if(Gates.ContainsByPredicate([](const FGate& A){return A.Change==TEXT("?");})){G.Notify(TEXT("Choose fixed vehicles before reversing"));return;}
        SavePoint(G);
        FString Vehicle=Plan.Vehicle;
        for(auto& Gate:Gates) {
            if(!Gate.Change.IsEmpty())Swap(Gate.Change,Vehicle);
            Gate.FixedRotation=false;Gate.Launch=FVector2D::ZeroVector;
            if(Gate.HasBank())Gate.BankTarget=-Gate.BankTarget;
        }
        Algo::Reverse(Gates);
        Gates[0].Touchdown=false;
        if(!Gates[0].Change.IsEmpty()){Vehicle=Gates[0].Change;Gates[0].Change.Reset();}
        Plan.Vehicle=Vehicle;G.Edit=Gates.Num()-1-G.Edit;G.SelectAnchor=-1;
        Refresh(G);G.Notify(TEXT("Reversed route and cleared directional launches"));return;
    }
    if(Row==MapRows::Touchdown){
        if(!G.Edit){G.Notify(TEXT("Select a checkpoint after the start"));return;}
        const auto& Model=G.Fleet[G.Id(Plan.Vehicle)];
        const bool TurnOn=!Gates[G.Edit].Touchdown;
        if(TurnOn&&(Model.Kind!=EKind::Heli||Model.Ability==TEXT("airship")||Model.Ability==TEXT("jetpack"))){
            G.Notify(TEXT("Choose a helicopter as the start vehicle"));return;
        }
        SavePoint(G);
        for(int I=FMath::Max(1,Lo);I<=Hi;++I) {
            auto& Landing=Gates[I];
            Landing.Touchdown=TurnOn;
            Landing.FixedRotation=false;
            if(!TurnOn)continue;
            Landing.BankTarget=999;Landing.Change.Reset();Landing.Launch=FVector2D::ZeroVector;
            Landing.Radius=FMath::Clamp(Landing.Radius,4.f,20.f);
            auto Hit=G.Island.Probe(Landing.P+FVector::UpVector*3.,FVector::DownVector,850.);
            if(Hit.Hit&&Hit.Surface!=ESurface::Water)Landing.P.Z=Hit.Point.Z;
        }
        if(TurnOn){Plan.Mode=EMode::Trial;Plan.Tag=TEXT("pads");G.Notify(TEXT("Touchdown added    /    Helicopter time trial"));}
        else if(!Gates.ContainsByPredicate([](const FGate& A){return A.Touchdown;}))Plan.Tag.Reset();
        Refresh(G);return;
    }
    SavePoint(G);
    if(Row==MapRows::Type) {
        int Rule=int(Plan.Mode)>=21?int(Plan.Mode)-8:int(Plan.Mode);
        do {Rule=Wrap(Rule+D,16);}while(Rule==4||Rule==12||(Rule==7&&!Plan.Closed));
        Plan.Mode=EditableMode(Rule>=13?Rule+8:Rule);
    } else if(Row==MapRows::Circuit)Plan.Closed=!Plan.Closed;
    else if(Row==MapRows::Laps){Plan.Closed=true;Plan.CircuitLaps=1+Wrap(Plan.CircuitLaps-1+D,30);}
    else if(Row==MapRows::Rule)Plan.Tag=Plan.Tag==TEXT("rebound")?FString():FString(TEXT("rebound"));
    else for(int I=Lo;I<=Hi;++I) {
        auto& A=Gates[I];
        if(Row==MapRows::Radius){A.Radius=FMath::Clamp(float(A.Radius+Step),2.f,230.f);Radius=A.Radius;}
        if(Row==MapRows::Altitude) {
            A.P.Z=FMath::Clamp(A.P.Z+Step,-65.,8000.);
            PlaneZ=A.P.Z;
        }
        if(Row==MapRows::Bank) {
            // Off, level, right bank through inverted, then left bank to Off.
            const int Choice=A.HasBank()?Wrap(FMath::RoundToInt(A.BankTarget/15.f),24)+1:0;
            const int Next=Wrap(Choice+D,25);
            A.BankTarget=Next?FMath::UnwindDegrees((Next-1)*15.f):999.f;
        }
        if(Row==MapRows::X||Row==MapRows::Y)A.P[Row-MapRows::X]=FMath::Clamp(A.P[Row-MapRows::X]+Step,-18000.,18000.);
        if(Row==MapRows::Lift)A.Launch.Y=FMath::Clamp(A.Launch.Y+Step,0.,100.);
        if(Row==MapRows::Push)A.Launch.X=FMath::Clamp(A.Launch.X+Step,0.,150.);
        if(Row>=MapRows::Heading&&Row<=MapRows::AutoFacing) {
            auto F=G.Study.Gates[I].Q.Rotator();
            if(Row==MapRows::Heading)F.Yaw+=Step*3;
            if(Row==MapRows::Pitch)F.Pitch=FMath::Clamp(F.Pitch+Step*3,-89.,89.);
            if(Row==MapRows::Roll)F.Roll+=Step*3;
            A.FixedRotation=Row!=MapRows::AutoFacing||!A.FixedRotation;A.Q=F.Quaternion();
        }
    }
    Refresh(G);
}
}
