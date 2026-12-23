#include "Session.h"
#include "GameFramework/PlayerController.h"

namespace OD {
namespace Bindings {
struct FAction { FKey Key; const TCHAR* Label; };
static const TArray<FAction>& Actions(bool Pad) {
    static const TArray<FAction> Keys={
        {EKeys::W,TEXT("Accelerate")},{EKeys::S,TEXT("Brake / reverse")},{EKeys::A,TEXT("Steer left")},{EKeys::D,TEXT("Steer right")},
        {EKeys::SpaceBar,TEXT("Handbrake")},{EKeys::LeftShift,TEXT("Boost")},{EKeys::F,TEXT("Special")},{EKeys::R,TEXT("Recover")},
        {EKeys::T,TEXT("Restart")},{EKeys::C,TEXT("Camera")},{EKeys::X,TEXT("Look back")},{EKeys::MiddleMouseButton,TEXT("Look back alternate")},
        {EKeys::Up,TEXT("Pitch down")},{EKeys::Down,TEXT("Pitch up")},{EKeys::Left,TEXT("Roll left")},{EKeys::Right,TEXT("Roll right")},
        {EKeys::Q,TEXT("Descend / shift down")},{EKeys::E,TEXT("Climb / shift up")},{EKeys::L,TEXT("Landing gear")},{EKeys::Tab,TEXT("Race browser")},
        {EKeys::V,TEXT("Vehicles")},{EKeys::G,TEXT("Garage")},{EKeys::B,TEXT("Track creator")},{EKeys::M,TEXT("Map")},
        {EKeys::LeftBracket,TEXT("Previous vehicle")},{EKeys::RightBracket,TEXT("Next vehicle")},{EKeys::P,TEXT("Pause")},
        {EKeys::F1,TEXT("Telemetry")},{EKeys::F2,TEXT("Time of day")},{EKeys::F3,TEXT("Weather")},
        {EKeys::J,TEXT("Exit / enter vehicle")},{EKeys::LeftControl,TEXT("Crouch")},{EKeys::N,TEXT("Lights")},{EKeys::K,TEXT("Cycle sniper / RPG / mine")},{EKeys::LeftAlt,TEXT("Weapon wheel")},{EKeys::LeftMouseButton,TEXT("Fire")},{EKeys::RightMouseButton,TEXT("Aim")},
        {EKeys::U,TEXT("Reload")},{EKeys::Z,TEXT("Countermeasure")},{EKeys::H,TEXT("Detonate")},{EKeys::Y,TEXT("Practice targets")}
    };
    static const TArray<FAction> Buttons={
        {EKeys::Gamepad_FaceButton_Bottom,TEXT("Handbrake")},{EKeys::Gamepad_FaceButton_Left,TEXT("Boost")},
        {EKeys::Gamepad_FaceButton_Right,TEXT("Special")},{EKeys::Gamepad_FaceButton_Top,TEXT("Recover")},
        {EKeys::Gamepad_LeftThumbstick,TEXT("Restart race")},{EKeys::Gamepad_RightThumbstick,TEXT("Landing gear")},
        {EKeys::Gamepad_LeftShoulder,TEXT("Descend / roll left / downshift")},{EKeys::Gamepad_RightShoulder,TEXT("Climb / roll right / upshift")},
        {EKeys::Gamepad_Special_Left,TEXT("Camera")},{EKeys::Gamepad_DPad_Left,TEXT("Races / fire")},
        {EKeys::Gamepad_DPad_Up,TEXT("Map / wheel")},{EKeys::Gamepad_DPad_Down,TEXT("Telemetry / reload")},
        {EKeys::Gamepad_DPad_Right,TEXT("Fleet / countermeasure")}
    };
    return Pad?Buttons:Keys;
}
static FString Label(const FKey& Key) {
    if(!Key.IsGamepadKey())return Key.GetDisplayName().ToString();
    if(Key==EKeys::Gamepad_FaceButton_Bottom)return TEXT("A");
    if(Key==EKeys::Gamepad_FaceButton_Top)return TEXT("Y");
    if(Key==EKeys::Gamepad_FaceButton_Left)return TEXT("X");
    if(Key==EKeys::Gamepad_FaceButton_Right)return TEXT("B");
    return Key.GetDisplayName().ToString().Replace(TEXT("Gamepad "),TEXT(""));
}
}
FKey FSession::Bound(FKey Key) const {
    if(const FKey* Alt=KeyBindings.Find(Key))return *Alt;
    return Key;
}
void FSession::BindingRows() {
    for(const auto& A:Bindings::Actions(PadPage)) {
        Rows.Add(A.Label);Values.Add(Capturing==A.Key?TEXT("Press a key"):Bindings::Label(Bound(A.Key)));
    }
    Rows.Add(TEXT("Restore defaults"));Values.Add(PadPage?TEXT("Controller"):TEXT("Keyboard"));
}
void FSession::ChangeBinding(int32 Row) {
    const auto& List=Bindings::Actions(PadPage);
    if(List.IsValidIndex(Row)) {Capturing=List[Row].Key;Refresh();}
    else {
        for(const auto& A:List) KeyBindings.Remove(A.Key);
        WriteProfile();Refresh();Notify(TEXT("Bindings restored"));
    }
}
void FSession::ListenBinding() {
    if(PC->WasInputKeyJustPressed(EKeys::Escape)||PC->WasInputKeyJustPressed(EKeys::Gamepad_Special_Right)) {
        Capturing=FKey();Refresh();return;
    }
    TArray<FKey> All;
    EKeys::GetAllKeys(All);
    const auto& List=Bindings::Actions(PadPage);
    for(const FKey& Key:All) {
        if(!Key.IsValid()||Key.IsGamepadKey()!=PadPage||Key.IsAnalog()||!Key.IsBindableToActions()||
            Key==EKeys::AnyKey||Key==EKeys::MouseScrollDown||Key==EKeys::MouseScrollUp||
            Key==EKeys::Gamepad_LeftTrigger||Key==EKeys::Gamepad_RightTrigger||Key.IsTouch()||!PC->WasInputKeyJustPressed(Key)) continue;
        if(PadPage&&!List.ContainsByPredicate([Key](const auto& A){return A.Key==Key;}))continue;
        const FKey Old=Bound(Capturing);
        bool Swapped=false;
        for(const auto& A:List) if(A.Key!=Capturing&&Bound(A.Key)==Key) {
            KeyBindings.Add(A.Key,Old);Swapped=true;break;
        }
        KeyBindings.Add(Capturing,Key);
        Capturing=FKey();WriteProfile();Refresh();Tone(760,.09f);
        if(Swapped)Notify(TEXT("Exchanged the two bindings"));
        return;
    }
}
}
