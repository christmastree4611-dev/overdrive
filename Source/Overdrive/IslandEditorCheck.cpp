#include "IslandEditor.h"
#include "Session.h"
#if !UE_BUILD_SHIPPING
namespace OD {
void FIslandEditor::Inspect(FSession& G) {
    G.Warp(FVector(-319,-400,4.08),FQuat::Identity);G.Menu(EScreen::Creator);Toggle(G);
    G.Draft.Title=TEXT("Night Mail");G.Draft.Vehicle=TEXT("apex");
    Follow=true;Add(G,FVector(0.,-200.,4.05));Add(G,FVector(0,0,4.05));Add(G,FVector(-240,0,4.05));
    Action(G,MapRows::FinishRoad,1,true);
    G.Draft.CircuitLaps=1;
    const int Original=G.Draft.Markers.Num();
    Action(G,MapRows::Delete,1,true);Action(G,MapRows::Undo,1,true);
    auto& Marks=G.Draft.Markers;
    if(Marks.Num()>2){Marks[1].Change=TEXT("volt");Marks.Last().Change=TEXT("apex");}
    G.Edit=FMath::Min(1,Marks.Num()-1);Refresh(G);
    FCourse Course;FBlueprintTrack Copy;
    const bool Parse=G.ExternalCourse(G.Draft.ToJson(),Course,&Copy);
    FBlueprintTrack Check=G.Draft,Read;
    Check.Vehicle=TEXT("panache");Check.Markers[1].FixedRotation=true;Check.Markers[1].Q=FRotator(-2,52,14).Quaternion();
    Check.Markers[1].BankTarget=-45;Check.Markers[1].Launch={80.,14.};
    FCourse Flight;
    const bool Precision=G.ExternalCourse(Check.ToJson(),Flight,&Read)&&Read.Markers[1].BankTarget==-45&&
        Read.Markers[1].Q.Equals(Check.Markers[1].Q,.001)&&Read.Markers[1].Launch.Equals({80.,14.},.001);
    UE_LOG(LogTemp,Display,TEXT("OD_PLOT parsed=%d special=%d points=%d closed=%d length=%.0f undo=%d valid=%d"),
        Parse,Precision,Marks.Num(),G.Study.Closed,G.Study.Length,Original==Marks.Num(),Reason.IsEmpty());
    Frame(G,true);G.Cursor=MapRows::Vehicle;G.Toast=0;
    if(G.Test==TEXT("pickcar"))SelectCar(G,false);
    if(G.Test==TEXT("worldtest")) {
        G.SaveSlot=22;const bool Saved=G.SaveLayout();
        Action(G,MapRows::Load,1,true);
        UE_LOG(LogTemp,Display,TEXT("OD_PLOT saved=%d events=%d title=%s"),Saved,G.Library.Events.Num()-G.BuiltInEvents,*G.Draft.Title);
        Test(G);G.Test=TEXT("auto");
    }
}
}
#endif
