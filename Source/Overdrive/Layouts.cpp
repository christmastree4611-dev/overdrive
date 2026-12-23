#include "Session.h"
#include "IslandEditor.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace OD {
namespace Layout {
using FValues=TArray<TSharedPtr<FJsonValue>>;
using FObject=TSharedPtr<FJsonObject>;
static bool XYZ(const FValues& A,FVector& V) {
    if(A.Num()<3)return false;
    for(int I=0;I<3;++I)if(!A[I].IsValid()||!A[I]->TryGetNumber(V[I])||!FMath::IsFinite(V[I]))return false;
    return true;
}
static FString Name(FString S) {
    S.TrimStartAndEndInline();
    for(auto& C:S) if(C<32||C=='='||C=='['||C==']'||C=='\n'||C=='\r')C=' ';
    if(S.IsEmpty())S=TEXT("Workshop event");
    return S.Left(42);
}
static bool HasFinite(const FObject& J,const TCHAR* Key,double& Value) {
    return !J->HasField(Key) || (J->TryGetNumberField(Key,Value)&&FMath::IsFinite(Value));
}
static FString Shape(const FString& Id) {
    for(auto Type:Creation::Shapes)if(Id.Equals(Type,ESearchCase::IgnoreCase))return Type;
    if(Id.Equals(TEXT("road"),ESearchCase::IgnoreCase)||Id.Equals(TEXT("platform"),ESearchCase::IgnoreCase))return TEXT("Straight");
    if(Id.Equals(TEXT("turn"),ESearchCase::IgnoreCase))return TEXT("Curve");
    if(Id.Equals(TEXT("boostpad"),ESearchCase::IgnoreCase))return TEXT("Boost");
    if(Id.Equals(TEXT("ramp"),ESearchCase::IgnoreCase))return TEXT("Climb");
    if(Id.Equals(TEXT("corkscrew"),ESearchCase::IgnoreCase))return TEXT("Roll");
    if(Id.Equals(TEXT("halfpipe"),ESearchCase::IgnoreCase))return TEXT("Pipe");
    if(Id.Equals(TEXT("wallride"),ESearchCase::IgnoreCase))return TEXT("Wall");
    return FString();
}
}
bool FSession::ExternalCourse(const FString& Source,FCourse& Out,FBlueprintTrack* Editable)const {
    using namespace Layout;
    FObject J;
    if(Source.IsEmpty() || Source.Len()>750000 || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Source),J)||!J)return false;
    auto Known=[&](const FString& Vehicle){return Fleet.IsValidIndex(Id(Vehicle))&&Fleet[Id(Vehicle)].Id==Vehicle;};
    double Scale=1;
    if(!HasFinite(J,TEXT("metresPerUnit"),Scale)||Scale<.0001||Scale>1000)return false;
    bool Flip=false,YUp=false,Radians=false;
    J->TryGetBoolField(TEXT("flipY"),Flip);J->TryGetBoolField(TEXT("yUp"),YUp);J->TryGetBoolField(TEXT("radians"),Radians);
    const double Angle=Radians?180./UE_DOUBLE_PI:1.;
    auto Convert=[&](FVector P){if(YUp)Swap(P.Y,P.Z);if(Flip)P.Y=-P.Y;return P*Scale;};
    const FValues *Items=nullptr,*Coords=nullptr;
    FVector Origin=FVector::ZeroVector;
    const bool HasOrigin=J->HasField(TEXT("origin"));
    if(HasOrigin) {
        if(!J->TryGetArrayField(TEXT("origin"),Coords)||!XYZ(*Coords,Origin))return false;
        Origin=Convert(Origin);
        if(Origin.Size()>18000)return false;
    }
    FCourse C;
    int32 Mode=0;J->TryGetNumberField(TEXT("mode"),Mode);
    J->TryGetStringField(TEXT("title"),C.Title);C.Title=Name(C.Title);
    if(!J->TryGetStringField(TEXT("vehicle"),C.Vehicle))J->TryGetStringField(TEXT("startVehicle"),C.Vehicle);
    if(!Known(C.Vehicle))return false;
    if(J->TryGetArrayField(TEXT("parts"),Items)||J->TryGetArrayField(TEXT("components"),Items)) {
        if(Items->IsEmpty()||Items->Num()>200)return false;
        FBlueprintTrack Plan;
        Plan.Title=C.Title;Plan.Vehicle=C.Vehicle;
        Plan.Mode=EditableMode(Mode);
        J->TryGetNumberField(TEXT("laps"),Plan.CircuitLaps);Plan.CircuitLaps=FMath::Clamp(Plan.CircuitLaps,1,30);
        if(HasOrigin)Plan.Start=Origin;
        double Heading=0;
        if(!HasFinite(J,TEXT("yaw"),Heading))return false;
        Plan.Heading=Heading*Angle*(Flip?-1:1);
        if(FMath::Abs(Plan.Heading)>3600)return false;
        double Length=0;
        int Objects=0;
        for(const auto& Row:*Items) {
            const FObject* Ref=nullptr;
            if(!Row->TryGetObject(Ref)||!Ref||!*Ref)return false;
            const auto& Part=*Ref;
            FString Type;
            if(!Part->TryGetStringField(TEXT("type"),Type))Part->TryGetStringField(TEXT("component"),Type);
            FPiece P;P.Type=Shape(Type);if(P.Type.IsEmpty())return false;
            auto Field=[&](const TCHAR* K,float& V,double Factor,double Limit){
                double X=V;
                if(!Part->HasField(K))return true;
                if(!HasFinite(Part,K,X)||FMath::Abs(X*Factor)>Limit)return false;
                V=X*Factor;return true;
            };
            const double Hand=Flip?-1:1;
            if(!Field(TEXT("length"),P.Length,Scale,3000)||!Field(TEXT("width"),P.Width,Scale,64)||
               !Field(TEXT("angle"),P.Angle,Angle*Hand,1080)||!Field(TEXT("bank"),P.Bank,Angle*Hand,180)||
               !Field(TEXT("yaw"),P.Yaw,Angle*Hand,360)||!Field(TEXT("pitch"),P.Tilt,Angle,180)||P.Length<10||P.Width<4)return false;
            if(Part->HasField(TEXT("offset"))) {
                if(!Part->TryGetArrayField(TEXT("offset"),Coords)||!XYZ(*Coords,P.Shift))return false;
                P.Shift=Convert(P.Shift);if(P.Shift.Size()>1000)return false;
            }
            if(!Part->TryGetStringField(TEXT("vehicle"),P.Change))Part->TryGetStringField(TEXT("transform"),P.Change);
            if(!P.Change.IsEmpty()&&P.Change!=TEXT("?")&&!Known(P.Change))return false;
            if(!P.Style.Read(Part))return false;
            if(P.Type==TEXT("Bezier")){if(!P.Path.Read(Part,Scale,Flip,YUp))return false;P.Length=P.Path.Length();}
            if(!FTrackProp::Read(Part,P.Objects,Scale,Angle,Flip)||(Objects+=P.Objects.Num())>256)return false;
            Length+=P.Length;
            if(Length>60000)return false;
            Plan.Parts.Add(P);
        }
        C=Plan.Build();
        if(C.Tiles.Num()>20000)return false;
        if(Editable)*Editable=Plan;
    } else if(J->TryGetArrayField(TEXT("gates"),Items)||J->TryGetArrayField(TEXT("checkpoints"),Items)) {
        if(Items->Num()<2||Items->Num()>2048)return false;
        const FValues* Targets=nullptr;
        if(J->HasField(TEXT("bankTargets"))&&(!J->TryGetArrayField(TEXT("bankTargets"),Targets)||Targets->Num()!=Items->Num()))return false;
        FString RuleTag;J->TryGetStringField(TEXT("tag"),RuleTag);
        if(RuleTag==TEXT("airshow")||RuleTag==TEXT("rebound")||RuleTag==TEXT("lift")||RuleTag==TEXT("inversion")||RuleTag==TEXT("redline")||RuleTag==TEXT("surge"))C.Tag=RuleTag;
        for(const auto& Row:*Items) {
            FVector P,Angles=FVector::ZeroVector;
            bool Oriented=false,Touchdown=false;
            double Bank=999.;
            bool HasBank=Targets&&(*Targets)[C.Gates.Num()]->Type!=EJson::Null;
            if(HasBank&&!(*Targets)[C.Gates.Num()]->TryGetNumber(Bank))return false;
            const FValues *Launch=nullptr,*Vector=nullptr;
            const FObject* Ref=nullptr;
            FString Vehicle;
            double Radius=13./Scale;
            if(Row->TryGetObject(Ref)&&Ref&&*Ref) {
                const auto& Gate=*Ref;
                if(!Gate->TryGetArrayField(TEXT("position"),Vector)||!XYZ(*Vector,P)||!HasFinite(Gate,TEXT("radius"),Radius))return false;
                if(!Gate->TryGetStringField(TEXT("vehicle"),Vehicle))Gate->TryGetStringField(TEXT("transform"),Vehicle);
                if(Gate->HasField(TEXT("rotation"))) {
                    if(!Gate->TryGetArrayField(TEXT("rotation"),Vector)||!XYZ(*Vector,Angles))return false;
                    Oriented=true;
                }
                if(Gate->HasField(TEXT("touchdown"))&&!Gate->TryGetBoolField(TEXT("touchdown"),Touchdown))return false;
                if(Gate->HasField(TEXT("bankTarget"))) {
                    if(!Gate->TryGetNumberField(TEXT("bankTarget"),Bank))return false;
                    HasBank=true;
                }
                if(Gate->HasField(TEXT("launch"))&&!Gate->TryGetArrayField(TEXT("launch"),Launch))return false;
            } else if(Row->TryGetArray(Vector)&&XYZ(*Vector,P)) {
                if(Vector->Num()>3&&!(*Vector)[3]->TryGetNumber(Radius))return false;
                if(Vector->Num()>4)(*Vector)[4]->TryGetString(Vehicle);
                if(Vector->Num()>5)(*Vector)[5]->TryGetArray(Launch);
            } else return false;
            P=Origin+Convert(P);
            if(P.Size()>23000||P.Z< -65||!FMath::IsFinite(Radius)||Radius*Scale<2||Radius*Scale>230)return false;
            if(!C.Gates.IsEmpty()&&FVector::DistSquared(P,C.Gates.Last().P)<4)return false;
            if(!Vehicle.IsEmpty()&&Vehicle!=TEXT("?")&&!Known(Vehicle))return false;
            C.Add(P,Radius*Scale,Vehicle);
            C.Gates.Last().Touchdown=Touchdown;
            if(HasBank) {
                Bank*=Angle*(Flip?-1:1);
                if(!(Bank>=-180.01&&Bank<=180.01))return false;
                C.Gates.Last().BankTarget=float(FMath::Clamp(Bank,-180.,180.));
            }
            if(Oriented) {
                if(Angles.GetAbsMax()*Angle>3600)return false;
                C.Gates.Last().FixedRotation=true;
                C.Gates.Last().Q=FRotator(Angles.X*Angle,Angles.Y*Angle*(Flip?-1:1),Angles.Z*Angle*(Flip?-1:1)).Quaternion();
            }
            if(Launch) {
                double F=0,U=0;
                if(Launch->Num()!=2||!(*Launch)[0]->TryGetNumber(F)||!(*Launch)[1]->TryGetNumber(U)||!FMath::IsFinite(F+U))return false;
                if(F<0||U<0||F*Scale>150||U*Scale>100)return false;
                C.Gates.Last().Launch=FVector2D(F*Scale,U*Scale);
            }
        }
        J->TryGetBoolField(TEXT("closed"),C.Closed);
        C.Mode=EditableMode(Mode);C.Finish();
        if(C.Tag==TEXT("pads")){
            const auto& Model=Fleet[Id(C.Vehicle)];
            if(C.Mode!=EMode::Trial||Model.Kind!=EKind::Heli||Model.Ability==TEXT("airship")||Model.Ability==TEXT("jetpack")||C.Gates[0].Touchdown)return false;
            for(const auto& Gate:C.Gates)if(Gate.HasBank()||!Gate.Change.IsEmpty()||!Gate.Launch.IsNearlyZero())return false;
        }
        if(C.Tag==TEXT("airshow")&&Fleet[Id(C.Vehicle)].Kind!=EKind::Plane&&Fleet[Id(C.Vehicle)].Kind!=EKind::Jet)return false;
    } else return false;
    if(C.Gates.Num()<2||C.Length<20||C.Length>250000||!FMath::IsFinite(C.Length))return false;
    for(auto& Gate:C.Gates)if(Gate.P.ContainsNaN()||Gate.P.Size()>23000)return false;
    int32 Laps=1;
    J->TryGetNumberField(TEXT("laps"),Laps);
    J->TryGetStringField(TEXT("description"),C.Description);
    C.Description=C.Description.Left(126);
    if(C.Description.IsEmpty())C.Description=TEXT("Community layout   /   Imported from a local track file.");
    C.Laps=C.Closed?FMath::Clamp(Laps,1,30):1;C.Group=EEvent::Custom;
    C.Mode=EditableMode(Mode);
    if(Editable&&C.Tiles.IsEmpty()) {
        FBlueprintTrack Plan;
        Plan.OnMap=true;Plan.Title=C.Title;Plan.Vehicle=C.Vehicle;Plan.Mode=C.Mode;
        Plan.Tag=C.Tag;Plan.Closed=C.Closed;Plan.Description=C.Description;
        Plan.CircuitLaps=C.Closed?C.Laps:2;
        Plan.Markers=C.Gates;
        if(Plan.Markers.Num()>Items->Num())Plan.Markers.Pop();
        *Editable=MoveTemp(Plan);
    }
    C.External=Source;
    Out=MoveTemp(C);return true;
}
void FSession::LoadImports(bool Report) {
    if(Race||!BuiltInEvents)return;
    auto& Files=IFileManager::Get();
    const auto ImportDir=SaveRoot()/TEXT("Tracks/Imports");
    Files.MakeDirectory(*ImportDir,true);
    TArray<FString> Names;
    Files.FindFiles(Names,*(ImportDir/TEXT("*.json")),true,false);
    Names.Sort();
    for(auto& Item:Names)Item=ImportDir/Item;
    const auto Directory=SaveRoot()/TEXT("Tracks");
    TArray<FString> Slots;
    Files.FindFiles(Slots,*(Directory/TEXT("Workshop*.json")),true,false);
    Slots.Sort();
    for(int I=Slots.Num()-1;I>=0;--I)Names.Insert(Directory/Slots[I],0);
    SharedEvent=INDEX_NONE;
    Library.Events.SetNum(BuiltInEvents);
    int Skipped=0,TileCount=0;
    for(const FString& Name:Names) {
        const FString& Path=Name;
        if(Files.FileSize(*Path)>750000||Library.Events.Num()>=BuiltInEvents+150){++Skipped;continue;}
        FString Text;
        if(!FFileHelper::LoadFileToString(Text,*Path)){++Skipped;continue;}
        TArray<FString> Races;
        if(Text.TrimStart().StartsWith(TEXT("["))) {
            TArray<TSharedPtr<FJsonValue>> Batch;
            if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Batch)){++Skipped;continue;}
            for(const auto& Item:Batch) {
                if(Item->Type!=EJson::Object||Races.Num()>=150){++Skipped;continue;}
                FString Json;
                FJsonSerializer::Serialize(Item->AsObject().ToSharedRef(),TJsonWriterFactory<TCHAR,TCondensedJsonPrintPolicy<TCHAR>>::Create(&Json));
                Races.Add(Json);
            }
        } else Races.Add(Text);
        for(const auto& Json:Races) {
            FCourse C;
            if(Library.Events.Num()>=BuiltInEvents+150||!ExternalCourse(Json,C)||C.Tiles.Num()+TileCount>120000||
               Library.Events.ContainsByPredicate([&](const FCourse& Other){return Other.Title.Equals(C.Title,ESearchCase::IgnoreCase);})) {
                ++Skipped;continue;
            }
            TileCount+=C.Tiles.Num();
            Library.Events.Add(MoveTemp(C));
        }
    }
    int Found=Library.Events.Num()-BuiltInEvents;
    if(Report) {
        if(Found){Group=int(EEvent::Custom);Cursor=0;}
        else if(Group==int(EEvent::Custom))Group=0;
        Refresh();Notify(FString::Printf(TEXT("%d imported    /    %d skipped"),Found,Skipped));
    }
    if(Found||Skipped)UE_LOG(LogTemp,Display,TEXT("OD_IMPORT loaded=%d skipped=%d"),Found,Skipped);
}
bool FSession::CopyPlan(int32 Index,bool Challenger,FBlueprintTrack& Copy) const {
    if(!Library.Events.IsValidIndex(Index))return false;
    const auto& Original=Library.Events[Index];
    if(IsArena(Original.Mode)||Original.Returns||!Original.StageStarts.IsEmpty())return false;
    const auto& C=Challenger&&Original.Rival?*Original.Rival:Original;
    if(!C.External.IsEmpty()) {
        FCourse Temp;
        if(!ExternalCourse(C.External,Temp,&Copy))return false;
    } else if(!C.Tiles.IsEmpty()) {
        const FString* Source=Library.Templates.Find(Index);
        if(!Source||!Copy.Import(*Source))return false;
        Copy.Description=C.Description;
        Copy.CircuitLaps=C.Laps;
    } else {
        Copy=FBlueprintTrack();Copy.OnMap=true;Copy.Closed=C.Closed;
        Copy.Vehicle=C.Vehicle;Copy.Markers=C.Gates;Copy.CircuitLaps=C.Laps;
        if(C.Closed&&Copy.Markers.Num()>3&&Copy.Markers.Last().P.Equals(Copy.Markers[0].P,1.))Copy.Markers.Pop();
        for(auto& Gate:Copy.Markers)if(Gate.Change==TEXT("baton"))Gate.Change.Reset();
        if(C.Tag==TEXT("rebound")||C.Tag==TEXT("lift")||C.Tag==TEXT("airshow")||C.Tag==TEXT("inversion")||C.Tag==TEXT("redline")||C.Tag==TEXT("surge")||C.Tag==TEXT("pads"))Copy.Tag=C.Tag;
        Copy.Description=TEXT("A custom route based on ")+Original.Title+TEXT(".");
    }
    if(C.External.IsEmpty()){
        Copy.Mode=C.Mode==EMode::Breakaway||PointsMode(C.Mode)||int(C.Mode)<12?C.Mode:C.Mode==EMode::Metro?EMode::Trial:EMode::Race;
    }
    const FString Base=Original.Title.Left(27)+(Challenger&&Original.Rival?TEXT(" Rival"):TEXT(" Remix"));
    Copy.Title=Base;
    for(int N=2;N<500&&Library.Events.ContainsByPredicate([&](const FCourse& Event0){return Event0.Title.Equals(Copy.Title,ESearchCase::IgnoreCase);});++N)
        Copy.Title=Base+FString::Printf(TEXT(" %d"),N);
    return Copy.OnMap?Copy.Markers.Num()>1:!Copy.Parts.IsEmpty();
}
void FSession::OpenImported(int32 Index,bool Challenger) {
    if(Race||Online){Notify(TEXT("Leave the race or LAN session to edit a copy"));return;}
    FBlueprintTrack Copy;
    if(!CopyPlan(Index,Challenger,Copy)){Notify(TEXT("This layout has a fixed arena"));return;}
    Chart().Load(*this,MoveTemp(Copy));
    // A remix initially points at a free slot. When all are occupied the
    // separate save confirmation still protects existing work.
    const int Original=SaveSlot;
    for(int I=0;I<24;++I){
        SaveSlot=(Original+I)%24;
        if(!IFileManager::Get().FileExists(*WorkshopFile()))break;
        SaveSlot=Original;
    }
    Refresh();Notify(TEXT("Editing a copy    /    ")+Draft.Title);
}
}
