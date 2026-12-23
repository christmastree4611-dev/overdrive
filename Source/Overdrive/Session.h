#pragma once
#include "Course.h"
#include "Climate.h"
#include "Pit.h"
#include "Career.h"
#include "ClubLeague.h"
#include "Relay.h"
#include "Pursuit.h"
#include "Foot.h"
#include "Island.h"
#include "VehicleArt.h"
#include "DrivePilot.h"
#include "DriveTricks.h"
#include "DriftRun.h"
#include "InputCoreTypes.h"

class AODDriver;
class AODHUD;
class APlayerController;
class UDirectionalLightComponent;
class USkyLightComponent;
class USpotLightComponent;
class UPointLightComponent;
class UExponentialHeightFogComponent;
class UAudioComponent;
class USoundWaveProcedural;
class UCanvas;
class UMaterialInstanceDynamic;
class USceneCaptureComponent2D;

namespace OD {
#if !UE_BUILD_SHIPPING
void CheckSeries(struct FSession& G);
#endif
struct FConvoy;
struct FDirectory;
struct FIslandEditor;
struct FOpenRoom {
    FString Name,Address;
    int32 Players=1;
    float Last=0;
};
struct FNavigation;
struct FArena;
class FMotorAudio;
struct FCombat;
struct FTowWorld;
struct FTraffic;
struct FGeo;
struct FSceneFX;
struct FGallery;
struct FPearlMeet;
struct FRunVideo;
struct FRollingGrid;
struct FLapBook;
enum class EScreen : uint8 { Drive, Home, Events, Fleet, Setup, Settings, Garage, Creator, Map, Results, Pause, Help, Network, Replay, Bindings, Staging, Spectate, Championship, FinishCamera };
struct FGridSeat {
    int16 Vehicle=0;
    uint8 Side=0;
    uint8 Ready=0,Tyre=FStint::Auto;
};
struct FStaging {
    FGridSeat Seats[16];
    int32 Local=0,Course=-1,Runner=-1;
    bool Open=false,Assigned=false;
    void Init(int32 Index,int32 Vehicle) {
        Open=true;Assigned=false;Course=Index;
        for(int I=0;I<16;++I)Seats[I]={int16(Vehicle),uint8(I&1),!I};
    }
};
struct FTuning {
    int32 Paint=0, Kit=0, Livery=0, Rims=0, Motor=0, Tyres=0, Brakes=0, Gearbox=0, Drive=0, Spring=0, Aero=0, Weight=0, Diff=0;
    int32 Finish=0,Tint=0,Lights=0,Glow=0,Addons=0,Turbo=0;
    int32 Ride=0,Exhaust=0,Wing=0;
    int32 Fine[12]={};
    int32 Bumper=0,Outfit=0,RaceNo=0;
    FPilotLook Clothing()const;
    static bool Chassis(const FSpec& V);
    static FIntPoint Limits(int32 Field);
    static float Setting(int32 I,int32 Value);
    FSpec Apply(FSpec Base) const;
    void Dress(struct FRacer& R) const;
    FTuning Cosmetic()const;
    uint64 StyleCode() const;
    static FTuning FromStyle(uint64 Code);
    TArray<int32*> Fields();
};
struct FOptions {
    int32 Bots=5, Skill=1, Laps=0, Weather=0, Hour=0, Cycle=0, Forecast=0, Camera=0, Gravity=1, Boost=1, Assist=1, Traffic=1, Units=0, FOV=84, Volume=65;
    bool Damage=true, Collide=true, TC=true, ABS=true, Telemetry=false, Draft=true, Catchup=true, Weapons=false, Ghost=true;
};
struct FRacer {
    int32 NetSlot=-1,Team=0;
    bool Remote=false;
    FString Name;
    FSpec V;
    FState S;
    FControls Input,AppliedDrive;
    bool RemoteGuide=true,CameraBlocked=false;
    uint8 RemoteLamps=0;
    AActor* Actor=nullptr;
    FVehicleArt Art;
    FTuning Appearance;
    int32 Next=1,Lap=1,Place=0,LastJump=-1;
    float PrevLap=0,BestLap=0,LapStart=0,Time=0,Blocked=0,Distance=0,Slide=0,Award=0,Penalty=0,Impact=0;
    float Lane=0,Grace=0,Guide=0,LastGate=0,Fuse=0,Pitch=0;
    bool Done=false,Out=false;
    FPilotState AI;
    FTricks Tricks;
    FDriftRun Drift;
    FStint Stint;
    FJumpMeter Meter;
    float LandingAt=-100;
    FSpeedSector Sector;
    float SectorAt=-100;
    float PadClock=0,PadSink=0,PadSpeed=0;
    FFoot Foot;
};
struct FButton {
    FVector2D A,B;
    int32 Index=0;
};
struct FSession {
    TSharedPtr<FArena> Arena;
    FRelay Relay;
    FPursuit Hunt;
    int32 ShuffleSeed=0;
    int ControlSeat() const {return Relay.Active&&!Online?Relay.Driver(*this):0;}
    TSharedPtr<FNavigation> Nav;
    int32 ExpressLine() const {return Route.Gates.Num()&&Route.Gates[0].P.X>0?1:0;}
    bool CableRace() const {return Route.Mode==EMode::Metro&&Route.Tag==TEXT("gondola");}
    float ArrivalTime() const {return CableRace()?FGondola::Ride:ExpressLine()?86.f:96.f;}
    FVector TransitPosition(float T) const {return CableRace()?FGondola::Position(FGondola::Dwell+T,1):FTram::Position(T,ExpressLine());}
    int32 TramLine=-1,TramPlatform=-1,TramRoute=-1,TramDestination=-1;
    float TramTime=0,TramInfo=-1;
    bool TramRequest=false,TramInside=false;
    bool TramInput(float Dt);
    void TramStep(FFoot& Ped,float Dt);
    void TramCamera();
    void TramHUD(AODHUD& H,UCanvas* Canvas);
    TSharedPtr<FGallery> Gallery;
    TSharedPtr<FPearlMeet> Meet;
    bool ShowLoan=false;
    void MeetTick(float Dt);
    const FRacer* MeetModel() const;
    bool MeetView();
    bool MeetInput(int32 Space);
    int32 MeetSlot() const;
    int32 StoreStyle(int32 Car,FTuning Style);
    void MeetHUD(AODHUD& H,UCanvas* Canvas);
    void MeetContact(FVector& Point,FVector& Velocity,double Radius,double Height) const;
    void CheckMeet();
    void LeaveMeet();
    void GalleryTick(float Dt);
    bool GalleryView();
    void GalleryContact(FVector& Point,FVector& Velocity,double Radius,double Height) const;
    int GallerySlot() const;
    bool GalleryInput();
    void GalleryHUD(AODHUD& H,UCanvas* Canvas);
    void LeaveGallery();
    void MapRows();
    void MapAction(int32 ChangeBy,bool Accept);
    bool MapKeys();
    void StartEventSetup(int32 Choice);
    void NavTick();
    TSharedPtr<FCombat> Combat;
    TSharedPtr<FTowWorld> Tow;
    int32 CombatRule=0;
    bool PadCameraPending=false;
    bool Armed() const {return Race||TramLine<0;}
    int32 CrewPoints(int Side) const;
    float Score(const FRacer& R) const;
    float FreestyleEnd=0;
    void FreestyleTick();
    bool FieldRace() const {return Race&&(Route.Tag==TEXT("harvest")||Route.Tag==TEXT("skyseed"));}
    bool AirFieldJob() const {return Race&&Route.Tag==TEXT("skyseed");}
    bool BowlRace() const {return Race&&Route.Tag==TEXT("bowl");}
    void BowlStart(FRacer& R,int Slot);
    void BowlControl(FRacer& R,FControls& C,int Slot,bool Bot,float Dt);
    void RideLine(FRacer& R,FControls& C,int Slot);
    void CycleGate(FRacer& R,const FGate& G);
    void BowlCard(AODHUD& H,UCanvas* Canvas);
    bool WorkZone() const {return QuarryRace()||FieldRace();}
    int FieldTarget() const {return AirFieldJob()?158:60;}
    float WorkGold() const {return FieldRace()?(AirFieldJob()?24.f:78.f):OreGold();}
    bool FieldTask() const {return FieldRace()&&(Me().Next==1||Me().Next==Route.Gates.Num()-1);}
    void FieldStep(float Dt);
    void FieldReset(FRacer& R,bool Grid);
    void FieldHUD(AODHUD& H,UCanvas* Canvas);
    void FieldControls(FRacer& R);
    bool FieldLive=false,FieldAerial=false;
    float Unloaded=0,LastCut=-15,FieldFill=0;
    int FieldMark=0;
    bool QuarryRace() const {return Race&&Route.Tag==TEXT("quarry");}
    bool QuarryFull() const {return QuarryRace()&&Route.Vehicle==TEXT("inchworm");}
    int32 OreTarget() const {return QuarryRace()&&!QuarryFull()?3:FQuarry::Count;}
    float OreGold() const {return QuarryFull()?200.f:54.f;}
    int32 BestRock() const;
    void QuarryStep(float Dt);
    void QuarryHUD(AODHUD& H,UCanvas* Canvas);
    void QuarryReset(FState& S) const;
    bool LandingRace() const {return Race&&Route.Tag==TEXT("landing");}
    int32 JumpLane(const FRacer& R) const;
    void JumpStep(FRacer& R);
    bool PadRace() const {return Race&&Route.Tag==TEXT("pads");}
    void PadApproach(FRacer& R,FControls& C,bool Guide,bool Computer);
    bool PadArrived(FRacer& R,float Dt);
    void PadHUD(AODHUD& H,UCanvas* Canvas,const FRacer& R) const;
    bool SectorRace() const {return Race&&Route.Tag==TEXT("sector");}
    void SectorReset(FRacer& R);
    void SectorStep(FRacer& R,float Dt);
    void SectorHUD(AODHUD& H,UCanvas* Canvas,const FRacer& R) const;
    void JumpHUD(AODHUD& H,UCanvas* Canvas,const FRacer& R) const;
    void StyleHUD(AODHUD& HUD,UCanvas* Canvas);
    bool StyleRace()const{return Race&&PointsMode(Route.Mode);}
    bool DriftRace()const{return Race&&DriftMode(Route.Mode);}
    void DriftHUD(AODHUD& H,UCanvas* Canvas);
    int32 VehicleRule=0;
    bool Stock=false,LANCustom=false,AircraftGuide=true,SameStart=false,TurnGuide=true;
    int32 GateRule=0,RecoveryRule=0;
    float WrongWay=0;
    float GateRadius(const FGate& G) const {return G.Touchdown?G.Radius:G.Radius*(GateRule==1?1.32f:GateRule==2?.77f:1.f);}
    float RecoveryCost() const {return RecoveryRule==1?0.f:RecoveryRule==2?5.f:1.5f;}
    FString ResultKey() const;
    TSharedPtr<FRunVideo> Tape;
    TSharedPtr<FRollingGrid> Parade;
    TSharedPtr<FLapBook> Splits;
    int StartChoice=0,StartMode=0;
    int GridChoice=0;
    bool Qualifying=false;
    TArray<int32> RaceSlots,GridCars;
    bool GridOptions(const FCourse& Course)const;
    bool CanQualify(const FCourse& Course)const;
    void PrepareGrid(int CountCars);
    void SetRaceOrder();
    void JoinGrid();
    int GridSlot(int I)const;
    void OrderHUD(AODHUD& H,UCanvas* Canvas,float X,float Y);
    bool StartOptions(const FCourse& C) const;
    bool Rolling() const {return Race&&StartMode>0;}
    bool HotLap() const {return Race&&StartMode==2;}
    void PrepareRoll();
    void RunIn(float Seconds);
    void GetTiming();
    void LapPass(FRacer& R,int Gate,float Stamp);
    void LoseLap(FRacer& R);
    void LapTick();
    void SaveLap();
    void LapHUD(AODHUD& H,UCanvas* Canvas);
    void LapResults(AODHUD& H,UCanvas* Canvas,float X,float Y);
    void CutGhost(float From,float To,int Lap);
    FString TimingKey()const;
    int32 Watch=0,OldCamera=0;
    float FilmHead=0,FilmLength=0,FilmSpeed=1,GhostDelta=0,GhostTime=0;
    bool FilmPause=false,FromGallery=false,HasGhost=false,CleanReplay=false,PlaybackControls=false;
    int32 FilmView=0;
    float FilmAzimuth=0,FilmPitch=.34f,FilmZoom=1;
    void DirectReplay(FVector Focus,double Size,bool OnDeck);
    FString ReplayLens()const;
    void FilmMarker(int32 Direction);
    void RecordStart();
    void RecordStep(bool Freeze=false);
    void RecordEnd();
    void ClearFilm();
    void Review(bool Saved=false);
    void ReviewTick(float Dt);
    void ReviewEnd();
    void GhostTick(float Dt);
    TSharedPtr<FSceneFX> FX;
    void Effects(float Dt);
    float ShiftAt=-10.f;
    void ShiftEffects(FRacer& R,int32 Previous);
    void BurstAt(FVector P,FVector Direction,FColor C,int Quantity,float Power);
    UMaterialInstanceDynamic* SkyMaterial=nullptr;
    TSharedPtr<FTraffic> CityTraffic;
    bool EventTraffic=false;
    void Traffic(float Dt);
    void VisitTraffic(TFunctionRef<void(const FRacer&)> Visit) const;
    void TrafficContact(float Dt);
    TSharedPtr<FConvoy> Link;
    FStaging Lobby;
    FFoot SuitPreview;
    FClubLeague League;
    double TestNextCup=0;
    void LeagueChanged();
    bool Allowed(const FSpec& V,const FCourse& C) const;
    int32 SharedEvent=INDEX_NONE;
    int32 CacheSessionRoute(const FCourse& C);
    void ShareRoute(const FString& Source);
    void StageRace();
    void StageRows();
    void StageAction(int Index,bool Accept);
    void StageClose(bool Launch);
    void SpectateTick();
    bool FinalTiming() const {return Race&&!Qualifying&&!Finished&&!Arena&&!Hunt.Active&&!Relay.Active&&!StyleRace()&&Racers.Num()>1&&Me().Done&&!Me().Out&&Me().Penalty>0;}
    void ClassifyTime();
    int32 ViewSeat()const {if((StyleRace()||FinalTiming())&&Me().Done&&Screen==EScreen::Drive&&Racers.IsValidIndex(Watch))return Watch;if(Relay.Active&&Screen!=EScreen::Replay&&Screen!=EScreen::Spectate)return Relay.Driver(*this);return (Screen==EScreen::Replay||Screen==EScreen::Spectate||(Arena&&Race&&Me().Out))&&Racers.IsValidIndex(Watch)?Watch:0;}
    bool Online=false, Hosting=false, Typing=false;
    int32 Pin=1000, NetworkField=0;
    FString ConnectTo=TEXT("127.0.0.1"), JoinCode, NetworkNote;
    TSharedPtr<FDirectory> RoomSearch;
    TArray<FOpenRoom> LocalRooms;
    FString DriverAlias,FieldValue;
    int32 RoomIndex=0;
    bool Announce=false,ReplaceField=false;
    void ListenForRooms();
    void RoomTick();
    void SelectRoom();
    FString SeatName(int32 Seat) const;
    int32 Latency(int32 Seat) const;
    void LabelRacers();
    void NetStart(bool Serve,const FString& Invite=FString());
    static FString CleanCode(const FString& Source);
    void StartRoom(const FString& Code=FString());
    FString RoomCode,RoomStatus;
    bool RoomPending=false;
#if !UE_BUILD_SHIPPING
    FString TestCodePath;
#endif
    void CopyInvite();
    bool ViaRelay() const;
    bool ResultsFrozen=false;
    void LostRoom(const FString& MessageText);
    void NetStop();
    FOptions PersonalOptions() const;
    int32 PersonalVehicle() const;
    void NetTick(float Dt);
    void NetMenu();
    void NetGrid();
    int32 NetSize() const;
    bool TunedRace()const {return Online?LANCustom:!Stock;}
    FTuning NetSetup(const FRacer& R,int32 Car)const;
    void NetReset();
    void NetRequestWarp();
    AODDriver* Driver=nullptr;
    APlayerController* PC=nullptr;
    AActor* Scene=nullptr;
    FIsland Island;
    FTrack Park,Track;
    TArray<FSpec> Fleet;
    TMap<FString,FTuning> Tunes, SavedTunes;
    TSet<FString> Favorites;
    TMap<FString,int32> TuneIndex;
    FString SaveRoot() const;
    void SelectTune(int32 Slot,bool Copy);
    bool FineTune=false;
    void GarageRows();
    void ChassisRows();
    void ChassisAction(int32 I,int32 By,bool Confirm);
    void ChassisHUD(AODHUD& H,UCanvas* Canvas,float Top,float X);
    void CloseChassis();
    void GarageAction(int32 Index,int32 Change,bool Confirm);
    void CheckStorage();
    FRacer Exhibit;
    int32 ExhibitIndex=-1,SetupVehicle=0,BrowseReturn=0;
    int32 MenuRepeatX=0,MenuRepeatY=0;
    float RepeatTime=0;
    EScreen BrowserOrigin=EScreen::Drive;
    FString FilterLabel() const;
    FString SearchText,SearchPrior;
    bool FocusSearch=false,ReplaceSearch=false;
    bool SearchInput();
    void StartSearch();
    void EndSearch(bool Clear);
    bool SearchCourse(const FCourse& Course)const;
    bool SearchVehicle(const FSpec& Vehicle)const;
    bool FilterVehicle(const FSpec& Vehicle) const;
    void PreviewVehicle();
    void ClosePreview();
    void CycleCategory(int Direction);
    void StarVehicle();
    void BrowseMove(int ChangeBy);
    bool Exhibiting()const {return ExhibitIndex>=0 && (Screen==EScreen::Setup || Screen==EScreen::Fleet);}
    TMap<FString,float> Records;
    FDriverBook Career;
    FOptions Opt;
    FRules Rules;
    FClimate Climate;
    int StartingSet=FStint::Auto,TyreUse=1;
    bool InStint() const {return Race&&Route.HasPits();}
    int StopsNeeded() const {return (HotLap()||Qualifying)?0:Route.RequiredStops(TotalLaps);}
    uint8 SelectSet(const FRacer& Driver,int LapsLeft,bool Start=false) const;
    void PitInitialize(FRacer& Driver,int Index);
    void PitCall(bool Change,int Direction=1);
    void PitDrive(FRacer& Driver,FControls& Drive,bool Bot,float Dt);
    void PitGuide(FRacer& Driver,float Dt);
    void PitCrew();
    FDaylight Daylight;
    double LitAt=-10;
    float LitRain=-10,SunCache=-1,CloudCache=-1,LastCapture=-30;
    int ClimateLog=-1;
    bool FlashingSky=false;
    FCatalog Library;
    FCourse Route;
    FBlueprintTrack Draft;
    TArray<FBlueprintTrack> Undo,Redo;
    FTrack PreviewRoad;
    FCourse Study;
    TArray<FPiece> Clipboard;
    FString Warning;
    int32 PathPoint=1;
    bool PathDrag=false,PathHeight=false;
    FVector PathGrab=FVector::ZeroVector;
    FBezierRoad PathGhost;
    FTransform PathOrigin=FTransform::Identity;
    void CurveRows();
    void CurveAction(int Row,int Direction,bool Confirm);
    bool CurvePointer();
    void CurveHUD(AODHUD& H,UCanvas* Canvas);
    void OpenCurve();
    void CloseCircuit();
    bool PathOriginAt(int Part,FTransform& Start);
    int32 ObjectIndex=0;
    bool DragObject=false,DragCopy=false;
    int32 PickSection=-1;
    FTrackProp DragData;
    FTransform DragPose=FTransform::Identity;
    bool WorkshopPointer();
    bool WorkshopPick(FVector Origin,FVector Direction,bool Moving);
    void WorkshopDrop();
    void PlacementHUD(AODHUD& H,UCanvas* Canvas);
    TOptional<FTrackProp> ObjectBuffer;
    int32 SelectAnchor=-1,SaveSlot=0,Snap=0,WorkshopPage=0,GenSize=6,GenLevel=2,GenShifts=3,GenWidth=22,GenAltitude=1,GenJumps=1,GenTurns=1,GenStunts=2,GenTheme=0;
    float PreviewAngle=.9f,PreviewHeight=.49f,PreviewZoom=1;
    FVector PreviewPivot=FVector::ZeroVector;
    double PreviewRadius=60;
    TWeakObjectPtr<UProceduralMeshComponent> Highlight;
    void ObjectRows();
    void ObjectAction(int Row,int Direction,bool Confirm);
    void OpenObjects();
    void FrameObject(FGeo& Trim);
    TSharedPtr<FIslandEditor> IslandTool;
    FIslandEditor& Chart();
    void WorkshopRows();
    void WorkshopAction(int Row,int Direction,bool Confirm);
    bool WorkshopKeys();
    void WorkshopPreview(bool Rebuild=true);
    void WorkshopExit();
    void WorkshopCamera();
    void SectionRun();
    bool Practice()const {return Custom&&Race&&Route.Tag==TEXT("practice");}
    bool Survey=false;
    FVector SurveyEye=FVector::ZeroVector;
    FRotator SurveyAngles=FRotator::ZeroRotator;
    float SurveySpeed=56;
    void EnterSurvey();
    bool SurveyKeys();
    void SurveyHUD(AODHUD& H,UCanvas* Canvas);
    void FocusRoad();
    FString GenVehicle=TEXT("apex");
    FString TrackName;
    bool NamingTrack=false,NamingCopy=false,ReplaceTrackName=false;
    int32 NameSlot=0;
    void StartNaming(bool AsCopy);
    void HandleName();
    void FinishNaming();
    bool SaveLayout();
    FString SlotTitle()const;
    bool GenCircuit=false,GenClassOnly=false;
    int32 GenDecor=2,GenHazards=0,GenSurface=0,GenRails=0,GenNeon=0;
    FCourse Generated;
    FBlueprintTrack NewCourse()const;
    TArray<FRacer> Racers;
    EScreen Screen=EScreen::Home, BackScreen=EScreen::Drive;
    int32 DurationChoice=0,Departure=0;
    void PreviewDeparture();
    FString DepartureName()const;
    int32 Cursor=0, MenuSize=0, Selected=0, Event=0, Group=0, Filter=0, Edit=0, Seed=42;
    TArray<int32> Choices;
    TArray<FButton> Buttons;
    TArray<FString> Rows, Values;
    int32 GarageVehicle=0, PartCursor=0, PartField=0;
    bool Picking=false, InEditor=false;
    FString WorkshopFile() const;
    bool ExternalCourse(const FString& Source,FCourse& Out,FBlueprintTrack* Editable=nullptr)const;
    void LoadImports(bool Report=false);
    void OpenImported(int32 Index,bool Challenger=false);
    bool CopyPlan(int32 Index,bool Challenger,FBlueprintTrack& Copy) const;
    FString ReplaceTarget;
    float ReplaceUntil=-1;
    int32 BuiltInEvents=0;
    void Refresh();
    FVector2D Pointer=FVector2D::ZeroVector;
    int32 Hover=-1;
    bool Race=false,Finished=false,NewBest=false,Custom=false,Preview=false,OnPad=false,LookBack=false;
    float Count=0,Elapsed=0,Total=0,SimTime=0,Buffer=0,Delta=0,Toast=0,Flash=0,Shake=0,Split=0,PB=0,Go=0,LastTurn=0,ViewYaw=0,ViewPitch=0,LookWait=0,FrameMs=0;
    int32 TotalLaps=1;
    double Stopwatch=0;
    bool FinishCamera=true;
    float FlagSeconds=0,FlagRemainder=0,FlagRate=0,FlagSide=1;
    FVector FlagPosition=FVector::ZeroVector,FlagForward=FVector::ForwardVector;
    bool BeginFinishCamera();
    void FinishTick(float Dt);
    void FlagCamera();
    void FinishHUD(AODHUD& H,UCanvas* Canvas);
    void Coast(FRacer& Racer,float Dt);
    FString Message;
    FVector CamPos=FVector::ZeroVector;
    FQuat CamRot=FQuat::Identity,CamFollow=FQuat::Identity;
    float CamFov=80, Immersion=0, FogDepth=-1,TrailerView=0;
    void WaterView();
    bool Cut=true;
    UDirectionalLightComponent* Sun=nullptr;
    USkyLightComponent* Ambient=nullptr;
    USpotLightComponent* Beam[2]={nullptr,nullptr};
    UPointLightComponent* StudioFill[3]={nullptr,nullptr,nullptr};
    UPointLightComponent* BrakeLamp=nullptr;
    UPointLightComponent* Neon=nullptr;
    int32 Lamps=0;
    void VehicleLighting();
    void Rearview(float Dt);
    TWeakObjectPtr<USceneCaptureComponent2D> MirrorCapture;
    TWeakObjectPtr<UMaterialInstanceDynamic> MirrorMaterial;
    float MirrorTimer=-1;
    int32 MirrorRate=2,Vibration=1;
    uint64 MotorHeavy=0,MotorFine=0;
    float PadRumble=0,PadBuzz=0,PadUpdate=0,LastFall=0;
    void ControllerFeedback();
    UExponentialHeightFogComponent* Fog=nullptr;
    UProceduralMeshComponent* Dome=nullptr;
    TArray<UProceduralMeshComponent*> Gates;
    int32 LastGate=-1;
    UAudioComponent* Audio=nullptr;
    USoundWaveProcedural* Sound=nullptr;
    TSharedPtr<FMotorAudio> EngineSound;
    float Beep=0,PitchTone=0;
    int32 EngineMix=90,WorldMix=86;
    bool MixDone=false,ManualGearbox=false;
    FString Test,Shot;
    TArray<float> BenchFrames;
    int32 TestEvent=-1, TestFrame=0, TestPeers=1, TestBots=1;
    float TestTime=0;
    bool Bench=false, Headless=false;
    void Start(AODDriver* Owner);
    void Stop();
    void Tick(float Dt);
    void UpdateInput(float Dt);
    void InputMenu();
    TMap<FKey,FKey> KeyBindings;
    FKey Capturing;
    bool PadPage=false,InvertPitch=false,LegacyLook=false;
    int32 DeadZone=12;
    FKey Bound(FKey Key) const;
    void BindingRows();
    void ChangeBinding(int32 Row);
    void ListenBinding();
    void Menu(EScreen Page,int32 Row=0);
    void Action(int32 Change,bool Accept);
    void Back();
    void Choose(int32 Index);
    bool TransformHere(int32 Index);
    void BeginRace(int32 Index);
    void FreeDrive(bool Reset=true);
    void LoadRoute(FCourse Course,bool Workshop=false);
    void Reset(bool Start);
    void WrapUp();
    void Respawn(FRacer& R,bool Grid=false);
    void Warp(FVector P,FQuat Q);
    void Vehicle(FRacer& R,int32 Id,bool Preserve=false);
    void Change(FRacer& R,const FString& To);
    void Launch(FRacer& R,const FGate& Gate);
    void ClearRacers();
    void SimStep(float Dt);
    void Pilot(FRacer& R,int32 Index,float Dt);
    void Progress(FRacer& R,const FVector& Before,float Dt);
    void Contacts(float Dt);
    void UpdateGates();
    void Animate(float Dt);
    void Camera(float Dt);
    void SoundTick(float Dt);
    void LightScene();
    void SetWeather(bool TimeOfDay=true,bool Weather=true);
    void PaintSky();
    bool NightShift() const {return Race&&Route.Tag==TEXT("nightshift");}
    int SkyCycle() const {return NightShift()?2:Opt.Cycle;}
    int Forecast() const {return NightShift()?4:Opt.Forecast;}
    void Tone(float Hz,float Length=.135f);
    void Notify(const FString& What,float Seconds=2.2f);
    void ReadProfile();
    void WriteProfile();
    void Draw(AODHUD& H,UCanvas* Canvas);
    void TestTick(float Dt);
    AActor* Anchor();
    FGround Probe(const FVector& P,const FVector& Down,float Reach) const;
    int32 Id(const FString& Name) const;
    int32 Rank() const;
    // Race HUD. Confirm brief lead changes before publishing an overtake.
    int32 FeedLeader=-1,FeedCandidate=-1;
    float FeedSince=0,FeedUntil=0;
    FRacer& Me() { return Racers[0]; }
    const FRacer& Me() const { return Racers[0]; }
    const FCourse& CourseFor(const FRacer& R) const {
        if(Route.Opposite&&R.Team)return *Route.Opposite;
        return Route.Rival&&R.V.Id==Route.Rival->Vehicle?*Route.Rival:Route;
    }
    void ShowdownHUD(AODHUD& H,UCanvas* Canvas);
    bool GapRace()const {return Race&&Route.Mode==EMode::Breakaway;}
    bool GapWon()const;
    bool FuseRace()const {return Race&&Route.Mode==EMode::Survival;}
    bool FuseStep(FRacer& R,float Dt);
    void FuseHUD(AODHUD& H,UCanvas* Canvas);
    void FusePop(FRacer& R);
    void FuseTone(float Prior,float Now);
    void GapStep(float Dt);
    void GapHUD(AODHUD& H,UCanvas* Canvas);
    void DraftStep(float Dt);
    const FGate& NextGate(const FRacer& R) const {const auto& Line=CourseFor(R).Gates;return Line[FMath::Clamp(R.Next,0,Line.Num()-1)];}
    FVector PlayerPosition() const {return Me().Foot.Active?Me().Foot.Pos:Me().S.Pos;}
    bool Live() const {return Screen==EScreen::Drive||Screen==EScreen::Results||Screen==EScreen::FinishCamera;}
};
}
