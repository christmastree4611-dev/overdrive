#include "DashShared.h"
#include "TextEntry.h"
namespace OD {
namespace {
bool AllWords(const FString& Text,const FString& What) {
    TArray<FString> Tokens;
    What.ParseIntoArrayWS(Tokens);
    for(const auto& Token:Tokens)if(!Text.Contains(Token,ESearchCase::IgnoreCase))return false;
    return true;
}
FString Keywords(const FSpec& V) {
    FString Tags=V.Name+TEXT(" ")+V.Class+TEXT(" ")+V.RaceClass.ToString()+TEXT(" ")+V.Id+TEXT(" ")+V.Ability;
    if(V.Air())Tags+=TEXT(" flight aircraft");
    if(V.Sea()||V.Kind==EKind::Amphibian)Tags+=TEXT(" marine water");
    if(!V.Air()&&!V.Sea())Tags+=V.Drive==EDrive::All?TEXT(" AWD 4WD"):V.Drive==EDrive::Front?TEXT(" FWD"):TEXT(" RWD");
    return Tags;
}
}
bool FSession::SearchCourse(const FCourse& C)const {
    FString Index=C.Title+TEXT(" ")+C.Description+TEXT(" ")+ModeName(C.Mode)+TEXT(" ")+GroupName(C.Group)+TEXT(" ")+C.Tag;
    Index+=C.Closed?TEXT(" circuit laps "):TEXT(" sprint ");
    Index+=Keywords(Fleet[Id(C.Vehicle)]);
    if(C.Rival)Index+=TEXT(" ")+Keywords(Fleet[Id(C.Rival->Vehicle)]);
    for(const auto& G:C.Gates) {
        if(G.Change.IsEmpty()||G.Change==TEXT("baton"))continue;
        Index+=G.Change==TEXT("?")?FString(TEXT(" roulette")):TEXT(" ")+Keywords(Fleet[Id(G.Change)]);
    }
    return AllWords(Index,SearchText);
}
bool FSession::SearchVehicle(const FSpec& V)const {
    return AllWords(Keywords(V),SearchText);
}
void FSession::StartSearch(){
    FocusSearch=true;ReplaceSearch=true;SearchPrior=SearchText;
    MenuRepeatX=MenuRepeatY=0;Hover=-1;
}
void FSession::EndSearch(bool Clear) {
    int Index=Choices.IsValidIndex(Cursor)?Choices[Cursor]:-1;
    if(Clear){
        if(Screen==EScreen::Events&&Library.Events.IsValidIndex(Index))Group=int(Library.Events[Index].Group);
        if(Screen==EScreen::Fleet)Filter=0;
        SearchText.Reset();
    }
    FocusSearch=ReplaceSearch=false;Hover=-1;MenuRepeatX=MenuRepeatY=0;
    Refresh();Cursor=FMath::Max(0,Choices.IndexOfByKey(Index));
    if(Screen==EScreen::Fleet)PreviewVehicle();
}
bool FSession::SearchInput(){
    auto Tap=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    const bool Toggle=Tap(EKeys::Tab)||Tap(EKeys::Gamepad_LeftThumbstick)||
        ((PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl))&&Tap(EKeys::F));
    const bool Cancel=Tap(EKeys::Escape)||Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::RightMouseButton);
    if(!FocusSearch){
        if(Toggle){StartSearch();return true;}
        if(!SearchText.IsEmpty()&&(Cancel||Tap(EKeys::BackSpace)||Tap(EKeys::Delete))){EndSearch(true);return true;}
        return false;
    }
    if(Cancel){SearchText=SearchPrior;EndSearch(false);return true;}
    if(Toggle||Tap(EKeys::Enter)||Tap(EKeys::Gamepad_FaceButton_Bottom)||Tap(EKeys::LeftMouseButton)){
        SearchText.TrimStartAndEndInline();
        if(!MenuSize&&!SearchText.IsEmpty()){Notify(TEXT("No matches. Edit the search or press Esc."));return true;}
        EndSearch(false);return true;
    }
    const int Change=int(Tap(EKeys::Down)||Tap(EKeys::MouseScrollDown))-int(Tap(EKeys::Up)||Tap(EKeys::MouseScrollUp));
    if(Change){BrowseMove(Change);return true;}
    if(EditLabel(PC,SearchText,ReplaceSearch,32)) {
        Cursor=0;Hover=-1;Toast=0;
        Refresh();
        if(Screen==EScreen::Fleet){
            if(!MenuSize)ClosePreview();else PreviewVehicle();
        }
    }
    return true;
}
}
