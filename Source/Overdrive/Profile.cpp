#include "Session.h"
#include "SessionDirectory.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFile.h"

namespace OD {
namespace Profile {
static FString Number(int I){return FString::FromInt(I);}
static TArray<int32*> Settings(FOptions& T){return {&T.Bots,&T.Skill,&T.Laps,&T.Weather,&T.Hour,&T.Camera,&T.Gravity,&T.Boost,&T.Assist,&T.Traffic,&T.Units,&T.FOV,&T.Volume};}
static TArray<bool*> Switches(FOptions& T){return {&T.Damage,&T.Collide,&T.TC,&T.ABS,&T.Telemetry,&T.Draft,&T.Catchup,&T.Weapons,&T.Ghost};}
static FString Key(const FString& Id,int Slot){return Id+TEXT("_")+Number(Slot);}
static FTuning Decode(const FString& Value) {
    TArray<FString> Arr;Value.ParseIntoArray(Arr,TEXT(","),false);
    FTuning Tune;
    auto Fields=Tune.Fields();
    for(int I=0;I<FMath::Min(Fields.Num(),Arr.Num());++I) {
        const auto Limit=FTuning::Limits(I);
        *Fields[I]=FMath::Clamp(FCString::Atoi(*Arr[I]),Limit.X,Limit.Y);
    }
    return Tune;
}
static FString Encode(FTuning Tune) {
    TArray<FString> Arr;
    for(auto* V:Tune.Fields())Arr.Add(Number(*V));
    return FString::Join(Arr,TEXT(","));
}
}
// Builds/<version>/Windows/Overdrive and the editor share player data. A
// standalone copy with no matching project remains portable and self contained.
FString FSession::SaveRoot() const {
    FString Base=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());
    FPaths::NormalizeDirectoryName(Base);
    const FString Windows=FPaths::GetPath(Base);
    const FString Builds=FPaths::GetPath(FPaths::GetPath(Windows));
    const FString Root=FPaths::GetPath(Builds);
    if(FPaths::GetCleanFilename(Windows)==TEXT("Windows") &&
       FPaths::GetCleanFilename(Builds)==TEXT("Builds") &&
       IPlatformFile::GetPlatformPhysical().FileExists(*(Root/TEXT("Overdrive.uproject")))) Base=Root;
    if(Bench)return Base/TEXT("BuildLogs/Storage");
    return Base/TEXT("Saved");
}
FString FSession::WorkshopFile() const {
    return SaveRoot()/TEXT("Tracks")/(SaveSlot?FString::Printf(TEXT("Workshop_%02d.json"),SaveSlot+1):FString(TEXT("Workshop.json")));
}
void FSession::SelectTune(int32 Slot,bool Copy) {
    if(!Fleet.IsValidIndex(Selected))return;
    const FString& VehicleId=Fleet[Selected].Id;
    int32& Current=TuneIndex.FindOrAdd(VehicleId);
    FTuning& Active=Tunes.FindOrAdd(VehicleId);
    SavedTunes.Add(Profile::Key(VehicleId,Current),Active);
    Current=(Slot+4)%4;
    if(!Copy) Active=SavedTunes.FindRef(Profile::Key(VehicleId,Current));
    SavedTunes.Add(Profile::Key(VehicleId,Current),Active);
}
int32 FSession::StoreStyle(int32 Car,FTuning Style) {
    if(!Fleet.IsValidIndex(Car))return -1;
    const FString& Model=Fleet[Car].Id;
    const int32 Current=TuneIndex.FindRef(Model);
    const FString Desired=Profile::Encode(Style);
    const FString Blank=Profile::Encode(FTuning());
    int Use=-1;
    for(int I=0;I<4;++I) {
        const FString Code=Profile::Encode(I==Current?Tunes.FindRef(Model):SavedTunes.FindRef(Profile::Key(Model,I)));
        if(Code==Desired){Use=I;break;}
        if(Use<0&&Code==Blank)Use=I;
    }
    if(Use<0)return -1;
    Selected=Car;
    SelectTune(Use,false);
    Tunes.Add(Model,Style);SavedTunes.Add(Profile::Key(Model,Use),Style);
    WriteProfile();
    return Use;
}
void FSession::ReadProfile() {
    using namespace Profile;
    if(Bench&&Test!=TEXT("storage"))return;
    FConfigFile F;
    FString Path=SaveRoot()/TEXT("Pilot.ini");
    if(!Bench&&!IFileManager::Get().FileExists(*Path))Path=FPaths::ProjectSavedDir()/TEXT("Pilot.ini");
    F.Read(Path);
    FString VehicleId;
    if(F.GetString(TEXT("Options"),TEXT("DriverAlias"),DriverAlias))DriverAlias=LinkWire::CleanName(DriverAlias);
    if(F.GetString(TEXT("Garage"),TEXT("Id"),VehicleId)) Selected=Id(VehicleId);
    else F.GetInt(TEXT("Garage"),TEXT("Vehicle"),Selected);
    Selected=FMath::Clamp(Selected,0,Fleet.Num()-1);
    for(const auto& V:Fleet) {
        FString Line;
        int32 Slot=0;
        if(F.GetInt(TEXT("Configuration"),*V.Id,Slot))TuneIndex.Add(V.Id,FMath::Clamp(Slot,0,3));
        bool Favorite=false;
        if(F.GetBool(TEXT("Favorites"),*V.Id,Favorite)&&Favorite)Favorites.Add(V.Id);
        for(int I=0;I<4;++I) {
            const FString K=Key(V.Id,I);
            if(F.GetString(TEXT("SavedTunes"),*K,Line))SavedTunes.Add(K,Decode(Line));
        }
        if(F.GetString(TEXT("Tunes"),*V.Id,Line)) Tunes.Add(V.Id,Decode(Line));
    }
    int N=0;
    const int Max[]={15,2,30,2,3,4,2,2,2,2,1,110,100};
    for(auto* V:Settings(Opt)) {F.GetInt(TEXT("Options"),*Number(N),*V);*V=FMath::Clamp(*V,0,Max[N]);++N;}
    Opt.FOV=FMath::Max(64,Opt.FOV);
    F.GetInt(TEXT("Options"),TEXT("DayLength"),Opt.Cycle);Opt.Cycle=FMath::Clamp(Opt.Cycle,0,4);
    F.GetInt(TEXT("Options"),TEXT("Forecast"),Opt.Forecast);Opt.Forecast=FMath::Clamp(Opt.Forecast,0,4);
    for(auto* V:Switches(Opt)) F.GetBool(TEXT("Options"),*Number(N++),*V);
    // Older profiles used the first switch to disable damage.
    Opt.Damage=true;
    F.GetBool(TEXT("Options"),TEXT("LegacyLook"),LegacyLook);
    F.GetBool(TEXT("Options"),TEXT("FlightGuide"),AircraftGuide);
    F.GetBool(TEXT("Options"),TEXT("TurnGuide"),TurnGuide);
    F.GetBool(TEXT("Options"),TEXT("FinishCamera"),FinishCamera);
    F.GetInt(TEXT("Options"),TEXT("ControllerVibration"),Vibration);Vibration=FMath::Clamp(Vibration,0,2);
    F.GetInt(TEXT("Options"),TEXT("CabinMirror"),MirrorRate);MirrorRate=FMath::Clamp(MirrorRate,0,2);
    F.GetBool(TEXT("Options"),TEXT("ManualGearbox"),ManualGearbox);
    F.GetInt(TEXT("Options"),TEXT("EngineMix"),EngineMix);EngineMix=FMath::Clamp(EngineMix,0,100);
    F.GetInt(TEXT("Options"),TEXT("WorldMix"),WorldMix);WorldMix=FMath::Clamp(WorldMix,0,100);
    F.GetBool(TEXT("Options"),TEXT("InvertPitch"),InvertPitch);
    F.GetInt(TEXT("Options"),TEXT("DeadZone"),DeadZone);DeadZone=FMath::Clamp(DeadZone,0,35);
    if(auto* Section=F.FindSection(TEXT("Keys")))for(auto& Pair:*Section) {
        FKey Default(Pair.Key), CustomKey(FName(*Pair.Value.GetValue()));
        if(Default.IsValid()&&CustomKey.IsValid()&&Default.IsGamepadKey()==CustomKey.IsGamepadKey()&&
           Default!=EKeys::Escape&&Default!=EKeys::Gamepad_Special_Right) KeyBindings.Add(Default,CustomKey);
    }
    F.GetInt(TEXT("Workshop"),TEXT("Slot"),SaveSlot);SaveSlot=FMath::Clamp(SaveSlot,0,23);
    if(auto* Section=F.FindSection(TEXT("PersonalBests")))for(auto& Pair:*Section) {
        const float Value=FCString::Atof(*Pair.Value.GetValue());
        if(FMath::IsFinite(Value)&&Value>0)Records.Add(Pair.Key.ToString(),Value);
    }
}
void FSession::WriteProfile() {
    using namespace Profile;
    if((Bench&&Test!=TEXT("storage"))||!Fleet.IsValidIndex(Selected))return;
    FConfigFile F;
    const int RememberVehicle=PersonalVehicle();
    auto Local=PersonalOptions();
    F.SetString(TEXT("Garage"),TEXT("Id"),*Fleet[RememberVehicle].Id);
    F.SetString(TEXT("Garage"),TEXT("Vehicle"),*Number(RememberVehicle));
    for(auto& Pair:Tunes) {
        SavedTunes.Add(Key(Pair.Key,TuneIndex.FindRef(Pair.Key)),Pair.Value);
        F.SetString(TEXT("Tunes"),*Pair.Key,*Encode(Pair.Value));
    }
    for(const auto& Pair:SavedTunes)F.SetString(TEXT("SavedTunes"),*Pair.Key,*Encode(Pair.Value));
    for(const auto& Pair:TuneIndex)F.SetString(TEXT("Configuration"),*Pair.Key,*Number(Pair.Value));
    for(const auto& Favorite:Favorites)F.SetBool(TEXT("Favorites"),*Favorite,true);
    int N=0;
    for(auto* V:Settings(Local))F.SetString(TEXT("Options"),*Number(N++),*Number(*V));
    for(auto* V:Switches(Local))F.SetBool(TEXT("Options"),*Number(N++),*V);
    F.SetString(TEXT("Options"),TEXT("DriverAlias"),*DriverAlias);
    F.SetString(TEXT("Options"),TEXT("DayLength"),*Number(Local.Cycle));
    F.SetString(TEXT("Options"),TEXT("Forecast"),*Number(Local.Forecast));
    F.SetBool(TEXT("Options"),TEXT("FlightGuide"),AircraftGuide);
    F.SetBool(TEXT("Options"),TEXT("TurnGuide"),TurnGuide);
    F.SetBool(TEXT("Options"),TEXT("FinishCamera"),FinishCamera);
    F.SetString(TEXT("Options"),TEXT("CabinMirror"),*Number(MirrorRate));
    F.SetString(TEXT("Options"),TEXT("ControllerVibration"),*Number(Vibration));
    F.SetBool(TEXT("Options"),TEXT("ManualGearbox"),ManualGearbox);
    F.SetString(TEXT("Options"),TEXT("EngineMix"),*Number(EngineMix));
    F.SetString(TEXT("Options"),TEXT("WorldMix"),*Number(WorldMix));
    F.SetBool(TEXT("Options"),TEXT("InvertPitch"),InvertPitch);
    F.SetBool(TEXT("Options"),TEXT("LegacyLook"),LegacyLook);
    F.SetString(TEXT("Options"),TEXT("DeadZone"),*Number(DeadZone));
    for(const auto& Pair:KeyBindings)F.SetString(TEXT("Keys"),*Pair.Key.ToString(),*Pair.Value.ToString());
    F.SetString(TEXT("Workshop"),TEXT("Slot"),*Number(SaveSlot));
    for(auto& Pair:Records) F.SetFloat(TEXT("PersonalBests"),*Pair.Key,Pair.Value);
    const FString Folder=SaveRoot();
    IFileManager::Get().MakeDirectory(*Folder,true);
    if(!F.Write(Folder/TEXT("Pilot.ini")))Notify(TEXT("Could not write the driver profile"));
}
void FSession::CheckStorage() {
#if !UE_BUILD_SHIPPING
    Selected=Id(TEXT("rift"));SaveSlot=17;Opt.Skill=2;Opt.FOV=104;
    const FString Id0=Fleet[Selected].Id;
    Favorites.Add(Id0);KeyBindings.Add(EKeys::W,EKeys::I);
    Tunes.FindOrAdd(Id0).Paint=9;
    SelectTune(2,false);Tunes.FindOrAdd(Id0).Motor=3;
    auto& Style=Tunes.FindOrAdd(Id0);
    Style.Ride=2;Style.Exhaust=3;Style.Wing=4;Style.Tyres=2;Style.Bumper=4;Style.Outfit=11;
    Style.Fine[0]=-13;Style.Fine[5]=9;Style.Fine[10]=-7;
    Style.RaceNo=87;
    const uint64 Skin=Style.StyleCode();
    Records.Add(TEXT("Harbour_1"),17.5f);
    WriteProfile();
    Selected=0;SaveSlot=0;KeyBindings.Reset();TuneIndex.Reset();Tunes.Reset();SavedTunes.Reset();Favorites.Reset();Records.Reset();Opt=FOptions();
    ReadProfile();
    bool ProfileOK=Bound(EKeys::W)==EKeys::I&&Fleet[Selected].Id==Id0&&Favorites.Contains(Id0)&&TuneIndex.FindRef(Id0)==2&&Tunes.FindRef(Id0).Motor==3&&
        SaveSlot==17&&Opt.Skill==2&&Opt.FOV==104&&Records.FindRef(TEXT("Harbour_1"))==17.5f;
    const auto& Active=Tunes.FindRef(Id0);
    ProfileOK&=Active.RaceNo==87&&FTuning::FromStyle(Skin).RaceNo==87&&Active.StyleCode()==Skin&&Active.Fine[0]==-13&&Active.Fine[5]==9&&Active.Fine[10]==-7;
    SelectTune(0,false);
    ProfileOK&=Tunes.FindRef(Id0).Paint==9&&Tunes.FindRef(Id0).Motor==0;
    const FString File=WorkshopFile();
    IFileManager::Get().MakeDirectory(*FPaths::GetPath(File),true);
    FString Raw;
    FBlueprintTrack Import;
    const bool TrackOK=FFileHelper::SaveStringToFile(Draft.ToJson(),*File,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)&&
        FFileHelper::LoadFileToString(Raw,*File)&&Import.Import(Raw)&&Import.Parts.Num()==Draft.Parts.Num()&&
        Import.Build().Gates.Num()==Draft.Build().Gates.Num();
    UE_LOG(LogTemp,Display,TEXT("OD_STORAGE profile=%d workshop=%d root=%s"),ProfileOK,TrackOK,*SaveRoot());
#endif
}
}
