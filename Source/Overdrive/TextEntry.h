#pragma once
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"

namespace OD {
inline bool EditLabel(APlayerController* PC,FString& Value,bool& Replace,int32 Limit) {
    auto Tap=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    const bool Upper=PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift);
    if(PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl)) {
        if(Tap(EKeys::A))Replace=true;
        return false;
    }
    if(Tap(EKeys::BackSpace)||Tap(EKeys::Gamepad_FaceButton_Left)||Tap(EKeys::Delete)){
        if(Replace||Tap(EKeys::Delete))Value.Reset();else if(Value.Len())Value.LeftChopInline(1);
        Replace=false;return true;
    }
    bool Changed=false;
    auto Put=[&](TCHAR C){
        if(Replace){Value.Reset();Replace=false;}
        if(Value.Len()<Limit){Value.AppendChar(C);Changed=true;}
    };
    static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    static const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    for(int I=0;I<10;++I)if(Tap(Digits[I])||Tap(Pad[I]))Put('0'+I);
    for(int I=0;I<26;++I)if(Tap(FKey(FName(*FString::Chr('A'+I)))))Put((Upper?'A':'a')+I);
    if(Tap(EKeys::SpaceBar))Put(' ');
    if(Tap(EKeys::Hyphen))Put(Upper?'_':'-');
    if(Tap(EKeys::Period))Put('.');
    const int Spin=int(Tap(EKeys::Gamepad_DPad_Up))-int(Tap(EKeys::Gamepad_DPad_Down));
    if(Spin) {
        if(Replace||Value.IsEmpty())Put('A');
        else {
            static const FString Alphabet=TEXT(" ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-");
            int At=0;
            Alphabet.FindChar(FChar::ToUpper(Value[Value.Len()-1]),At);
            Value[Value.Len()-1]=Alphabet[(At+Spin+Alphabet.Len())%Alphabet.Len()];
            Changed=true;
        }
    }
    if(Tap(EKeys::Gamepad_DPad_Right))Put(' ');
    return Changed;
}
}
