#include "DriveTypes.h"
#include "VehicleProfiles.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace OD {
namespace Fleet
{
    static TMap<FString,FProfile> Profiles;
    const FProfile* FindShape(const FString& Body) { return Profiles.Find(Body); }

    static void ReadShape(const FJsonObject& J,const FString& Body)
    {
        const TSharedPtr<FJsonObject>* Field=nullptr;
        if (Body.IsEmpty() || !J.TryGetObjectField(TEXT("shape"),Field) || !Field || !Field->IsValid()) return;
        FProfile S;
        const FJsonObject& Style=**Field;
        Style.TryGetStringField(TEXT("family"),S.Family);
        Style.TryGetStringField(TEXT("lamps"),S.Lamps);
        Style.TryGetStringField(TEXT("detail"),S.Detail);
        FString Accent;
        if (Style.TryGetStringField(TEXT("accent"),Accent) && Accent.Len()==6)
            S.Accent=FColor::FromHex(Accent);
        auto Value=[&](const TCHAR* Key,double Low,double High,double Fallback)
        {
            double N;
            return Style.TryGetNumberField(Key,N)&&FMath::IsFinite(N)?FMath::Clamp(N,Low,High):Fallback;
        };
        S.GlassRear=Value(TEXT("glassRear"),-.973,-.099,S.GlassRear);
        S.RoofRear=Value(TEXT("roofRear"),S.GlassRear+.018,-.017,S.RoofRear);
        S.RoofFront=Value(TEXT("roofFront"),S.RoofRear+.116,.56,S.RoofFront);
        S.GlassFront=Value(TEXT("glassFront"),S.RoofFront+.048,.824,S.GlassFront);
        S.Floor=Value(TEXT("floor"),.052,.649,S.Floor);
        S.Waist=Value(TEXT("waist"),.484,.769,S.Waist);
        S.Tail=Value(TEXT("tail"),.367,.754,S.Tail);
        S.Nose=Value(TEXT("nose"),.316,.698,S.Nose);
        S.Cabin=Value(TEXT("cabin"),.367,.924,S.Cabin);
        S.Flare=Value(TEXT("flare"),.013,.176,S.Flare);
        S.Bow=Value(TEXT("bow"),.012,.166,S.Bow);
        S.Doors=FMath::RoundToInt(Value(TEXT("doors"),1,6,S.Doors));
        S.Wing=FMath::RoundToInt(Value(TEXT("wing"),0,4,S.Wing));
        S.Number=FMath::RoundToInt(Value(TEXT("number"),0,99,S.Number));
        S.Spokes=FMath::RoundToInt(Value(TEXT("spokes"),3,18,S.Spokes));
        Profiles.Add(Body,MoveTemp(S));
    }
    // SI units. Speeds in m/s, engine power in kW, engine torque in Nm.
    static FSpec Read(const FJsonObject& J)
    {
        FSpec V;
        J.TryGetStringField(TEXT("id"), V.Id);
        J.TryGetStringField(TEXT("name"), V.Name);
        J.TryGetStringField(TEXT("class"), V.Class);
        FString Group;
        if (J.TryGetStringField(TEXT("raceClass"),Group) && !Group.IsEmpty() && Group.Len()<64)
            V.RaceClass=FName(*Group);
        J.TryGetStringField(TEXT("body"), V.Body);
        J.TryGetStringField(TEXT("ability"), V.Ability);
        FString Engine;
        if (J.TryGetStringField(TEXT("engine"),Engine))
        {
            static const TMap<FString,EEngineProfile> ProfilesByName={
                {TEXT("classic"),EEngineProfile::Classic},{TEXT("turbo"),EEngineProfile::Turbo},
                {TEXT("race"),EEngineProfile::Race},{TEXT("diesel"),EEngineProfile::Diesel},
                {TEXT("muscle"),EEngineProfile::Muscle},{TEXT("rotary"),EEngineProfile::Rotary}
            };
            if (const auto* Profile=ProfilesByName.Find(Engine)) V.Engine=*Profile;
        }
        if (V.Name.IsEmpty()) V.Name=V.Id;
        if (V.Body.IsEmpty()) V.Body=V.Id;
        ReadShape(J,V.Body);
        FString Paint,Kind,Drive;
        if (J.TryGetStringField(TEXT("paint"),Paint) && Paint.Len()==6)
        {
            V.Paint=FColor::FromHex(Paint);
            V.Paint.A=255;
        }
        J.TryGetStringField(TEXT("kind"),Kind);
        J.TryGetStringField(TEXT("drive"),Drive);
        static const TMap<FString,EKind> Kinds={
            {TEXT("Car"),EKind::Car},{TEXT("Bike"),EKind::Bike},{TEXT("Plane"),EKind::Plane},
            {TEXT("Jet"),EKind::Jet},{TEXT("Heli"),EKind::Heli},{TEXT("Boat"),EKind::Boat},
            {TEXT("Sub"),EKind::Sub},{TEXT("Hover"),EKind::Hover},{TEXT("Amphibian"),EKind::Amphibian},
            {TEXT("Glider"),EKind::Glider}
        };
        if (const EKind* K=Kinds.Find(Kind)) V.Kind=*K;
        V.Drive=Drive==TEXT("AWD") ? EDrive::All : (Drive==TEXT("FWD") ? EDrive::Front : EDrive::Rear);
        auto Get=[&](const TCHAR* Key, float& Value, double Min, double Max)
        {
            double D;
            if (J.TryGetNumberField(Key,D) && FMath::IsFinite(D)) Value=static_cast<float>(FMath::Clamp(D,Min,Max));
        };
        Get(TEXT("length"),V.Length,1,75); Get(TEXT("width"),V.Width,.3,80); Get(TEXT("height"),V.Height,.3,24);
        Get(TEXT("wheelbase"),V.Wheelbase,.55,V.Length); Get(TEXT("radius"),V.WheelRadius,.05,2.2);
        Get(TEXT("mass"),V.Mass,30,400000); Get(TEXT("power"),V.Power,.1,300000); Get(TEXT("speed"),V.TopSpeed,3,490);
        Get(TEXT("grip"),V.Grip,.1,4); Get(TEXT("aero"),V.Aero,0,14); Get(TEXT("travel"),V.Travel,.03,1.5);
        Get(TEXT("torque"),V.Torque,.5,450000); Get(TEXT("redline"),V.Redline,100,35000);
        Get(TEXT("bias"),V.Bias,.18,.82); Get(TEXT("comHeight"),V.ComHeight,.06,5);
        Get(TEXT("steer"),V.Steer,8,65); Get(TEXT("spring"),V.Spring,.3,3); Get(TEXT("brake"),V.Brake,.3,3);
        Get(TEXT("diff"),V.Diff,0,1); Get(TEXT("drag"),V.Drag,.15,6); Get(TEXT("ratio"),V.Ratio,.5,2);
        float G=static_cast<float>(V.Gears); Get(TEXT("gears"),G,1,12); V.Gears=FMath::RoundToInt(G);
        return V;
    }
}

FSpec TrailerSpec(int32 Style)
{
    FSpec V;
    const bool Flat=Style==1,Tank=Style==2;
    V.Id=Flat?TEXT("trailerflat"):Tank?TEXT("trailertank"):TEXT("trailer");
    V.Name=Flat?TEXT("Cargo platform"):Tank?TEXT("Tank trailer"):TEXT("Enclosed trailer");
    V.Body=TEXT("semitrailer"); V.Class=TEXT("Trailer"); V.Kind=EKind::Car;
    V.Paint=Flat?FColor(32,151,147):Tank?FColor(181,62,29):FColor(32,62,143);
    V.Mass=Flat?3980.f:Tank?9110.f:6630.f;
    V.Length=8.734f; V.Width=2.454f; V.Height=3.864f;
    V.Wheelbase=5.87f; V.WheelRadius=.467f; V.Travel=.267f;
    V.Power=0.f; V.Torque=0.f; V.Gears=1; V.Steer=0.f;
    V.ComHeight=Flat?1.49f:Tank?2.02f:1.77f; V.Grip=1.012f; V.Aero=.01f;
    return V;
}

bool SameClass(const FSpec& A,const FSpec& B)
{
    if (A.Kind!=B.Kind) return false;
    if (!A.RaceClass.IsNone() && !B.RaceClass.IsNone()) return A.RaceClass==B.RaceClass;
    // Legacy configurations lack a division. Keep their exact label behavior.
    return A.Class==B.Class;
}

void LoadFleet(TArray<FSpec>& Out)
{
    Out.Reset();
    Fleet::Profiles.Reset();
    const FString File=FPaths::ProjectContentDir()/TEXT("Data/Fleet.json");
    FString Raw;
    TArray<TSharedPtr<FJsonValue>> Entries;
    if (FFileHelper::LoadFileToString(Raw,*File) && FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Raw),Entries))
    {
        TSet<FString> Seen;
        for (const auto& Entry:Entries)
        {
            if (!Entry.IsValid() || Entry->Type!=EJson::Object) continue;
            FSpec V=Fleet::Read(*Entry->AsObject());
            if (V.Id.IsEmpty() || Seen.Contains(V.Id)) continue;
            Seen.Add(V.Id);
            Out.Add(MoveTemp(V));
        }
    }
    if (Out.IsEmpty())
    {
        UE_LOG(LogTemp, Warning, TEXT("No usable entries in %s, loading reserve vehicle."),*File);
        FSpec V;
        V.Id=TEXT("apex"); V.Name=TEXT("Apex"); V.Class=TEXT("Supercar"); V.Body=V.Id;
        Out.Add(V);
    }
}
}
