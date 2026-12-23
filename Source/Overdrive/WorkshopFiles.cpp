#include "Session.h"
#include "TextEntry.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonSerializer.h"

namespace OD {
FString FSession::SlotTitle() const {
    const auto Path=WorkshopFile();
    const int64 Bytes=IFileManager::Get().FileSize(*Path);
    const auto Prefix=FString::Printf(TEXT("%02d   /   "),SaveSlot+1);
    if(Bytes<0)return Prefix+TEXT("Empty");
    FString Raw,Title;
    TSharedPtr<FJsonObject> Obj;
    if(Bytes<750000&&FFileHelper::LoadFileToString(Raw,*Path)&&FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Obj)&&Obj&&Obj->TryGetStringField(TEXT("title"),Title))
        return Prefix+Title.Left(26);
    return Prefix+TEXT("Unavailable");
}
bool FSession::SaveLayout() {
    auto& Files=IFileManager::Get();
    const FString Target=WorkshopFile(),Temp=Target+TEXT(".writing");
    if(!Bench&&Files.FileExists(*Target)) {
        FString Existing;TSharedPtr<FJsonObject> File;
        const bool Same=Files.FileSize(*Target)<750000&&FFileHelper::LoadFileToString(Existing,*Target)&&
            FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Existing),File)&&File&&
            File->TryGetStringField(TEXT("title"),Existing)&&Existing.Equals(Draft.Title,ESearchCase::IgnoreCase);
        if(!Same&&(ReplaceTarget!=Target||Total>ReplaceUntil)) {
            ReplaceTarget=Target;ReplaceUntil=Total+5.f;
            Notify(FString::Printf(TEXT("Save again within 5 s to replace slot %02d"),SaveSlot+1),5.f);return false;
        }
    }
    ReplaceTarget.Reset();ReplaceUntil=-1.f;
    if(Library.Events.ContainsByPredicate([&](const FCourse& C){return C.External.IsEmpty()&&C.Title.Equals(Draft.Title,ESearchCase::IgnoreCase);})) {
        Notify(TEXT("Choose a title that is not in the race catalog"));return false;
    }
    const FString Data=Draft.ToJson();
    FCourse Check;
    if(!ExternalCourse(Data,Check)){Notify(TEXT("Check course length, spacing and objects"));return false;}
    Files.MakeDirectory(*FPaths::GetPath(Target),true);
    if(!FFileHelper::SaveStringToFile(Data,*Temp,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)){
        Notify(TEXT("Could not write track"));return false;
    }
    if(Files.FileExists(*Target)&&Files.Copy(*(Target+TEXT(".bak")),*Target)!=COPY_OK){
        Notify(TEXT("Could not back up the old track"));return false;
    }
    if(!Files.Move(*Target,*Temp,true,false,false,true)) {Notify(TEXT("Could not finish saving"));return false;}
    LoadImports();
    Notify(FString::Printf(TEXT("SAVED    /    %02d    %s"),SaveSlot+1,*Draft.Title.Left(32)));
    return true;
}
void FSession::StartNaming(bool AsCopy) {
    NameSlot=SaveSlot;
    if(AsCopy){
        int Candidate=0;
        for(;Candidate<24;++Candidate) {
            SaveSlot=Candidate;
            if(!IFileManager::Get().FileExists(*WorkshopFile()))break;
        }
        SaveSlot=NameSlot;
        if(Candidate>=24){Notify(TEXT("All slots are in use"));return;}
        NameSlot=Candidate;
    }
    NamingTrack=true;NamingCopy=AsCopy;ReplaceTrackName=true;
    TrackName=AsCopy?Draft.Title.Left(34)+FString::Printf(TEXT(" %02d"),NameSlot+1):Draft.Title;
    Toast=0;
}
void FSession::FinishNaming() {
    TrackName.TrimStartAndEndInline();
    if(TrackName.IsEmpty()){Notify(TEXT("Enter a name"));return;}
    if(Library.Events.ContainsByPredicate([&](const FCourse& C){return C.Title.Equals(TrackName,ESearchCase::IgnoreCase)&&(NamingCopy||!C.Title.Equals(Draft.Title,ESearchCase::IgnoreCase));})) {
        Notify(TEXT("Choose a different track name"));return;
    }
    const int Old=SaveSlot;
    Undo.Add(Draft);
    Draft.Title=Study.Title=TrackName;
    if(NamingCopy) {
        SaveSlot=NameSlot;
        if(!SaveLayout()) {Draft=Undo.Pop();Study.Title=Draft.Title;SaveSlot=Old;return;}
    }
    if(Undo.Num()>64)Undo.RemoveAt(0);
    Redo.Reset();NamingTrack=false;Refresh();
}
void FSession::HandleName() {
    auto Tap=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    if(Tap(EKeys::Escape)||Tap(EKeys::RightMouseButton)||Tap(EKeys::Gamepad_FaceButton_Right)){NamingTrack=false;return;}
    if(Tap(EKeys::Enter)||Tap(EKeys::Gamepad_FaceButton_Bottom)){FinishNaming();return;}
    EditLabel(PC,TrackName,ReplaceTrackName,42);
}
}
