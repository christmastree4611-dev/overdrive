#include "Session.h"
#include "Navigation.h"
#include "OverdriveGame.h"
#include "GameFramework/PlayerController.h"

namespace OD {
namespace Browser {
static const TCHAR* Categories[]={TEXT("All vehicles"),TEXT("Favorites"),TEXT("Performance"),TEXT("Street"),TEXT("Off-road"),TEXT("Bikes"),TEXT("Heavy & service"),TEXT("Aircraft"),TEXT("Watercraft"),TEXT("Special")};
static int Wrap(int N,int Max){return Max>0?((N%Max)+Max)%Max:0;}
}
FString FSession::FilterLabel() const {
    if(Screen==EScreen::Map&&Nav)return Nav->Category?GroupName(EEvent(Nav->Category-1)):TEXT("Destinations");
    if(Screen==EScreen::Events&&Group==10)return TEXT("San Francisco");
    if(Screen==EScreen::Events&&Group==11)return TEXT("London");
    if(Screen==EScreen::Events&&Group==12)return TEXT("Extreme stunts");
    return Screen==EScreen::Events?GroupName(EEvent(Group)):Browser::Categories[Filter];
}
bool FSession::FilterVehicle(const FSpec& V) const {
    const bool Bike=V.Kind==EKind::Bike;
    const bool Dirt=V.Ability==TEXT("rally") || V.Class.Contains(TEXT("Quad")) || V.Class.Contains(TEXT("SUV")) ||
        V.Class.Contains(TEXT("4x4")) || V.Class.Contains(TEXT("Monster")) || V.Class.Contains(TEXT("Baja")) || V.Class.Contains(TEXT("Off-road"));
    const bool Large=V.Mass>=3100 || V.Body==TEXT("police") || V.Class.Contains(TEXT("Fire")) || V.Body==TEXT("ambulance");
    const bool Street=V.Kind==EKind::Car&&!Dirt&&!Large;
    switch(Filter) {
    case 1:return Favorites.Contains(V.Id);
    case 2:return Street && (V.TopSpeed>=75 || V.Power>=410 || V.Body==TEXT("kart"));
    case 3:return Street;
    case 4:return Dirt;
    case 5:return Bike;
    case 6:return V.Kind==EKind::Car&&Large;
    case 7:return V.Air();
    case 8:return V.Sea()||V.Kind==EKind::Amphibian||V.Kind==EKind::Hover;
    case 9:return (!V.Ability.IsEmpty() && V.Ability!=TEXT("rally") && V.Ability!=TEXT("ev") &&
        V.Ability!=TEXT("bike") && V.Ability!=TEXT("jetski") && V.Ability!=TEXT("drift")) || V.Kind==EKind::Hover;
    default:return true;
    }
}
void FSession::StarVehicle() {
    if(Screen!=EScreen::Fleet||!Choices.IsValidIndex(Cursor))return;
    const FString& Key=Fleet[Choices[Cursor]].Id;
    if(Favorites.Contains(Key))Favorites.Remove(Key);else Favorites.Add(Key);
    Refresh();
    if(!MenuSize){Filter=0;Refresh();Cursor=FMath::Max(0,Choices.IndexOfByKey(Id(Key)));}
    PreviewVehicle();
    WriteProfile();
    Tone(810,.07f);
}
void FSession::ClosePreview() {
    if(Exhibit.Actor) {
        Exhibit.Art.Clear();
        Exhibit.Actor->Destroy();
        Exhibit.Actor=nullptr;
    }
    ExhibitIndex=-1;
    if(!Racers.IsEmpty()&&Me().Actor&&!Headless)Me().Actor->SetActorHiddenInGame(false);
}
void FSession::PreviewVehicle() {
    const int32 Target=Screen==EScreen::Setup?SetupVehicle:Choices.IsValidIndex(Cursor)?Choices[Cursor]:-1;
    if(Target==ExhibitIndex || !Fleet.IsValidIndex(Target))return;
    ExhibitIndex=Target;
    Exhibit.S=FState();
    FTuning T=Tunes.FindRef(Fleet[Target].Id);
    if((Picking||Screen==EScreen::Setup)&&!TunedRace())T=T.Cosmetic();
    Exhibit.V=T.Apply(Fleet[Target]);Exhibit.Appearance=T;
    if(Headless)return;
    if(!Exhibit.Actor) Exhibit.Actor=Anchor();
    if(!Exhibit.Actor)return;
    Exhibit.Art.Clear();
    T.Dress(Exhibit);
    // Keep the live driver's pose and network state completely independent of browsing.
    Me().Actor->SetActorHiddenInGame(true);
    auto& S=Exhibit.S;
    S.Pos=Exhibit.V.Sea()?FVector(-530,-1420,.25):Exhibit.V.Air()?FVector(-2210,0,4.09):FVector(-121,-396,4.07);
    S.Rot=FQuat::Identity;
    S.Grounded=!Exhibit.V.Sea();
    Exhibit.Actor->SetActorLocationAndRotation(S.Pos*100,S.Rot);
    Cut=true;
}
void FSession::CycleCategory(int Direction) {
    if(!Direction)return;
    SearchText.Reset();FocusSearch=false;
    if(Screen==EScreen::Fleet || Screen==EScreen::Events) {
        const int Limit=Screen==EScreen::Fleet?UE_ARRAY_COUNT(Browser::Categories):13;
        int32& Category=Screen==EScreen::Fleet?Filter:Group;
        for(int J=0;J<Limit;++J) {
            Category=Browser::Wrap(Category+Direction,Limit);Cursor=0;Refresh();
            if(MenuSize)break;
        }
        if(Screen==EScreen::Fleet)PreviewVehicle();
    }
}
void FSession::BrowseMove(int ChangeBy) {
    if(!MenuSize)return;
    Cursor=FMath::Abs(ChangeBy)==1?Browser::Wrap(Cursor+ChangeBy,MenuSize):FMath::Clamp(Cursor+ChangeBy,0,MenuSize-1);
    if(Screen==EScreen::Fleet)PreviewVehicle();
    Tone(410,.048f);
}
}
