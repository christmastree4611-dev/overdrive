#include "Session.h"
#include "RoomMenu.h"
#include "TextEntry.h"
#include "SessionDirectory.h"
#include "HAL/PlatformApplicationMisc.h"
#include "LapBook.h"
#include "DriveTow.h"
#include "IslandEditor.h"
#include "Combat.h"
#include "Navigation.h"
#include "OverdriveGame.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"

namespace OD {
static const TCHAR* WeatherNames[]={TEXT("Clear"),TEXT("Rain"),TEXT("Storm")};
static const TCHAR* LightNames[]={TEXT("Day"),TEXT("Sunset"),TEXT("Night"),TEXT("Dawn")};
static const TCHAR* DayLengths[]={TEXT("Fixed"),TEXT("60 minutes"),TEXT("24 minutes"),TEXT("8 minutes"),TEXT("3 minutes")};
static const TCHAR* Forecasts[]={TEXT("Steady"),TEXT("Showers"),TEXT("Storm front"),TEXT("Clearing"),TEXT("Variable")};
static const TCHAR* Levels[]={TEXT("Low"),TEXT("Normal"),TEXT("High")};
static const TCHAR* Difficulties[]={TEXT("Rookie"),TEXT("Club"),TEXT("Pro")};
static int Wrap(int N,int Max){return Max>0?((N%Max)+Max)%Max:0;}
static FString Number(int N){return FString::FromInt(N);}
static bool CanSetStint(const FCourse& C) {
    return C.Closed&&!C.Rival&&!C.Opposite&&C.Length>150.f&&
        (C.Mode==EMode::Race||C.Mode==EMode::Roulette||C.Mode==EMode::Teams||C.Mode==EMode::Armed);
}
// A setup estimate only. Convert to real laps before staging so records,
// championship rules, pit stops and the network all use ordinary lap counts.
static float SecondsPerLap(const FCourse& C,const FSpec& V) {
    if(C.Minutes)return C.Minutes*60.f/FMath::Max(1,C.Laps);
    const float Cruise=FMath::Max(3.f,V.TopSpeed*(V.Air()?.78f:V.Sea()?.72f:.77f));
    if(V.Air()||V.Sea())return C.Length/Cruise;
    float Seconds=0;
    for(int I=1;I<C.Gates.Num();++I) {
        const FVector A=C.Gates[I].P-C.Gates[I-1].P;
        const FVector B=C.Gates[I+1<C.Gates.Num()?I+1:1].P-C.Gates[I].P;
        const double Angle=FMath::Acos(FMath::Clamp(A.GetSafeNormal()|B.GetSafeNormal(),-1.,1.));
        const float Distance=A.Size();
        float Corner=Cruise;
        if(Angle>.025) {
            const float Radius=FMath::Clamp(float(FMath::Min(A.Size(),B.Size())/Angle),9.f,900.f);
            Corner=FMath::Sqrt(8.1f*V.Grip*Radius);
            if(Angle>1.15&&Angle<2.0&&C.Tiles.IsEmpty())Corner=13.f;
        }
        float Speed=FMath::Min(Cruise,Corner+Distance*.039f);
        Seconds+=Distance/FMath::Max(2.f,Speed);
    }
    return Seconds;
}
static int LongerStint(const FCourse& C,const FSpec& V,int Current) {
    const float Time=SecondsPerLap(C,V);
    for(int Minutes=10;Minutes<=45;Minutes+=5) {
        const int Laps=FMath::Clamp(FMath::RoundToInt(Minutes*60.f/Time),1,30);
        if(Laps>Current)return Laps;
    }
    return 0;
}
static FString Toggle(bool V){return V?TEXT("On"):TEXT("Off");}
static const FColor Finishes[]={FColor::White,FColor(255,68,18),FColor(37,241,186),FColor(250,212,41),FColor(236,42,114),FColor(29,115,233),FColor(116,64,225),FColor(16,22,29),FColor(236,241,248),FColor(56,88,98),FColor(115,229,47),FColor(128,31,28)};
static const TCHAR* Paints[]={TEXT("Factory"),TEXT("Ignition"),TEXT("Lagoon"),TEXT("Volt"),TEXT("Punch"),TEXT("Azure"),TEXT("Ultraviolet"),TEXT("Carbon"),TEXT("Pearl"),TEXT("Storm"),TEXT("Acid"),TEXT("Oxblood")};
static const TCHAR* Drives[]={TEXT("Factory"),TEXT("RWD"),TEXT("FWD"),TEXT("AWD")};
FSpec FTuning::Apply(FSpec B) const {
    if(Paint) B.Paint=Finishes[Wrap(Paint,UE_ARRAY_COUNT(Finishes))];
    B.Power*=(1+Motor*.085f)*(1+Turbo*.066f);B.Torque*=(1+Motor*.085f)*(1+Turbo*.051f);
    B.TopSpeed*=(1+Motor*.027f)*(1+Gearbox*.024f)*(1+Turbo*.018f);
    B.Grip*=1+Tyres*.045f;B.Brake*=1+Brakes*.1f;
    B.Mass*=1-Weight*.042f; B.Spring*=1+Spring*.1f;
    B.Ratio*=1-Gearbox*.045f;
    B.Aero+=Aero*.18f; B.Diff=FMath::Clamp(B.Diff+Diff*.095f,0.f,1.f);
    if(Drive)B.Drive=EDrive(Drive-1);
    const float Lift=RideOffset(B,Ride);
    B.ComHeight+=Lift;
    if(Lift<0)B.Spring*=1+FMath::Min(.15f,-Lift*2.f);
    if(Chassis(B)) {
        B.CamberFront=Setting(0,Fine[0]);B.CamberRear=Setting(1,Fine[1]);
        B.ToeFront=Setting(2,Fine[2]);B.ToeRear=Setting(3,Fine[3]);
        if(B.Drive==EDrive::All)B.TorqueFront=Setting(4,Fine[4]);
        B.BrakeFront=Setting(5,Fine[5]);
        B.SpringFront=Setting(6,Fine[6]);B.SpringRear=Setting(7,Fine[7]);
        B.DamperFront=Setting(8,Fine[8]);B.DamperRear=Setting(9,Fine[9]);
        B.WingFront=Setting(10,Fine[10]);B.WingRear=Setting(11,Fine[11]);
    }
    return B;
}
TArray<int32*> FTuning::Fields(){auto& T=*this;TArray<int32*> Out={&T.Paint,&T.Kit,&T.Livery,&T.Rims,&T.Motor,&T.Tyres,&T.Brakes,&T.Gearbox,&T.Drive,&T.Spring,&T.Aero,&T.Weight,&T.Diff,&T.Finish,&T.Tint,&T.Lights,&T.Glow,&T.Addons,&T.Turbo,&T.Ride,&T.Exhaust,&T.Wing};for(auto& Val:Fine)Out.Add(&Val);Out.Add(&Bumper);Out.Add(&Outfit);Out.Add(&RaceNo);return Out;}
namespace Garage {
struct FEntry {int Index; const TCHAR* Label;const TCHAR** Names=nullptr;};
static const TCHAR* Finish[]={TEXT("Factory"),TEXT("Metallic"),TEXT("Satin"),TEXT("Pearl"),TEXT("Chrome")};
static const TCHAR* Tint[]={TEXT("Factory"),TEXT("Smoke"),TEXT("Bronze"),TEXT("Cobalt"),TEXT("Mirror")};
static const TCHAR* Lamps[]={TEXT("Factory"),TEXT("Warm"),TEXT("Ice"),TEXT("Amber"),TEXT("Rose")};
static const TCHAR* Neon[]={TEXT("Off"),TEXT("Blue"),TEXT("Green"),TEXT("Red"),TEXT("Purple")};
static const TCHAR* Trim[]={TEXT("Stock"),TEXT("Sports"),TEXT("Rally"),TEXT("Aero"),TEXT("Expedition")};
static const TCHAR* Ride[]={TEXT("Factory"),TEXT("Sport"),TEXT("Low"),TEXT("Lift"),TEXT("High")};
static const TCHAR* Bumpers[]={TEXT("Factory"),TEXT("Street"),TEXT("GT"),TEXT("Push bar"),TEXT("Rally lamps")};
static const TCHAR* Clothes[]={TEXT("Match car"),TEXT("Cinder"),TEXT("Tidal"),TEXT("Solar"),TEXT("Flare"),TEXT("Altitude"),TEXT("Iris"),TEXT("Stealth"),TEXT("Glacier"),TEXT("Graphite"),TEXT("Signal"),TEXT("Vintage")};
static const TCHAR* Wings[]={TEXT("Factory"),TEXT("Lip"),TEXT("Ducktail"),TEXT("GT"),TEXT("Double plane")};
static const TCHAR* Pipes[]={TEXT("Factory"),TEXT("Chrome"),TEXT("Titanium"),TEXT("Dual"),TEXT("Side exit")};
static const TCHAR* Brakes[]={TEXT("Factory"),TEXT("Vented"),TEXT("Slotted"),TEXT("Drilled"),TEXT("Carbon")};
static const TCHAR* Tyres[]={TEXT("Factory"),TEXT("Street"),TEXT("Sport"),TEXT("Semi-slick"),TEXT("Slick")};
static const FEntry Rows[]={
    {0,TEXT("Paint"),Paints},{13,TEXT("Finish"),Finish},{2,TEXT("Livery")},{36,TEXT("Race number")},{3,TEXT("Rims")},
    {1,TEXT("Body kit")},{34,TEXT("Bumpers"),Bumpers},{21,TEXT("Rear wing"),Wings},{20,TEXT("Exhaust"),Pipes},{17,TEXT("Accessories"),Trim},{14,TEXT("Glass"),Tint},{15,TEXT("Headlights"),Lamps},
    {16,TEXT("Underglow"),Neon},{35,TEXT("Racing suit"),Clothes},{4,TEXT("Engine")},{18,TEXT("Turbo")},{5,TEXT("Tyres"),Tyres},{6,TEXT("Brakes"),Brakes},{19,TEXT("Ride height"),Ride},
    {7,TEXT("Gear ratio")},{8,TEXT("Drivetrain"),Drives},{9,TEXT("Spring rate")},{10,TEXT("Downforce")},
    {11,TEXT("Lightweight parts")},{12,TEXT("Differential")}
};
}
void FSession::GarageRows() {
    if(FineTune){ChassisRows();return;}
    const auto& V=Fleet[Selected];
    FTuning& T=Tunes.FindOrAdd(V.Id);
    int Index=TuneIndex.FindRef(V.Id);
    auto Add=[&](FString Label,FString Value){Rows.Add(Label);Values.Add(Value);};
    Add(TEXT("Save & drive"),TEXT(""));Add(TEXT("Configuration"),Number(Index+1)+TEXT(" / 4"));
    if(FTuning::Chassis(V))Add(TEXT("Chassis tuning"),TEXT("Advanced"));
    TArray<int32*> Fields=T.Fields();
    for(const auto& Entry:Garage::Rows) {
        if((Entry.Index==20||Entry.Index==21)&&!FTuning::Chassis(V))continue;
        if(Entry.Index==19&&RideOffset(V,3)==0.f)continue;
        if(Entry.Index==34&&!SupportsBumper(V))continue;
        if(Entry.Index==36&&!SupportsNumber(V))continue;
        int Value=*Fields[Entry.Index];Choices.Add(Entry.Index);
        if(Entry.Index==36)Add(Entry.Label,Value?TEXT("#")+Number(Value):FString(TEXT("Factory")));
        else Add(Entry.Label,Entry.Names?FString(Entry.Names[Value]):Number(Value));
    }
    Add(TEXT("Copy to next slot"),Number((Index+1)%4+1));
    Add(TEXT("Factory reset"),TEXT("This slot"));
}
void FSession::GarageAction(int32 Index,int32 By,bool Confirm) {
    if(FineTune){ChassisAction(Index,By,Confirm);return;}
    auto& V=Fleet[Selected];
    int Slot=TuneIndex.FindRef(V.Id);
    if(Index==0){if(Confirm){WriteProfile();Menu(EScreen::Drive);}return;}
    if(Index==1)SelectTune(Slot+By,false);
    else if(Index==Rows.Num()-1){if(!Confirm)return;Tunes.Add(V.Id,FTuning());}
    else if(Index==Rows.Num()-2){
        if(!Confirm)return;
        SelectTune(Slot+1,true);Notify(TEXT("Copied into slot ")+Number((Slot+1)%4+1));
    } else {
        if(Index==2&&FTuning::Chassis(V)){if(Confirm){FineTune=true;Cursor=1;Hover=-1;Refresh();}return;}
        const int Row=Index-(FTuning::Chassis(V)?3:2);
        if(!Choices.IsValidIndex(Row))return;
        const int Field=Choices[Row];
        int& Value=*Tunes.FindOrAdd(V.Id).Fields()[Field];
        const auto Lim=FTuning::Limits(Field);
        if(Field==36&&PC&&(PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::Gamepad_LeftShoulder)||PC->IsInputKeyDown(EKeys::Gamepad_RightShoulder)))By*=10;
        Value=Lim.X+Wrap(Value-Lim.X+By,1+Lim.Y-Lim.X);
    }
    Vehicle(Me(),Selected,true);Refresh();
}
void FSession::Refresh() {
    Rows.Reset();Values.Reset();Choices.Reset();
    auto Add=[&](FString K,FString V={}) {Rows.Add(K);Values.Add(V);};
    switch(Screen) {
    case EScreen::Home:
        Add(TEXT("Free drive"),DepartureName());Add(TEXT("Race browser"),Number(Library.Events.Num()));Add(TEXT("Vehicles"),Number(Fleet.Num()));Add(TEXT("Championships"),FString::Printf(TEXT("%d / %d"),Career.Crowns(),Career.Cups.Num()));Add(TEXT("Garage"));Add(TEXT("Track creator"));Add(TEXT("Multiplayer"));Add(TEXT("Options"));Add(TEXT("Controls"));Add(TEXT("Last replay"));Add(TEXT("Exit game"));break;
    case EScreen::Pause:
        Add(TEXT("Resume"));Add(Race?TEXT("Restart race"):TEXT("Recover vehicle"));Add(TEXT("Race browser"));
        if(Race) Add(Custom?TEXT("Return to creator"):TEXT("Leave race"));else Add(TEXT("Vehicles"));
        if(!Race){Add(TEXT("Garage"));Add(TEXT("Fast travel"));Add(TEXT("Track creator"));if(!Online)Add(TEXT("Repair vehicle"));}
        Add(TEXT("Multiplayer"));Add(TEXT("Options"));Add(TEXT("Controls"));Add(TEXT("Main menu"));break;
    case EScreen::Staging:StageRows();break;
    case EScreen::Championship:Career.ProcessRows(*this);break;
    case EScreen::Network:
        if(RoomPending)Add(TEXT("Cancel"));
        else if(Online) {
            Add(Race?TEXT("Resume race"):TEXT("Drive together"));
            if(Hosting) {
                Add(TEXT("Select race"));
                Add(TEXT("Race current creation"),Draft.Title);
                Add(TEXT("Race saved track"),Number(SaveSlot+1));
                Add(TEXT("Copy room code"),RoomMenu::Format(RoomCode));
                Add(TEXT("Championships"),Number(Career.Cups.Num()));
            }
            Add(Hosting?TEXT("Close room"):TEXT("Leave room"));
        } else {
            Add(TEXT("Host"));
            Add(TEXT("Join with code"),Typing&&NetworkField==1?RoomMenu::Format(FieldValue)+TEXT("_"):FString());
            Add(TEXT("Driver name"),Typing&&NetworkField==4?FieldValue+TEXT("_"):DriverAlias.IsEmpty()?FString(TEXT("Auto")):DriverAlias);
        }
        break;
    case EScreen::Events:
        for(int I=0;I<Library.Events.Num();++I) {
            auto& C=Library.Events[I];
            if(SearchText.IsEmpty()?(Group==9?!C.Minutes:Group==10?!C.BayArea:Group==11?C.Tag!=TEXT("london"):Group==12?C.Tag!=TEXT("wallseries"):Group!=int(C.Group)):!SearchCourse(C))continue;
            const auto* Prior=Career.History.Find(C.Title);
            FString Status=Prior?Career.MedalLabel(Prior->Medal):FString();
            Add(C.Title,C.Minutes?FString::Printf(TEXT("~%d min"),C.Minutes):!Status.IsEmpty()?Status:IsArena(C.Mode)?FString(TEXT("Arena")):FString::Printf(TEXT("%.1f km"),C.Length*.001));
            Choices.Add(I);
        }
        break;
    case EScreen::Fleet:
        for(int I=0;I<Fleet.Num();++I) {
            const auto& V=Fleet[I];
            if(SearchText.IsEmpty()?!FilterVehicle(V):!SearchVehicle(V))continue;
            if(Picking&&!Allowed(V,Library.Events[Event]))continue;
            Add(Favorites.Contains(V.Id)?TEXT("*  ")+V.Name:V.Name,V.Class);Choices.Add(I);
        }break;
    case EScreen::Setup: {
        const bool GridSelect=!League.Active()&&StartOptions(Library.Events[Event]);
        const bool Flying=GridSelect&&!Online&&StartChoice==2;
        const bool Starting=GridOptions(Library.Events[Event]),OneLap=CanQualify(Library.Events[Event]);
        const int Where=GridChoice==3&&!OneLap?0:GridChoice;
        Add(Online&&Hosting?TEXT("Open race lobby"):Starting&&Where==3?TEXT("Start qualifying"):TEXT("Start race"));Add(TEXT("Vehicle"),Fleet[SetupVehicle].Name);Add(TEXT("Opponents"),Flying?FString(TEXT("Best lap")):Library.Events[Event].Returns?Number(Online?Opt.Bots:FMath::Max(1,Opt.Bots)):Library.Events[Event].Opposite?(Online?FString(TEXT("Room or one AI")):FString(TEXT("Head to head"))):Library.Events[Event].Tag==TEXT("haul")?Number(FMath::Clamp(Opt.Bots,0,FMath::Max(0,HaulCapacity-NetSize()))):Library.Events[Event].Mode==EMode::Relay?FString(TEXT("Two crews")):SoloField(Library.Events[Event].Mode)?FString(Library.Events[Event].Mode==EMode::Metro?(Library.Events[Event].Tag==TEXT("gondola")?TEXT("Gondola"):TEXT("Metro")):TEXT("Clock")):Number((IsArena(Library.Events[Event].Mode)||Library.Events[Event].Rival||Library.Events[Event].Returns||Library.Events[Event].Mode==EMode::Breakaway||Library.Events[Event].Mode==EMode::Intercept)&&!Online?FMath::Max(1,Opt.Bots):Opt.Bots));Add(TEXT("Driving level"),Difficulties[Opt.Skill]);
        const bool Bowl=Library.Events[Event].Tag==TEXT("bowl");
        const auto& SelectedCourse=Library.Events[Event];
        if(SelectedCourse.Returns) {
            const int Passes=SelectedCourse.LegsFor(DurationChoice);
            const int Estimate=SelectedCourse.ReturnMinutes(Passes);
            Add(TEXT("Race length"),FString::Printf(TEXT("%s~%d min   /   %d legs"),DurationChoice?TEXT(""):TEXT("Auto   "),Estimate,Passes));
        } else if(CanSetStint(SelectedCourse)&&!Flying) {
            const int N=Opt.Laps?Opt.Laps:SelectedCourse.Laps;
            const int Seconds=FMath::RoundToInt(N*SecondsPerLap(SelectedCourse,Fleet[SetupVehicle]));
            const auto Hint=Seconds<90?FString::Printf(TEXT("~%d sec"),Seconds):FString::Printf(TEXT("~%d min"),FMath::RoundToInt(Seconds/60.f));
            Add(TEXT("Laps"),FString::Printf(TEXT("%s%d   /   %s"),Opt.Laps?TEXT(""):TEXT("Auto   "),N,*Hint));
        } else Add(TEXT("Laps"),Bowl?FString(TEXT("100 seconds")):IsArena(Library.Events[Event].Mode)?FString(TEXT("Arena")):Library.Events[Event].Closed?(Opt.Laps?Number(Opt.Laps):TEXT("Default")):TEXT("Sprint"));
        if(GridSelect)Add(TEXT("Start"),Flying?TEXT("Solo hot laps"):StartChoice?TEXT("Rolling"):TEXT("Standing"));
        if(Starting)Add(TEXT("Grid position"),Where==3?TEXT("Qualify"):Where==2?TEXT("Back"):Where==1?TEXT("Middle"):TEXT("Front"));
        Add(TEXT("Weather"),Library.Events[Event].Tag==TEXT("nightshift")?TEXT("Clear"):WeatherNames[Opt.Weather]);Add(TEXT("Light"),Library.Events[Event].Tag==TEXT("nightshift")?TEXT("Sunset"):LightNames[Opt.Hour]);Add(TEXT("Contact"),Flying||Bowl?FString(TEXT("Off")):Toggle(IsArena(Library.Events[Event].Mode)||Library.Events[Event].Mode==EMode::Intercept||Opt.Collide));Add(TEXT("Slipstream"),Toggle(!Flying&&!Bowl&&!IsArena(Library.Events[Event].Mode)&&Opt.Draft));Add(TEXT("Catch-up"),Toggle(!Flying&&!Bowl&&!IsArena(Library.Events[Event].Mode)&&Opt.Catchup));Add(TEXT("Boost"),Levels[Opt.Boost]);Add(TEXT("Gravity"),Levels[Opt.Gravity]);Add(TEXT("Traffic"),!Flying&&Library.Events[Event].Group==EEvent::City&&!Online?Toggle(EventTraffic):FString(TEXT("Off")));
        Add(TEXT("Field"),Library.Events[Event].Rival?TEXT("Showdown"):Library.Events[Event].Mode==EMode::Intercept&&!VehicleRule?TEXT("Patrol vehicles"):VehicleRule==1?TEXT("One make"):VehicleRule==2?TEXT("Mixed class"):VehicleRule==3?TEXT("Same class"):VehicleRule==4?TEXT("Similar speed"):TEXT("Open"));
        Add(TEXT("Garage tuning"),Toggle(TunedRace()));Add(TEXT("Arsenal"),TEXT("32 weapons"));
        if(!IsArena(Library.Events[Event].Mode)) {
            Add(TEXT("Checkpoints"),GateRule==1?TEXT("Wide"):GateRule==2?TEXT("Precision"):TEXT("Normal"));
            Add(TEXT("Recovery penalty"),RecoveryRule==1?FString(TEXT("None")):FString::Printf(TEXT("%.1f s"),RecoveryCost()*(Library.Events[Event].SoloJob()?10.f:1.f)));
            const bool NightRace=Library.Events[Event].Tag==TEXT("nightshift");
            Add(TEXT("Day length"),DayLengths[NightRace?2:Opt.Cycle]);
            Add(TEXT("Forecast"),Forecasts[NightRace?4:Opt.Forecast]);
            if(Library.Events[Event].HasPits()){
                Add(TEXT("Starting tyres"),FStint::Name(StartingSet));
                Add(TEXT("Tyre wear"),TyreUse==1?TEXT("Normal"):TEXT("Double"));
                const int L=Opt.Laps?Opt.Laps:Library.Events[Event].Laps;
                Add(TEXT("Required stops"),Number(Flying?0:Library.Events[Event].RequiredStops(L)));
            }
            if(Library.Events[Event].Mode==EMode::Intercept)Add(TEXT("Your role"),Lobby.Runner==0?TEXT("Runner"):TEXT("Patrol"));
        }
        break;
    }
    case EScreen::Settings:
        Add(TEXT("Time of day"),LightNames[Opt.Hour]);Add(TEXT("Weather"),WeatherNames[Opt.Weather]);Add(TEXT("Camera FOV"),Number(Opt.FOV));
        Add(TEXT("Volume"),Number(Opt.Volume));Add(TEXT("Speed units"),Opt.Units?TEXT("MPH"):TEXT("KM/H"));Add(TEXT("Traction control"),Toggle(Opt.TC));Add(TEXT("ABS"),Toggle(Opt.ABS));
        Add(TEXT("Stunt assist"),Levels[Opt.Assist]);Add(TEXT("Gravity"),Levels[Opt.Gravity]);Add(TEXT("Boost power"),Levels[Opt.Boost]);Add(TEXT("Invert camera Y"),Toggle(LegacyLook));Add(TEXT("Telemetry"),Toggle(Opt.Telemetry));Add(TEXT("Traffic"),Opt.Traffic==2?TEXT("Busy"):Opt.Traffic?TEXT("Light"):TEXT("Off"));Add(TEXT("Personal best ghost"),Toggle(Opt.Ghost));Add(TEXT("Flight gate assist"),Toggle(AircraftGuide));Add(TEXT("Pin weapon HUD"),Toggle(Opt.Weapons));Add(TEXT("Turn guidance"),Toggle(TurnGuide));
        Add(TEXT("Gearbox"),ManualGearbox?TEXT("Manual"):TEXT("Automatic"));
        Add(TEXT("Engines"),Number(EngineMix)+TEXT("%"));Add(TEXT("Road and weather"),Number(WorldMix)+TEXT("%"));
        Add(TEXT("Finish camera"),Toggle(FinishCamera));
        Add(TEXT("Cabin mirror"),MirrorRate==2?TEXT("36 FPS"):MirrorRate?TEXT("18 FPS"):TEXT("Off"));
        Add(TEXT("Controller vibration"),Vibration==2?TEXT("Strong"):Vibration?TEXT("Light"):TEXT("Off"));
        Add(TEXT("Day length"),DayLengths[Opt.Cycle]);Add(TEXT("Forecast"),Forecasts[Opt.Forecast]);
        break;
    case EScreen::Garage:GarageRows();break;
    case EScreen::Creator:WorkshopRows();break;
    case EScreen::Map:MapRows();break;
    case EScreen::Results:
        if(ResultsFrozen) {
            if(League.Active()&&League.Table.Awarded)Add(League.ShowTable?TEXT("Round results"):TEXT("Series standings"));
            Add(TEXT("Return to free drive"),TEXT("Room closed"));
            Add(TEXT("Multiplayer"));
            break;
        }
        if(Qualifying) {
            Add(TEXT("Start race"),TEXT("P")+Number(Me().Place));
            Add(TEXT("Qualify again"));Add(TEXT("Race browser"));Add(TEXT("Free drive"));break;
        }
        if(League.Active()){League.Rows(*this);break;}
        if(Career.Active()) {
            const auto& Cup=Career.Cups[Career.Running];
            Add(Cup.Complete()?TEXT("Race series again"):TEXT("Next round"),Cup.Complete()?FString():FString::Printf(TEXT("%d / %d"),Cup.Round+1,Cup.Races.Num()));
            Add(Cup.Complete()?TEXT("Championships"):TEXT("Save and return"));Add(TEXT("Free drive"));if(Tape)Add(TEXT("Watch replay"));
        } else if(Online&&!Hosting){Add(TEXT("Spectate"));Add(TEXT("Session"));Add(TEXT("Disconnect"));}
        else {Add(TEXT("Restart"));Add(Custom?TEXT("Edit track"):TEXT("Race browser"));Add(TEXT("Free drive"));if(Online)Add(TEXT("Spectate"));else if(Tape)Add(TEXT("Watch replay"));}
        break;
    case EScreen::Help:
        Add(TEXT("Keyboard & mouse"));Add(TEXT("Controller buttons"));Add(TEXT("Stick dead zone"),Number(DeadZone)+TEXT("%"));
        Add(TEXT("Invert stick pitch"),Toggle(InvertPitch));Add(TEXT("Back"));break;
    case EScreen::Bindings:BindingRows();break;
    default:break;
    }
    MenuSize=Rows.Num();
    Cursor=FMath::Clamp(Cursor,0,FMath::Max(0,MenuSize-1));
}
void FSession::Menu(EScreen Page,int32 Row) {
    if(Screen==EScreen::Network&&Page!=Screen){Typing=ReplaceField=false;FieldValue.Reset();}
    if(Page!=Screen){FocusSearch=ReplaceSearch=false;SearchText.Reset();SearchPrior.Reset();}
    if(Page==EScreen::Events&&Career.Active()) {FreeDrive();}
    if(Page==EScreen::Events&&League.Active()&&Race){Notify(TEXT("Leave the championship to change races"));return;}
    if(IslandTool&&IslandTool->Recording&&Page!=EScreen::Drive&&Page!=EScreen::Pause&&Page!=EScreen::Fleet&&Page!=EScreen::Settings&&Page!=EScreen::Help)IslandTool->Recording=false;
    if(Page==EScreen::Creator&&Online){Notify(TEXT("Leave the room to edit tracks"));return;}
    if(Screen==EScreen::Creator&&Page!=Screen)WorkshopExit();
    if(Page==EScreen::Settings||(Page==EScreen::Help&&Screen!=EScreen::Bindings)) BackScreen=Screen;
    if(Page==EScreen::Fleet) {
        BrowserOrigin=Screen;
        BrowseReturn=Cursor;
        Filter=0;
    } else Picking=false;
    if(Page!=EScreen::Fleet&&Page!=EScreen::Setup&&ExhibitIndex>=0)ClosePreview();
    RepeatTime=0;MenuRepeatX=MenuRepeatY=0;
    if(Page!=EScreen::Garage)FineTune=false;
    else if(ShowLoan){Vehicle(Me(),Selected,true);Notify(TEXT("Loaded your personal setup"));}
    Screen=Page;Cursor=Row;Hover=-1;Buttons.Reset();
    if(Page==EScreen::Home&&!Race&&!Online)PreviewDeparture();
    if(Page==EScreen::Creator)WorkshopPreview();
    if(Page==EScreen::Map&&Nav){
        Nav->Drag=Nav->Reticle=Nav->PointerIn=false;
        if(!Bench&&!Row&&!Nav->Category&&!Nav->Zoom&&(Me().S.Pos.X>8300.||Me().S.Pos.X< -5500.)) {
            double Best=DBL_MAX;
            for(int I=0;I<Nav->Landmarks.Num();++I) {
                const double D=FVector::DistSquared2D(Me().S.Pos,Nav->Landmarks[I].P);
                if(D<Best){Best=D;Cursor=I;}
            }
            Nav->Zoom=1;
        }
        Nav->FocusRow=Nav->Pointed=-1;Nav->Scale=0;
        if(!Headless)Nav->Terrain(Island);
    }
    ViewYaw=ViewPitch=0;Cut=true;
    if(PC&&!Headless) {
        if(Page==EScreen::Drive||Page==EScreen::Spectate) {PC->bShowMouseCursor=false;PC->SetInputMode(FInputModeGameOnly());}
        else { FInputModeGameAndUI Mode;Mode.SetHideCursorDuringCapture(false);Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);PC->SetInputMode(Mode);PC->bShowMouseCursor=true;}
    }
    Refresh();
    if(Page==EScreen::Fleet||Page==EScreen::Setup)PreviewVehicle();
}
void FSession::Back() {
    switch(Screen) {
    case EScreen::Settings:case EScreen::Help:WriteProfile();Menu(BackScreen);break;
    case EScreen::Bindings:Menu(EScreen::Help,int(PadPage));break;
    case EScreen::Fleet:Menu(BrowserOrigin,BrowseReturn);break;
    case EScreen::Staging:StageClose(false);break;
    case EScreen::Championship:if(Online)Menu(EScreen::Network,5);else Menu(EScreen::Home,3);break;
    case EScreen::Setup:
        if(League.Active()){const int Item=League.Table.Series-1;League=FClubLeague();LeagueChanged();Menu(EScreen::Championship,Item);break;}
        Menu(EScreen::Events);Cursor=FMath::Max(0,Choices.IndexOfByKey(Event));break;
    case EScreen::Garage:if(FineTune){CloseChassis();break;}WriteProfile();Menu(EScreen::Drive);break;
    case EScreen::Results:
        if(ResultsFrozen){NetStop();FreeDrive();break;}
        if(League.Active()){Notify(TEXT("Use the series menu to continue or leave"));break;}
        if(Online&&!Hosting)Menu(EScreen::Network);else FreeDrive();break;
    case EScreen::Network:
        if(RoomPending) {
            const int ReturnRow=Hosting?0:1;
            NetStop();FreeDrive();Menu(EScreen::Network,ReturnRow);
        } else if(Online)Menu(EScreen::Drive);
        else Menu(EScreen::Home,6);
        break;
    case EScreen::Drive:Menu(EScreen::Pause);break;
    default: Menu(EScreen::Drive);break;
    }
}
void FSession::NetMenu() {
    auto Tap=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
    int Click=-1;
    float X=0,Y=0;
    if(PC->GetMousePosition(X,Y)) {
        const bool Press=Tap(EKeys::LeftMouseButton);
        const FVector2D Now(X,Y);
        if(Press||!Now.Equals(Pointer,1.)) {
            Pointer=Now;
            for(const auto& B:Buttons)if(X>=B.A.X&&X<=B.B.X&&Y>=B.A.Y&&Y<=B.B.Y) {
                if(RoomMenu::IsKey(B.Index))Hover=B.Index;
                if(Press)Click=B.Index;
                break;
            }
        }
    }
    const bool Confirm=Tap(EKeys::Enter)||Click==-11||(Click>=0&&Click==Cursor);
    const bool PadA=Tap(EKeys::Gamepad_FaceButton_Bottom);
    const bool Cancel=Click==-10||Tap(EKeys::Escape)||Tap(EKeys::RightMouseButton)||Tap(EKeys::Gamepad_FaceButton_Right);
    auto End=[&](){
        Typing=ReplaceField=false;FieldValue.Reset();RoomStatus.Reset();Hover=-1;
        MenuRepeatX=MenuRepeatY=0;Refresh();
    };
    if(Cancel){End();return;}
    if(NetworkField==4) {
        if(Confirm||PadA){DriverAlias=LinkWire::CleanName(FieldValue);WriteProfile();End();}
        else if(EditLabel(PC,FieldValue,ReplaceField,16))Refresh();
        return;
    }
    const bool Ctrl=Held(EKeys::LeftControl)||Held(EKeys::RightControl);
    if(Click==RoomMenu::Paste||Tap(EKeys::Gamepad_FaceButton_Top)||(Ctrl&&Tap(EKeys::V))) {
        FString PasteText;
        FPlatformApplicationMisc::ClipboardPaste(PasteText);
        const FString Pasted=PasteText.Len()<=64?CleanCode(PasteText):FString();
        if(Pasted.Len()!=8){RoomStatus=TEXT("Paste the eight-character room code.");return;}
        FieldValue=Pasted;RoomStatus.Reset();Refresh();return;
    }
    if(Click==RoomMenu::Erase||Tap(EKeys::BackSpace)||Tap(EKeys::Delete)||Tap(EKeys::Gamepad_FaceButton_Left)) {
        if(Tap(EKeys::Delete)||Ctrl)FieldValue.Reset();
        else if(FieldValue.Len())FieldValue.LeftChopInline(1);
        RoomStatus.Reset();Refresh();return;
    }
    if(Confirm||(PadA&&FieldValue.Len()==8)) {
        const FString Code=CleanCode(FieldValue);
        if(Code.Len()!=8){RoomStatus=TEXT("Enter all eight characters to join.");return;}
        End();StartRoom(Code);return;
    }
    if(Ctrl)return;
    const float LX=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX),LY=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    const int H=int(Held(EKeys::Right)||Held(EKeys::Gamepad_DPad_Right)||LX>.6f)-int(Held(EKeys::Left)||Held(EKeys::Gamepad_DPad_Left)||LX<-.6f);
    const int V=H?0:int(Held(EKeys::Down)||Held(EKeys::Gamepad_DPad_Down)||LY<-.6f)-int(Held(EKeys::Up)||Held(EKeys::Gamepad_DPad_Up)||LY>.6f);
    const bool Changed=H!=MenuRepeatX||V!=MenuRepeatY;
    MenuRepeatX=H;MenuRepeatY=V;
    if(!RoomMenu::IsKey(Hover))Hover=RoomMenu::FirstKey;
    if((H||V)&&(Changed||Total>=RepeatTime)) {
        RepeatTime=Total+(Changed?.35f:.12f);
        const int Key=RoomMenu::FirstKey-Hover;
        const int Col=Wrap(Key%RoomMenu::Columns+H,RoomMenu::Columns);
        const int Row=Wrap(Key/RoomMenu::Columns+V,RoomMenu::Count/RoomMenu::Columns);
        Hover=RoomMenu::FirstKey-Row*RoomMenu::Columns-Col;
        Tone(340,.025f);
    }
    auto Put=[&](TCHAR C){
        if(FieldValue.Len()>=8){RoomStatus=TEXT("Code full. Delete a character to change it.");return;}
        if(CleanCode(FString::Chr(C)).IsEmpty()){RoomStatus=TEXT("Room codes skip I, O, 0 and 1.");return;}
        FieldValue.AppendChar(C);RoomStatus.Reset();Refresh();
    };
    if(PadA||RoomMenu::IsKey(Click)) {
        Put(RoomMenu::Keys[RoomMenu::FirstKey-Hover]);return;
    }
    static const FKey Letters[]={EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,EKeys::G,EKeys::H,EKeys::I,EKeys::J,EKeys::K,EKeys::L,EKeys::M,EKeys::N,EKeys::O,EKeys::P,EKeys::Q,EKeys::R,EKeys::S,EKeys::T,EKeys::U,EKeys::V,EKeys::W,EKeys::X,EKeys::Y,EKeys::Z};
    static const FKey Digits[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine};
    static const FKey Pad[]={EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
    for(int I=0;I<26;++I)if(Tap(Letters[I]))Put('A'+I);
    for(int I=0;I<10;++I)if(Tap(Digits[I])||Tap(Pad[I]))Put('0'+I);
}
void FSession::Action(int ChangeBy,bool Accept) {
    int C=Cursor;
    if(!Rows.IsValidIndex(C))return;
    int D=ChangeBy?ChangeBy:1;
    auto Adjust=[&](int& V,int N){V=Wrap(V+D,N);};
    if(Screen==EScreen::Home&&!Online&&!Race) {
        if(C==0&&ChangeBy&&!Me().V.Air()&&!Me().V.Sea()) {
            Adjust(Departure,7);PreviewDeparture();Refresh();return;
        }
    }
    if(Screen==EScreen::Staging){StageAction(C,Accept);return;}
    if(Screen==EScreen::Championship){
        if(Online){if(Accept)League.Start(*this,C);return;}
        if(Accept)Career.Start(*this,C);else if(ChangeBy)Career.RecordsPage=!Career.RecordsPage;return;
    }
    if(Screen==EScreen::Network) {
        if(RoomPending){if(Accept)Back();return;}
        if(!Accept) {
            if(C==3&&Hosting){Adjust(SaveSlot,24);Refresh();}
            return;
        }
        if(Online) {
            if(C==0)Menu(EScreen::Drive);
            else if(C==Rows.Num()-1){NetStop();FreeDrive();Menu(EScreen::Network);}
            else if(C==4&&Hosting)CopyInvite();
            else if(C==5&&Hosting){if(Race){Notify(TEXT("Leave the current race first"));return;}Career.RecordsPage=false;Menu(EScreen::Championship);}
            else if(C==2||C==3) {
                if(Race){Notify(TEXT("Leave the current race first"));return;}
                FString Raw;
                if(C==3&&!FFileHelper::LoadFileToString(Raw,*WorkshopFile())){Notify(TEXT("Choose a populated track slot"));return;}
                ShareRoute(C==3?Raw:Draft.ToJson());
            }else Menu(EScreen::Events);
        } else if(C==0)StartRoom();
        else {
            NetworkField=C==1?1:4;
            Typing=true;ReplaceField=C==2;
            FieldValue=C==1?FString():DriverAlias;
            RoomStatus.Reset();Hover=C==1?RoomMenu::FirstKey:-1;
            MenuRepeatX=MenuRepeatY=0;Refresh();
        }
        return;
    }
    if(Online&&!Hosting && (Screen==EScreen::Events || Screen==EScreen::Setup || Screen==EScreen::Creator)) {
        Menu(EScreen::Network);Notify(TEXT("The host selects the race"));return;
    }
    if(Screen==EScreen::Events) {
        if(ChangeBy) {
            CycleCategory(D);
        } else if(Accept) {
            StartEventSetup(Choices[C]);
        }
        return;
    }
    if(Screen==EScreen::Fleet) {
        if(ChangeBy)CycleCategory(D);
        else if(Accept) {
            int Choice=Choices[C];
            if(Picking&&BrowserOrigin==EScreen::Staging){
                auto& Pick=Lobby.Seats[Lobby.Local];Pick.Vehicle=Choice;Pick.Ready=Hosting;
                Menu(EScreen::Staging,1);
            }
            else if(Picking){SetupVehicle=Choice;Menu(EScreen::Setup,1);}
            else {Menu(EScreen::Drive);Choose(Choice);WriteProfile();}
        }
        return;
    }
    if(Screen==EScreen::Setup) {
        if(!League.Active()&&StartOptions(Library.Events[Event])) {
            if(C==5){Adjust(StartChoice,Online?2:3);Refresh();return;}
            if(C>5)--C;
            if(StartChoice==2&&!Online&&(C==2||C==3||(C>=7&&C<=9)||C==12||C==15)) {
                Notify(TEXT("Hot laps use a clear circuit and a best-lap ghost"));return;
            }
        }
        if(GridOptions(Library.Events[Event])) {
            if(C==5){
                const bool Single=CanQualify(Library.Events[Event]);
                if(!Single&&GridChoice==3)GridChoice=0;
                Adjust(GridChoice,Single?4:3);
                if(GridChoice==3)Notify(TEXT("One flying lap    /    Resets send you to the back"));
                Refresh();return;
            }
            if(C>5)--C;
        }
        if(auto Other=Library.Events[Event].Rival;Other&&(C==1||C==13)) {
            SetupVehicle=Id(Fleet[SetupVehicle].Id==Other->Vehicle?Library.Events[Event].Vehicle:Other->Vehicle);
            ExhibitIndex=-1;Refresh();PreviewVehicle();
            Notify(Fleet[SetupVehicle].Name+TEXT("   /   ")+FString::Printf(TEXT("%.2f km"),(Fleet[SetupVehicle].Id==Other->Vehicle?Other->Length:Library.Events[Event].Length)*.001f));
            return;
        }
        if(Library.Events[Event].Tag==TEXT("nightshift")&&(C==5||C==6||C==18||C==19)){Notify(TEXT("After Hours has a changing forecast and a sunset start"));return;}
        if(Library.Events[Event].Mode==EMode::Intercept&&C==7){Notify(TEXT("Interception uses contact"));return;}
        if(Library.Events[Event].Mode==EMode::Relay&&(C==2||C==4)){Notify(TEXT("Relay crews have fixed legs"));return;}
        if(SoloField(Library.Events[Event].Mode)&&(C==2||C==3)){Notify(TEXT("This challenge has no AI opponents"));return;}
        if(Library.Events[Event].Tag==TEXT("bowl")&&(C==4||(C>=7&&C<=9))) {Notify(TEXT("The bowl is a 100 second non-contact session"));return;}
        if(IsArena(Library.Events[Event].Mode)&&(C==4||(C>=7&&C<=9))) {Notify(TEXT("Arena contact rules are fixed"));return;}
        switch(C) {
        case 0:if(Accept){if(Online&&Hosting)StageRace();else {Selected=SetupVehicle;BeginRace(Event);}}return;
        case 1:Picking=true;Menu(EScreen::Fleet);Cursor=FMath::Max(0,Choices.IndexOfByKey(SetupVehicle));PreviewVehicle();return;
        case 2:if(Library.Events[Event].Opposite&&!Library.Events[Event].Returns)break;if(Library.Events[Event].Tag==TEXT("haul")){int MaxBots=FMath::Max(0,HaulCapacity-NetSize());Opt.Bots=FMath::Min(Opt.Bots,MaxBots);Adjust(Opt.Bots,MaxBots+1);break;}Adjust(Opt.Bots,16);if(!Online&&(IsArena(Library.Events[Event].Mode)||Library.Events[Event].Rival||Library.Events[Event].Returns||Library.Events[Event].Mode==EMode::Breakaway||Library.Events[Event].Mode==EMode::Intercept)&&!Opt.Bots)Opt.Bots=D<0?15:1;break;
        case 3:Adjust(Opt.Skill,3);break;
        case 4:if(Library.Events[Event].Returns)Adjust(DurationChoice,9);else if(Library.Events[Event].Closed)Adjust(Opt.Laps,31);break;
        case 5:Adjust(Opt.Weather,3);SetWeather(false,true);break;
        case 6:Adjust(Opt.Hour,4);SetWeather(true,false);break;
        case 7:Opt.Collide=!Opt.Collide;break;
        case 8:Opt.Draft=!Opt.Draft;break;
        case 9:Opt.Catchup=!Opt.Catchup;break;
        case 10:Adjust(Opt.Boost,3);break;
        case 11:Adjust(Opt.Gravity,3);break;
        case 12:if(Library.Events[Event].Group==EEvent::City&&!Online)EventTraffic=!EventTraffic;break;
        case 13:Adjust(VehicleRule,5);if(VehicleRule==1||VehicleRule>=3){SetupVehicle=Id(Library.Events[Event].Vehicle);PreviewVehicle();}break;
        case 14:if(!Online||Hosting){if(Online)LANCustom=!LANCustom;else Stock=!Stock;ExhibitIndex=-1;PreviewVehicle();}break;
        case 15:Notify(TEXT("Alt for wheel   /   4 Sniper   5 RPG   6 Mine"));return;
        case 16:Adjust(GateRule,3);break;
        case 17:Adjust(RecoveryRule,3);break;
        case 18:Adjust(Opt.Cycle,5);break;
        case 19:Adjust(Opt.Forecast,5);SetWeather(false,true);break;
        case 20:if(Library.Events[Event].HasPits())Adjust(StartingSet,5);else Lobby.Runner=Lobby.Runner?0:1;break;
        case 21:TyreUse=3-TyreUse;break;
        case 22:Notify(TEXT("Call the crew with I    /    Each missed stop adds 45 s"));break;
        }
        Refresh();return;
    }
    if(Screen==EScreen::Garage){GarageAction(C,D,Accept);return;}
    if(Screen==EScreen::Settings) {
        if(NightShift()&&(C<=1||C==23||C==24)){Notify(TEXT("After Hours runs to a timed forecast"));return;}
        if(Online&&!Hosting&&(C<=1||(C>=5&&C<=9)||C==23||C==24)){Notify(TEXT("The host sets session weather and driving rules"));return;}
        switch(C) {
        case 0:Adjust(Opt.Hour,4);SetWeather(true,false);break;
        case 1:Adjust(Opt.Weather,3);SetWeather(false,true);break;
        case 2:Opt.FOV=FMath::Clamp(Opt.FOV+2*D,64,110);break;
        case 3:Opt.Volume=FMath::Clamp(Opt.Volume+5*D,0,100);break;
        case 4:Adjust(Opt.Units,2);break;
        case 5:Opt.TC=!Opt.TC;break;
        case 6:Opt.ABS=!Opt.ABS;break;
        case 7:Adjust(Opt.Assist,3);break;
        case 8:Adjust(Opt.Gravity,3);break;
        case 9:Adjust(Opt.Boost,3);break;
        case 10:LegacyLook=!LegacyLook;break;
        case 11:Opt.Telemetry=!Opt.Telemetry;break;
        case 12:Adjust(Opt.Traffic,3);break;
        case 13:Opt.Ghost=!Opt.Ghost;break;
        case 14:AircraftGuide=!AircraftGuide;break;
        case 15:Opt.Weapons=!Opt.Weapons;break;
        case 16:TurnGuide=!TurnGuide;break;
        case 17:ManualGearbox=!ManualGearbox;break;
        case 18:EngineMix=FMath::Clamp(EngineMix+5*D,0,100);break;
        case 19:WorldMix=FMath::Clamp(WorldMix+5*D,0,100);break;
        case 20:FinishCamera=!FinishCamera;break;
        case 21:Adjust(MirrorRate,3);break;
        case 22:Adjust(Vibration,3);break;
        case 23:Adjust(Opt.Cycle,5);break;
        case 24:Adjust(Opt.Forecast,5);SetWeather(false,true);break;
        }
        Refresh();return;
    }
    if(Screen==EScreen::Map){MapAction(ChangeBy,Accept);return;}
    if(Screen==EScreen::Creator){WorkshopAction(C,D,Accept);return;}
    if(Screen==EScreen::Help){
        if(C==2){DeadZone=FMath::Clamp(DeadZone+D,0,35);Refresh();}
        if(C==3){InvertPitch=!InvertPitch;Refresh();}
        if(Accept&&C<2){PadPage=C==1;Menu(EScreen::Bindings);}
        if(Accept&&C==4)Back();
        return;
    }
    if(Screen==EScreen::Bindings){if(Accept)ChangeBinding(C);return;}
    if(!Accept)return;
    if(Screen==EScreen::Home) {
        if(C==0)Menu(EScreen::Drive);
        if(C==1){Group=Departure==1?11:Departure<=3?10:0;Menu(EScreen::Events);}
        if(C==2)Menu(EScreen::Fleet,Selected);
        if(C==3){Career.RecordsPage=false;Menu(EScreen::Championship);}
        if(C==4)Menu(EScreen::Garage);
        if(C==5)Menu(EScreen::Creator);
        if(C==6)Menu(EScreen::Network);
        if(C==7)Menu(EScreen::Settings);
        if(C==8)Menu(EScreen::Help);
        if(C==9)Review(true);
        if(C==10)UKismetSystemLibrary::QuitGame(Driver,PC,EQuitPreference::Quit,false);
    } else if(Screen==EScreen::Pause) {
        int N=Rows.Num();
        if(C==0)Menu(EScreen::Drive);
        else if(C==1){Menu(EScreen::Drive);Reset(Race);}
        else if(C==2)Menu(EScreen::Events);
        else if(C==3&&Race&&Online&&!Hosting){NetStop();FreeDrive();}
        else if(C==3&&Race){bool Editing=Custom;FreeDrive();if(Editing)Menu(Online?EScreen::Network:EScreen::Creator);}
        else if(C==3)Menu(EScreen::Fleet,Selected);
        else if(C==N-4){if(!Online&&Race)Notify(TEXT("Leave the race to join a session"));else Menu(EScreen::Network);}
        else if(C==N-3)Menu(EScreen::Settings);
        else if(C==N-2)Menu(EScreen::Help);
        else if(C==N-1){if(Online)NetStop();FreeDrive();Menu(EScreen::Home);}
        else if(C==4)Menu(EScreen::Garage);
        else if(C==5)Menu(EScreen::Map);
        else if(C==6)Menu(EScreen::Creator);
        else if(C==7&&!Race&&!Online){Me().S.Repair();Menu(EScreen::Drive);Notify(TEXT("Vehicle repaired"));}
    } else if(Screen==EScreen::Results) {
        if(ResultsFrozen){
            if(C==0&&League.Active()&&League.Table.Awarded){League.ShowTable=!League.ShowTable;Refresh();return;}
            const bool Network=C==Rows.Num()-1;
            NetStop();FreeDrive();
            if(Network)Menu(EScreen::Network);
            return;
        }
        if(Qualifying) {
            if(C==0)JoinGrid();
            else if(C==1)Reset(true);
            else {FreeDrive();if(C==2)Menu(EScreen::Events);}
            return;
        }
        if(League.Active()){League.Action(*this,C);return;}
        if(Career.Active()){Career.ResultAction(*this,C);return;}
        if(Online&&((C==0&&!Hosting)||C==3)){
            Watch=1;Cut=true;Menu(EScreen::Spectate);return;
        }
        if(Online&&!Hosting){
            if(C==2){NetStop();FreeDrive();}else Menu(EScreen::Network);
            return;
        }
        if(C==3){Review();return;}
        if(C==0)Reset(true);
        else if(C==1){bool EditMode=Custom;FreeDrive();Menu(EditMode?(Online?EScreen::Network:EScreen::Creator):EScreen::Events);}
        else FreeDrive();
    }
}
void FSession::InputMenu() {
    if(Screen==EScreen::Results&&Splits&&!Splits->History.IsEmpty()) {
        auto Pressed=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        if(Pressed(EKeys::Tab)||Pressed(EKeys::Gamepad_FaceButton_Left)){
            Splits->Report=!Splits->Report;Tone(460,.07f);return;
        }
        if(Splits->Report){
            const int Direction=int(Pressed(EKeys::PageUp)||Pressed(EKeys::Gamepad_LeftShoulder))-int(Pressed(EKeys::PageDown)||Pressed(EKeys::Gamepad_RightShoulder));
            if(Direction){Splits->Scroll=FMath::Clamp(Splits->Scroll+Direction*10,0,FMath::Max(0,Splits->History.Num()-12));return;}
        }
    }
    if(Custom&&!Online&&Screen==EScreen::Results&&PC->WasInputKeyJustPressed(EKeys::F5)) {
        FreeDrive();Menu(EScreen::Creator,2);return;
    }
    if(Capturing.IsValid()){ListenBinding();return;}
    if(Screen==EScreen::Network&&!RoomPending&&!Typing&&
       (PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl))) {
        if(Online&&Hosting&&PC->WasInputKeyJustPressed(EKeys::C)){CopyInvite();return;}
        if(!Online&&Cursor==1&&PC->WasInputKeyJustPressed(EKeys::V))Action(0,true);
    }
    if(Typing){NetMenu();return;}
    if(Screen==EScreen::Creator&&WorkshopKeys())return;
    if((Screen==EScreen::Events||Screen==EScreen::Fleet)&&SearchInput())return;
    if(Screen==EScreen::Fleet&&!Picking&&!Race&&!Online&&Choices.IsValidIndex(Cursor)&&
       (PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top)||
       (PC->WasInputKeyJustPressed(EKeys::Enter)&&(PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift))))) {
        if(IslandTool&&IslandTool->Recording){const int Model=Choices[Cursor];Menu(EScreen::Drive);Choose(Model);return;}
        TransformHere(Choices[Cursor]);return;
    }
    if(Screen==EScreen::Setup&&Library.Events.IsValidIndex(Event)&&
        (PC->WasInputKeyJustPressed(EKeys::L)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))) {
        const auto& Course=Library.Events[Event];
        if(Course.Returns)DurationChoice=(DurationChoice+1)%9;
        else if(CanSetStint(Course)&&(Online||StartChoice!=2||!StartOptions(Course)))
            Opt.Laps=LongerStint(Course,Fleet[SetupVehicle],Opt.Laps);
        else return;
        Cursor=4;Refresh();Tone(410,.048f);return;
    }
    if(Screen==EScreen::Events) {
        if(PC->WasInputKeyJustPressed(EKeys::L)) {
            Group=Group==9?0:9;SearchText.Reset();Cursor=0;Refresh();return;
        }
        if(PC->WasInputKeyJustPressed(EKeys::I)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top)){
            if(Race)Notify(TEXT("Leave the race to reload imports"));else LoadImports(true);
            return;
        }
        if(Choices.IsValidIndex(Cursor)&&(PC->WasInputKeyJustPressed(EKeys::E)||PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Left))) {
            if(Library.Events[Choices[Cursor]].Returns||!Library.Events[Choices[Cursor]].StageStarts.IsEmpty()){Notify(TEXT("This event uses a fixed course"));return;}
            OpenImported(Choices[Cursor],PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift)||PC->IsInputKeyDown(EKeys::Gamepad_LeftTrigger));return;
        }
    }
    if(Screen==EScreen::Map&&MapKeys())return;
    auto Tap=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(Tap(EKeys::Escape)||Tap(EKeys::BackSpace)||Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Gamepad_Special_Right)) {Back();return;}
    auto Held=[&](FKey Key){return PC->IsInputKeyDown(Key);};
    const float StickX=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    const float StickY=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    const bool IsList=Screen==EScreen::Fleet||Screen==EScreen::Events;
    const int Up=Held(EKeys::W)||Held(EKeys::Up)||Held(EKeys::Gamepad_DPad_Up)||(StickY>.6f&&FMath::Abs(StickY)>FMath::Abs(StickX));
    const int Down=Held(EKeys::S)||Held(EKeys::Down)||Held(EKeys::Gamepad_DPad_Down)||(StickY<-.6f&&FMath::Abs(StickY)>FMath::Abs(StickX));
    const int Left=Held(EKeys::A)||Held(EKeys::Left)||Held(EKeys::Gamepad_DPad_Left)||Held(EKeys::Gamepad_LeftShoulder)||StickX<-.65f;
    const int Right=Held(EKeys::D)||Held(EKeys::Right)||Held(EKeys::Gamepad_DPad_Right)||Held(EKeys::Gamepad_RightShoulder)||StickX>.65f;
    int MoveY=Down-Up,MoveX=MoveY?0:Right-Left;
    if(MenuRepeatX!=MoveX||MenuRepeatY!=MoveY) {
        MenuRepeatX=MoveX;MenuRepeatY=MoveY;
        RepeatTime=Total+.38f;
    } else if(Total<RepeatTime)MoveX=MoveY=0;
    else RepeatTime=Total+(IsList&&MoveY?.085f:.126f);
    MoveY+=int(Tap(EKeys::MouseScrollDown))-int(Tap(EKeys::MouseScrollUp));
    if(IsList)MoveY+=9*(int(Tap(EKeys::PageDown)||Tap(EKeys::Gamepad_RightTrigger))-int(Tap(EKeys::PageUp)||Tap(EKeys::Gamepad_LeftTrigger)));
    if(Tap(EKeys::RightMouseButton)){Back();return;}
    if(Screen==EScreen::Fleet && (Tap(EKeys::F)||Tap(EKeys::Gamepad_FaceButton_Left))){StarVehicle();return;}
    if(Screen==EScreen::Fleet || Screen==EScreen::Garage || Screen==EScreen::Setup) {
        const float Orbit=Held(EKeys::E)-Held(EKeys::Q)+PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
        ViewYaw=FMath::UnwindDegrees(ViewYaw+Orbit*Delta*100.f);
    }
    const bool Click=Tap(EKeys::LeftMouseButton);
    bool Select=Tap(EKeys::Enter)||Tap(EKeys::SpaceBar)||Tap(EKeys::Gamepad_FaceButton_Bottom);
    float X,Y;
    if(PC->GetMousePosition(X,Y)) {
        FVector2D P(X,Y);
        if(!P.Equals(Pointer,1.)||Click) {
            Pointer=P;Hover=-1;
            for(auto& B:Buttons) if(X>=B.A.X&&Y>=B.A.Y&&X<=B.B.X&&Y<=B.B.Y) {
                Hover=B.Index;
                if(Hover>=0 && Cursor!=Hover)BrowseMove(Hover-Cursor);
                break;
            }
            if(Click && Hover==-6){MoveY=-1;}
            if(Click && Hover==-7){MoveY=1;}
            if(Click && Hover==-8){MoveX=-1;}
            if(Click && Hover==-9){MoveX=1;}
            if(Click && Hover==-10){Back();return;}
            if(Click && Hover==-11)Select=true;
            if(Click && Hover==-5){StartSearch();return;}
            if(Click && Hover==-4){StarVehicle();return;}
            if(Click && (Hover==-2||Hover==-3)){MoveX=Hover==-2?-1:1;}
            if(Click && Hover>=0)Select=true;
        }
    }
    if(MoveY)BrowseMove(MoveY);
    if(MoveX||Select) {Tone(550,.09);Action(MoveX,Select);}
}
void FSession::UpdateInput(float Dt) {
    // Keep the last active device. A stationary desktop cursor must not
    // steal the editor crosshair after controller movement.
    auto Just=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    auto Active=[&](FKey Key){return FMath::Abs(PC->GetInputAnalogKeyState(Key))>.24f;};
    float DX=0,DY=0;PC->GetInputMouseDelta(DX,DY);
    if(Just(EKeys::LeftMouseButton)||Just(EKeys::MiddleMouseButton)||Just(EKeys::RightMouseButton)||Just(EKeys::MouseScrollUp)||
       Just(EKeys::MouseScrollDown)||Just(EKeys::Enter)||Just(EKeys::Escape)||Just(EKeys::W)||Just(EKeys::A)||Just(EKeys::D)||
       Just(EKeys::S)||Just(EKeys::LeftControl)||Just(EKeys::Up)||Just(EKeys::Down)||FMath::Abs(DX)+FMath::Abs(DY)>1.f)OnPad=false;
    else if(Just(EKeys::Gamepad_FaceButton_Bottom)||Just(EKeys::Gamepad_FaceButton_Top)||Just(EKeys::Gamepad_FaceButton_Left)||
       Just(EKeys::Gamepad_FaceButton_Right)||Just(EKeys::Gamepad_DPad_Left)||Just(EKeys::Gamepad_DPad_Right)||
       Just(EKeys::Gamepad_DPad_Up)||Just(EKeys::Gamepad_DPad_Down)||Just(EKeys::Gamepad_Special_Right)||
       Active(EKeys::Gamepad_LeftX)||Active(EKeys::Gamepad_LeftY)||Active(EKeys::Gamepad_RightX)||Active(EKeys::Gamepad_RightY)||
       Active(EKeys::Gamepad_RightTriggerAxis)||Active(EKeys::Gamepad_LeftTriggerAxis))OnPad=true;
    if(Screen!=EScreen::Drive){if(!Bench||Test==TEXT("controls")||Test==TEXT("draft")||Test==TEXT("mapkeys")||Test==TEXT("search")||Test==TEXT("roomkeys")) InputMenu();return;}
    auto Tap=[&](FKey Key){return PC->WasInputKeyJustPressed(Bound(Key));};
    auto Held=[&](FKey Key){return PC->IsInputKeyDown(Bound(Key));};
    auto Axis=[&](FKey Key){
        float A=PC->GetInputAnalogKeyState(Key);
        const float Zone=(Key==EKeys::Gamepad_RightTriggerAxis||Key==EKeys::Gamepad_LeftTriggerAxis)?.035f:DeadZone*.01f;
        return FMath::Sign(A)*FMath::Max(0.f,(FMath::Abs(A)-Zone)/(1-Zone));
    };
    if(Tap(EKeys::Escape)||Tap(EKeys::P)||Tap(EKeys::Gamepad_Special_Right)) {Menu(EScreen::Pause);return;}
    if(Custom&&!Online&&PC->WasInputKeyJustPressed(EKeys::F5)) {
        FreeDrive();Menu(EScreen::Creator,2);return;
    }
    if(!Race&&!Online&&!Me().Foot.Active&&((IslandTool&&IslandTool->Recording)||PC->WasInputKeyJustPressed(EKeys::F6))&&Chart().Drive(*this))return;
    if((TramLine>=0||Me().Foot.Active)&&TramInput(Dt))return;
    const bool ViewHeld=Held(EKeys::Gamepad_Special_Left);
    if(Tap(EKeys::Gamepad_Special_Left))PadCameraPending=true;
    if(ViewHeld&&(Held(EKeys::Gamepad_DPad_Up)||Held(EKeys::Gamepad_DPad_Left)||
        Held(EKeys::Gamepad_DPad_Right)||Held(EKeys::Gamepad_DPad_Down)))PadCameraPending=false;
    const bool SwitchCamera=PadCameraPending&&!ViewHeld;
    if(!ViewHeld)PadCameraPending=false;
    const bool WeaponControls=Combat && Armed();
    const bool PadShortcuts=!WeaponControls||ViewHeld;
    if(WeaponControls)Combat->Read(*this);
    const bool Wheel=WeaponControls&&Combat->WheelOpen();
    if(Tap(EKeys::Tab)||(PadShortcuts&&Tap(EKeys::Gamepad_DPad_Left))){Menu(Online&&!Hosting?EScreen::Network:EScreen::Events);return;}
    if(!Race) {
        if(!Wheel&&GalleryInput())return;
        if(Nav&&Nav->Nearby>=0&&(PC->WasInputKeyJustPressed(EKeys::Enter)||(!Me().Foot.Active&&Tap(EKeys::Gamepad_LeftThumbstick)))){StartEventSetup(Nav->Nearby);return;}
        if(Tap(EKeys::V)||(PadShortcuts&&Tap(EKeys::Gamepad_DPad_Right))){Menu(EScreen::Fleet,Selected);return;}
        if(Tap(EKeys::M)||(PadShortcuts&&Tap(EKeys::Gamepad_DPad_Up))){Menu(EScreen::Map);return;}
        if(Tap(EKeys::G)){Menu(EScreen::Garage);return;}
        if(Tap(EKeys::B)&&!Online){Menu(EScreen::Creator);return;}
        if(Tap(EKeys::RightBracket))Choose(Wrap(Selected+1,Fleet.Num()));
        if(Tap(EKeys::LeftBracket))Choose(Wrap(Selected-1,Fleet.Num()));
    }
    if(InStint()&&!Wheel) {
        if(Tap(EKeys::I)||(PadShortcuts&&Tap(EKeys::Gamepad_DPad_Up)))PitCall(false);
        if(Tap(EKeys::LeftBracket))PitCall(true,-1);
        if(Tap(EKeys::RightBracket)||(PadShortcuts&&Tap(EKeys::Gamepad_DPad_Right)))PitCall(true,1);
    }
    if(Tap(EKeys::F1)||(PadShortcuts&&Tap(EKeys::Gamepad_DPad_Down))) Opt.Telemetry=!Opt.Telemetry;
    if(Tap(EKeys::N)){Lamps=(Lamps+1)%3;Notify(Lamps==0?TEXT("Lights   /   Automatic"):Lamps==1?TEXT("Lights   /   On"):TEXT("Lights   /   Off"));}
    if((!Online||Hosting)&&!NightShift()){
        if(Tap(EKeys::F2)){Opt.Hour=Wrap(Opt.Hour+1,4);SetWeather(true,false);Notify(LightNames[Opt.Hour]);}
        if(Tap(EKeys::F3)){Opt.Weather=Wrap(Opt.Weather+1,3);SetWeather(false,true);Notify(WeatherNames[Opt.Weather]);}
        if(Tap(EKeys::F4)){Opt.Cycle=Wrap(Opt.Cycle+1,5);Notify(FString(TEXT("DAY LENGTH    /    "))+DayLengths[Opt.Cycle]);}
        if(Tap(EKeys::F5)&&!Race){Opt.Forecast=Wrap(Opt.Forecast+1,5);SetWeather(false,true);Notify(FString(TEXT("FORECAST    /    "))+Forecasts[Opt.Forecast]);}
    }
    if(Tap(EKeys::C)||SwitchCamera) {Opt.Camera=Wrap(Opt.Camera+1,5);Cut=true;}
    if(Tap(EKeys::R)||Tap(EKeys::Gamepad_FaceButton_Top)) {
        if(Me().Foot.Active){Me().Foot.Clear();Me().Art.Occupied(true);Me().Input={};Cut=true;Notify(TEXT("Returned to vehicle"));return;}
        Reset(false);
    }
    if(Race && (Tap(EKeys::T)||Tap(EKeys::Gamepad_LeftThumbstick)))Reset(true);
    if(!Race&&(!IslandTool||!IslandTool->Recording)&&Me().Foot.Read(*this,Dt))return;
    auto& Driven=Racers[ControlSeat()];
    auto& C=Driven.Input;
    C.Gas=FMath::Max(float(Held(EKeys::W)),Axis(EKeys::Gamepad_RightTriggerAxis));
    C.Brake=FMath::Max(float(Held(EKeys::S)),Axis(EKeys::Gamepad_LeftTriggerAxis));
    C.Pitch=FMath::Clamp(Held(EKeys::Down)-Held(EKeys::Up)-(InvertPitch?-1:1)*Axis(EKeys::Gamepad_LeftY),-1.f,1.f);
    const bool Scoped=WeaponControls&&Combat->Scoping();
    C.Lift=FMath::Clamp(float(Held(EKeys::E)-Held(EKeys::Q)+(!Scoped&&Held(EKeys::Gamepad_RightShoulder))-Held(EKeys::Gamepad_LeftShoulder)),-1.f,1.f);
    C.Roll=FMath::Clamp(float(Held(EKeys::Right)-Held(EKeys::Left))+((Me().V.Kind==EKind::Heli || Me().V.Kind==EKind::Hover || ((Me().V.Ability==TEXT("vtol")||Me().V.Ability==TEXT("gyrojet")||Me().V.Ability==TEXT("trident"))&&Me().S.Engaged))?0.f:C.Lift),-1.f,1.f);
    if(Wheel)C.Lift=C.Roll=0;
    C.Handbrake=Held(EKeys::SpaceBar)||Held(EKeys::Gamepad_FaceButton_Bottom);
    const bool ReverseCar=Driven.S.Gear<0&&!Driven.S.InWater&&
        (Driven.V.Kind==EKind::Car||Driven.V.Kind==EKind::Amphibian);
    const float SteerSign=ReverseCar?-1.f:1.f;
    C.SampleTurn((Held(EKeys::D)-Held(EKeys::A))*SteerSign,Axis(EKeys::Gamepad_LeftX)*SteerSign,Driven.V,Driven.S,Rules.Assist,Dt);
    C.Manual=ManualGearbox&&Driven.V.HasGearbox()&&!Driven.S.InWater;
    const int ShiftUp=Tap(EKeys::E)||Held(EKeys::E)||(!Scoped&&(Tap(EKeys::Gamepad_RightShoulder)||Held(EKeys::Gamepad_RightShoulder)));
    const int ShiftDown=Tap(EKeys::Q)||Held(EKeys::Q)||Tap(EKeys::Gamepad_LeftShoulder)||Held(EKeys::Gamepad_LeftShoulder);
    const bool ShiftAllowed=!Wheel&&Driven.S.Grounded;
    C.SampleShift(ShiftAllowed?ShiftUp-ShiftDown:0,Dt);
    if(C.Manual&&ShiftAllowed)C.Lift=C.Roll=0;
    C.Boost=Held(EKeys::LeftShift)||Held(EKeys::Gamepad_FaceButton_Left);
    C.Special=Held(EKeys::F)||Held(EKeys::Gamepad_FaceButton_Right);
    C.Gear=Held(EKeys::L)||Held(EKeys::Gamepad_RightThumbstick);
    LookBack=Held(EKeys::X)||Held(EKeys::MiddleMouseButton);
    DX+=Axis(EKeys::Gamepad_RightX)*Dt*960;
    // UE's viewport reports mouse up as positive and right stick up as negative.
    DY=-DY+Axis(EKeys::Gamepad_RightY)*Dt*620;
    if(Wheel) DX=DY=0;
    else if(Scoped){DX*=.32f;DY*=.32f;}
    if(FMath::Abs(DX)+FMath::Abs(DY)>.075f) {
        LookWait=1.05f;ViewYaw+=DX*.19;ViewPitch=FMath::Clamp(ViewPitch+DY*(LegacyLook?.16f:-.16f),-55.f,52.f);
    } else if(!Wheel && !(WeaponControls&&Combat->Aiming()) && (LookWait-=Dt)<0) {ViewYaw=FMath::UnwindDegrees(ViewYaw)*FMath::Exp(-6*Dt);ViewPitch*=FMath::Exp(-6*Dt);}
    if(Bench&&Test!=TEXT("controls")&&Test!=TEXT("shifting")&&Test!=TEXT("reversecheck")) {
        C=FControls();C.Gas=Test==TEXT("wreck")||Test==TEXT("idle")||Test==TEXT("fuse")||Test==TEXT("signals")||Test==TEXT("weigh")||Test==TEXT("arsenal")||Test==TEXT("wheel")?0:1;
        if(Test==TEXT("hitch")||Test==TEXT("winch")) {
            C.Gas=Total>1.38f&&Total<4.25f?.69f:0.f;C.Brake=Total>4.3f&&Me().S.Speed>.45f?1.f:0.f;
            C.Special=(Total>.76f&&Total<1.15f)||(Total>7.8f&&Total<8.1f);C.Turn=Total>2.1f&&Total<3.3f?.28f:0.f;
        }
        if(Test==TEXT("park")||Test==TEXT("trick"))C.Boost=Total<3;
        if(Test==TEXT("trick")&&Me().S.AirTime>.025f&&Me().S.JumpTime>0) {C.Handbrake=true;C.Roll=1;}
        if(Test==TEXT("pairgap"))C.Gas=0;
        if(Test==TEXT("pairpit")||Test==TEXT("pairpace")||Test==TEXT("pairlong")){
            if(!Race)C.Gas=0;
            else if(!Hosting&&!Me().Done&&!Me().Out&&Count<=0&&!Me().Stint.InLane())Pilot(Me(),0,Dt);
        }
        if(Test==TEXT("pairstyle")) {
            C.Gas=Race?1:0;
            if(Race&&Me().S.JumpTime>.6f) {C.Handbrake=true;if(Hosting)C.Roll=1;else C.Pitch=1;}
        }
        if(Test==TEXT("pairhunt")&&Race) {
            C.Special=Hosting||(Elapsed>7.5&&Elapsed<12);
            if(!Hosting&&Elapsed>9.f){C.Gas=0;C.Brake=Me().S.Speed>1.f?1.f:0.f;C.Handbrake=true;}
        }
        if(Test==TEXT("pairarena")) {C.Gas=Race?1:0;C.Turn=Race&&Elapsed<2.f?.9f:0.f;}
        if((Test==TEXT("pairdrift")||Test==TEXT("paircup")||Test==TEXT("pair")||Test==TEXT("pairhaul")||Test==TEXT("paircustom")||Test==TEXT("pairgrid")||Test==TEXT("pairarmed")||Test==TEXT("pairrelay")||Test==TEXT("pairhunt"))&&!Race)C.Gas=0;
        if(Test==TEXT("slalom"))C.Turn=FMath::Sin(Total*1.2f)*.32f;
        if(Test==TEXT("staging")&&Count>0)C.Gas=.64f;
        if(Test==TEXT("heli"))C.Lift=Total<5?1:0;
        if(Test==TEXT("padassist")&&PadRace()&&Route.Gates.IsValidIndex(Me().Next)) {
            const auto& Goal=NextGate(Me());
            if(Goal.Touchdown) {
                C.Gas=0;C.Handbrake=true;
                if((Me().S.Pos-Goal.P).Size2D()<3.&&Me().S.Vel.Size2D()<3.)C.Lift=-1;
            }
        }
        if((Test==TEXT("bank")||Test==TEXT("pairbank"))&&Race&&!Me().Done&&Route.Gates.IsValidIndex(Me().Next)) {
            C.Special=Total>3.8f&&Total<4.f;
            const float Target=NextGate(Me()).BankTarget;
            C.Roll=Target?FMath::Sign(Target):0;
        }
        if(Test==TEXT("smoke")){C.Special=Total>.3f&&Total<.7f;C.Roll=Total>1.4&&Total<2.7?.45f:0;C.Pitch=.15f;}
    }
}
}
