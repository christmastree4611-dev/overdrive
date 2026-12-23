#include "Session.h"
#include "GridStart.h"
#include "DriveTow.h"
#include "IslandEditor.h"
#include "FreestyleLine.h"
#include "Arena.h"
#include "Combat.h"
#include "Navigation.h"
#include "OverdriveGame.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "Components/AudioComponent.h"
#include "HighResScreenshot.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Misc/ConfigCacheIni.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "InputCoreTypes.h"

namespace OD {
static const FVector Home(-121,-396,4.07);
static const FVector Pier(-530,-1420,.5);
static const FVector Airstrip(-2310,0,4.2);
int32 FSession::Id(const FString& Name) const {
    int32 I=Fleet.IndexOfByPredicate([&](auto& V){return V.Id.Equals(Name,ESearchCase::IgnoreCase);});
    return I==INDEX_NONE?0:I;
}
void FSession::Notify(const FString& What,float Seconds) {Message=What;Toast=Seconds;}
void FSession::Start(AODDriver* Owner) {
    Driver=Owner;
    PC=Owner->GetWorld()->GetFirstPlayerController();
    const TCHAR* Cmd=FCommandLine::Get();
    Headless=FParse::Param(Cmd,TEXT("nullrhi"));
    FParse::Value(Cmd,TEXT("ODTest="),Test);
    FParse::Value(Cmd,TEXT("ODEvent="),TestEvent);
    FParse::Value(Cmd,TEXT("ODShot="),Shot);
    FParse::Value(Cmd,TEXT("ODDuration="),TestTime);
    Bench=!Test.IsEmpty()||!Shot.IsEmpty();
    if(TestTime<=0) TestTime=9;
    LoadFleet(Fleet);
    if(!Bench)ReadProfile();
    Opt.Damage=true;
    Combat=MakeShared<FCombat>();
    if(Test==TEXT("arsenal") || Test==TEXT("wheel") || Test==TEXT("footarmed")) {Opt.Weapons=true;CombatRule=1;}
    FParse::Value(Cmd,TEXT("ODTime="),Opt.Hour);Opt.Hour=FMath::Clamp(Opt.Hour,0,3);
    FParse::Value(Cmd,TEXT("ODCycle="),Opt.Cycle);Opt.Cycle=FMath::Clamp(Opt.Cycle,0,4);
    FParse::Value(Cmd,TEXT("ODForecast="),Opt.Forecast);Opt.Forecast=FMath::Clamp(Opt.Forecast,0,4);
    FParse::Value(Cmd,TEXT("ODWeather="),Opt.Weather);Opt.Weather=FMath::Clamp(Opt.Weather,0,2);
    if(Bench){FParse::Value(Cmd,TEXT("ODGates="),GateRule);GateRule=FMath::Clamp(GateRule,0,2);FParse::Value(Cmd,TEXT("ODCamera="),Opt.Camera);Opt.Camera=FMath::Clamp(Opt.Camera,0,4);}
    Scene=Headless?nullptr:Anchor();
    Island.Build(Scene);
    Tow=MakeShared<FTowWorld>();Tow->Build(*this);
    FBlueprintTrack Playground;
    Playground.Start=FVector(1100,-320,4.16);
    Playground.Parts={{TEXT("Straight"),120},{TEXT("Boost"),59},{TEXT("Loop"),297},{TEXT("Straight"),125},{TEXT("Tube"),140},{TEXT("Boost"),60},{TEXT("Jump"),184},{TEXT("Straight"),193}};
    Park.Build(Scene,Playground.Build().Tiles);
    Library.Load(Island);
    BuiltInEvents=Library.Events.Num();
    Career.Build(*this);
    if(!Bench)Career.Load(*this);
    if(!Bench||Test==TEXT("imports")||FParse::Param(Cmd,TEXT("ODImports")))LoadImports();
    Nav=MakeShared<FNavigation>();
    Nav->Build(*this);
    Draft=Playground;Draft.Start=FVector(-1400,-110,285);Draft.Title=TEXT("Loop workshop");Edit=2;
    if(!Headless)LightScene();else SetWeather();
    FRacer& R=Racers.AddDefaulted_GetRef();
    R.Name=TEXT("YOU");R.Actor=Driver;
    FString Force;
    if(FParse::Value(Cmd,TEXT("ODVehicle="),Force)) Selected=Id(Force);
    FParse::Value(Cmd,TEXT("ODBots="),Opt.Bots);
    Opt.Bots=FMath::Clamp(Opt.Bots,0,15);
    if(Bench){FParse::Value(Cmd,TEXT("ODPosition="),GridChoice);GridChoice=FMath::Clamp(GridChoice,0,3);FParse::Value(Cmd,TEXT("ODStart="),StartChoice);StartChoice=FMath::Clamp(StartChoice,0,2);FParse::Value(Cmd,TEXT("ODLaps="),Opt.Laps);Opt.Laps=FMath::Clamp(Opt.Laps,0,30);FParse::Value(Cmd,TEXT("ODSet="),StartingSet);StartingSet=FMath::Clamp(StartingSet,0,4);FParse::Value(Cmd,TEXT("ODWear="),TyreUse);TyreUse=FMath::Clamp(TyreUse,1,2);}
    FreeDrive();
#if !UE_BUILD_SHIPPING
    int TargetMinutes=0;
    if(FParse::Value(Cmd,TEXT("ODMinutes="),TargetMinutes))DurationChoice=FMath::Clamp(TargetMinutes/5-1,1,8);
    if(FParse::Param(Cmd,TEXT("ODTelemetry")))Opt.Telemetry=true;
    if(Headless && Test==TEXT("series")) { CheckSeries(*this);return; }
    if(Headless && Test==TEXT("gridcheck")) { CheckGrid(*this,Cmd,Force); return; }
#endif
    if(TestEvent>=0&&Library.Events.IsValidIndex(TestEvent)) {
        Selected=Force.IsEmpty()?Id(Library.Events[TestEvent].Vehicle):Id(Force);
        BeginRace(TestEvent);
#if !UE_BUILD_SHIPPING
        if(FParse::Param(Cmd,TEXT("ODCorner"))) {
            Opt.Damage=true;
            Me().S.Impact(Me().V,FVector(Me().V.Wheelbase*.5,-Me().V.Width*.42,.25),.071f);
        }
        if(Test==TEXT("towair")&&Racers.Num()==2){
            auto& Back=Me();auto& Front=Racers[1];
            Back.S.Pos=Front.S.Pos-Front.S.Rot.GetForwardVector()*12.;
            Back.S.Rot=Front.S.Rot;
            Opt.Draft=!FParse::Param(Cmd,TEXT("ODNoSlipstream"));
        }
#endif
    } else if(!Bench || Test==TEXT("home") || Test==TEXT("controls")) Menu(EScreen::Home);
    if(Test==TEXT("longsetup"))StartEventSetup(TestEvent<0?324:TestEvent);
    if(Test==TEXT("home")){FParse::Value(Cmd,TEXT("ODSite="),Departure);Departure=FMath::Clamp(Departure,0,6);PreviewDeparture();Refresh();}
#if !UE_BUILD_SHIPPING
    if(Test==TEXT("wreck")||Test==TEXT("crashtest")) {
        auto& DriverCar=Me();
        if(Test==TEXT("wreck")&&Opt.Damage) {
            bool Rear=FParse::Param(Cmd,TEXT("ODRear"));
            auto P=FVector((Rear?-.47:.47)*DriverCar.V.Length,(Rear?-.36:.36)*DriverCar.V.Width,.48);
            DriverCar.S.Impact(DriverCar.V,P,.41f);
            DriverCar.Art.Impact(P,.41f);
        } else if(Test==TEXT("crashtest")) {
            auto& Wall=Track.Obstacles.AddDefaulted_GetRef();
            Wall.Kind=ETrap::Block;Wall.Half=FVector(1,6,2);Wall.Width=6;
            Wall.P=Wall.Origin=DriverCar.S.Pos+FVector(30,0,1);
            Wall.Q=Wall.Base=FRotator(0,24,0).Quaternion();
            DriverCar.S.Vel=FVector(54,0,0);DriverCar.S.Speed=54;
        }
    }
#endif
    if(Test==TEXT("baylist")){FParse::Value(Cmd,TEXT("ODSite="),Departure);Departure=FMath::Clamp(Departure,0,6);Menu(EScreen::Home,1);Action(0,true);}
    if(Test==TEXT("stuntlist")){Group=12;Menu(EScreen::Events);}
    if(Test==TEXT("baydrive")){FParse::Value(Cmd,TEXT("ODSite="),Departure);Departure=FMath::Clamp(Departure,0,6);Menu(EScreen::Home);Action(0,true);}
    if(Test==TEXT("tuning"))Menu(EScreen::Settings,10);
    if(Test==TEXT("longlist")){Group=9;Menu(EScreen::Events);}
    if(Test==TEXT("events")||Test==TEXT("search")) Menu(EScreen::Events);
#if !UE_BUILD_SHIPPING
    if(Test==TEXT("remix")) {
        int Valid=0,Failed=0,Fixed=0;
        for(int I=0;I<BuiltInEvents;++I)for(int J=0;J<=(Library.Events[I].Rival?1:0);++J) {
            const auto& C=J?*Library.Events[I].Rival:Library.Events[I];
            if(IsArena(C.Mode)||C.Returns||!C.StageStarts.IsEmpty()){++Fixed;continue;}
            FBlueprintTrack Copy;FCourse Read;
            if(!CopyPlan(I,J!=0,Copy)||!ExternalCourse(Copy.ToJson(),Read)||Read.Gates.Num()!=C.Gates.Num()||
               FMath::Abs(Read.Length-C.Length)>FMath::Max(1.f,C.Length*.002f)||C.Vehicle!=Read.Vehicle) {
                ++Failed;
                UE_LOG(LogTemp,Display,TEXT("OD_REMIX failed=%d rival=%d gates=%d/%d length=%.0f/%.0f vehicle=%s/%s"),I,J,Read.Gates.Num(),C.Gates.Num(),Read.Length,C.Length,*Read.Vehicle,*C.Vehicle);
            }else ++Valid;
        }
        OpenImported(130);
        UE_LOG(LogTemp,Display,TEXT("OD_REMIX layouts=%d failures=%d arenas=%d slot=%d title=%s"),Valid,Failed,Fixed,SaveSlot,*Draft.Title);
    }
#endif
    if(Test==TEXT("network")||Test==TEXT("roomkeys")){DriverAlias=TEXT("Stratos");Menu(EScreen::Network,0);}
    if(Test==TEXT("joincode")){Menu(EScreen::Network,1);Typing=true;NetworkField=1;FieldValue=TEXT("M45K");Refresh();}
    if(Test==TEXT("openroom"))StartRoom();
    if(Test==TEXT("badroom"))StartRoom(TEXT("AABB-CCDD"));
    if(Test==TEXT("championship")) Menu(EScreen::Championship,0);
    if(Test==TEXT("map")) {
#if !UE_BUILD_SHIPPING
        if(FParse::Param(Cmd,TEXT("ODPinSamples"))) {
            const FVector2D Points[]={{1175,0},{-1630,-1840},{-4680,1252},{-157,1305},{4145,-4010},{3220,3860},{732,-293},{6820,980}};
            for(const auto& XY:Points) {
                const bool Placed=Nav->Plot(*this,XY,true);
                UE_LOG(LogTemp,Display,TEXT("OD_PIN requested=%s placed=%d vehicle=%s point=%s"),*XY.ToString(),int(Placed),*Me().V.Id,*Me().S.Pos.ToCompactString());
            }
            Nav->Plot(*this,FVector2D(-320,-600),true);
        }
#endif
        FString Spot;
        int View=6;
        if(FParse::Value(Cmd,TEXT("ODSpot="),Spot)){
            const int Found=Nav->Landmarks.IndexOfByPredicate([&](const FMapSpot& P){return P.Name.Contains(Spot);});
            if(Found>=0)View=Found;
        }
        FParse::Value(Cmd,TEXT("ODZoom="),Nav->Zoom);
        Menu(EScreen::Map,View);Nav->Select(*this,Nav->Spots[Cursor]);
    }
    if(Test==TEXT("fleet")) Menu(EScreen::Fleet,Selected);
    if(Test==TEXT("storage"))CheckStorage();
#if !UE_BUILD_SHIPPING
    if((Test==TEXT("film")||Test==TEXT("ghost"))&&FParse::Param(Cmd,TEXT("ODDraft"))) {
        Draft.Title=TEXT("Comet Playground");
        Draft.Parts[0].Objects.AddDefaulted();
        Draft.Parts[5].Change=TEXT("flux");
        if(Test==TEXT("film")){auto& Style=Tunes.FindOrAdd(Draft.Vehicle);Style.Paint=5;Style.Livery=3;Style.Kit=2;Style.Rims=1;Style.Ride=2;Style.Wing=4;Style.Tyres=3;Style.Exhaust=2;Style.Brakes=4;Style.Bumper=3;Style.Outfit=10;}
        LoadRoute(Draft.Build(),true);
    }
    if(Test==TEXT("playback"))Review(true);
#endif
    if(Test==TEXT("creator")) {Edit=2;Menu(EScreen::Creator,3);}
#if !UE_BUILD_SHIPPING
    if(Test==TEXT("plot")||Test==TEXT("pickcar")||Test==TEXT("worldtest")||Test==TEXT("mapkeys"))Chart().Inspect(*this);
    if(Test==TEXT("capture")) {Warp({1075,0,4.1},FQuat::Identity);Chart().StartDrive(*this,true);}
#endif
#if !UE_BUILD_SHIPPING
    if(Test==TEXT("draft")) {
        FString Example;FCourse Imported;
        const bool Worked=FFileHelper::LoadFileToString(Example,*(FPaths::ProjectDir()/TEXT("Examples/Tracks/LanternRun.json")))&&ExternalCourse(Example,Imported,&Draft);
        UE_LOG(LogTemp,Display,TEXT("OD_SAMPLE file=%d closed=%d laps=%d objects=%d"),Worked,Imported.Closed,Imported.Laps,Draft.ObjectCount());
        Menu(EScreen::Creator,34);StartNaming(true);
    }
    if(!Race&&FParse::Param(Cmd,TEXT("ODSector"))) {
        const bool West=FParse::Param(Cmd,TEXT("ODWest"));
        const double X=West?1880.:-3180.;
        Warp(FVector(X,3860,FSpeedSector::Deck(X)+.14),FRotator(0,West?180:0,0).Quaternion());
    }
    if(Test==TEXT("practice")||Test==TEXT("survey")){
        int32 TemplateId=296,Piece=6;
        FParse::Value(Cmd,TEXT("ODFrom="),TemplateId);
        FParse::Value(Cmd,TEXT("ODSection="),Piece);
        if(Draft.Import(Library.Templates.FindRef(TemplateId))&&Draft.Parts.IsValidIndex(Piece)) {
            Edit=Piece;Menu(EScreen::Creator,2);EnterSurvey();
            const bool Picked=WorkshopPick(SurveyEye,SurveyAngles.Vector(),false);
            UE_LOG(LogTemp,Display,TEXT("OD_SURVEY piece=%d pick=%d hit=%d eye=%s"),Edit,PickSection,Picked,*SurveyEye.ToCompactString());
            if(Test==TEXT("practice"))SectionRun();
        }
    }
    if(Test==TEXT("deckstyle")) {
        Menu(EScreen::Creator,1);
        GenSurface=2;GenRails=3;GenNeon=1;GenSize=5;GenCircuit=true;Seed=347;
        WorkshopAction(1,1,true);WorkshopAction(0,1,true);
        Edit=0;SelectAnchor=FMath::Min(2,Draft.Parts.Num()-1);
        WorkshopAction(40,2,true);WorkshopAction(42,1,true);
        WorkshopAction(43,7,true);WorkshopAction(44,-2,true);
        WorkshopAction(14,1,true);const bool Undone=Draft.Parts[0].Style.Magnet==100;
        WorkshopAction(15,1,true);
        FBlueprintTrack Saved,Imported;
        FCourse Decoded;
        const auto Raw=Draft.ToJson();
        bool Slot=Saved.Import(Raw)&&Saved.ToJson()==Raw;
        bool Layout=ExternalCourse(Raw,Decoded,&Imported)&&Imported.ToJson()==Raw;
        const auto& Part=Draft.Parts[0].Style;
        const auto& Deck=Study.Tiles[2];
        const auto Probe=PreviewRoad.Probe(Deck.P+Deck.Q.GetUpVector(),-Deck.Q.GetUpVector(),2.f);
        UE_LOG(LogTemp,Display,TEXT("OD_STYLE slot=%d imported=%d undo=%d surface=%d rails=%d lights=%d tyre=%d gravity=%.2f adhesion=%.2f"),Slot,Layout,Undone,int(Part.Material),int(Part.Edge),int(Part.Neon),int(Probe.Surface),Probe.Gravity,Probe.Magnet);
        Cursor=40;Refresh();
    }
    if(Test==TEXT("generator")) {
        Menu(EScreen::Creator,1);WorkshopAction(1,1,true);
        WorkshopAction(3,1,true);WorkshopAction(9,1,true);
        Cursor=3;
    }
    if(Test==TEXT("curve")) {
        Draft.Title=TEXT("Curve test");Draft.Parts.Reset();
        for(int I=0;I<2;++I) {
            Draft.Parts.Add({TEXT("Straight"),340.f});
            for(int K=0;K<2-I;++K) {
                auto& Part=Draft.Parts.AddDefaulted_GetRef();
                Part.Type=TEXT("Bezier");Part.Bank=24;
                Part.Path.Point[0]={82.84,0,0};Part.Path.Point[1]={150,67.16,0};Part.Path.Point[2]={150,150,0};Part.Length=Part.Path.Length();
            }
        }
        Edit=0;Menu(EScreen::Creator);CloseCircuit();OpenCurve();
        FBlueprintTrack Read;
        bool Loaded=Read.Import(Draft.ToJson());
        auto Check=Read.Build();
        UE_LOG(LogTemp,Display,TEXT("OD_CUBIC loaded=%d closed=%d laps=%d distance=%.2f pieces=%d gates=%d"),Loaded,Check.Closed,Check.Laps,Check.Length,Draft.Parts.Num(),Check.Gates.Num());
    }
    if(Test==TEXT("props")) {
        Edit=0;Menu(EScreen::Creator,3);OpenObjects();
        ObjectAction(0,1,true);ObjectAction(0,1,true);ObjectAction(2,1,true);ObjectAction(14,1,true);
        ObjectAction(0,1,true);ObjectAction(2,int(EProp::Pendulum),true);ObjectAction(3,-2,true);
        ObjectAction(0,1,true);ObjectAction(2,int(EProp::Boost),true);ObjectAction(4,1,true);
        ObjectAction(16,1,true);ObjectAction(17,1,true);ObjectAction(15,1,true);ObjectAction(1,-1,true);
        const auto& A=Study.Tiles[7];
        FVector Here=A.P+A.Q.GetRightVector()*2.2+A.Q.GetUpVector()*4;
        DragCopy=true;DragData=Draft.Parts[Edit].Objects.Last();
        bool Placed=WorkshopPick(Here,-A.Q.GetUpVector(),true);
        if(Placed)WorkshopDrop();
        UE_LOG(LogTemp,Display,TEXT("OD_OBJECT_PICK picked=%d section=%d at=%.3f side=%.2f"),Placed,Edit,DragData.Along,DragData.Side);
        FBlueprintTrack Saved,Imported;
        FCourse Decoded;
        const auto Raw=Draft.ToJson();
        bool Slot=Saved.Import(Raw)&&Saved.ToJson()==Raw;
        bool Layout=ExternalCourse(Raw,Decoded,&Imported)&&Imported.ToJson()==Raw;
        UE_LOG(LogTemp,Display,TEXT("OD_OBJECTS count=%d selected=%d slot=%d import=%d hazards=%d lights=%d"),Draft.ObjectCount(),ObjectIndex,Slot,Layout,PreviewRoad.Obstacles.Num(),PreviewRoad.Lights.Num());
    }
#endif
    if(Test==TEXT("garage")) Menu(EScreen::Garage);
    if(Test==TEXT("custom")||Test==TEXT("chassis")||Test==TEXT("outfit")) {
        auto& Style=Tunes.FindOrAdd(Me().V.Id);
        Style.Finish=3;Style.Rims=2;Style.Paint=5;Style.Livery=3;Style.Kit=2;Style.Tint=3;Style.Lights=2;Style.Glow=4;Style.Addons=1;
        Style.Ride=2;Style.Tyres=3;Style.Brakes=4;Style.Exhaust=2;Style.Wing=3;Style.Bumper=4;Style.Outfit=9;Style.RaceNo=SupportsNumber(Me().V)?87:0;
        Vehicle(Me(),Selected,true);Menu(EScreen::Garage,3);
        if(Test==TEXT("outfit")){Cursor=Choices.IndexOfByKey(35)+(FTuning::Chassis(Me().V)?3:2);Refresh();}
        if(Test==TEXT("chassis")) {
            GarageAction(2,1,true);
            if(FineTune) {
                for(int I=1;I<=12;++I)GarageAction(I,I<=4?-3:2,false);
                Cursor=6;
                UE_LOG(LogTemp,Display,TEXT("OD_CHASSIS camber=%.2f front=%.2f brake=%.3f spring=%.2f aero=%.2f style=%d"),
                    Me().V.CamberFront,Me().V.TorqueFront,Me().V.BrakeFront,Me().V.SpringFront,Me().V.WingRear,
                    FTuning::FromStyle(Style.StyleCode()).StyleCode()==Style.StyleCode());
            }
        }
    }
    if(Test==TEXT("pier")||Test==TEXT("meet")||Test==TEXT("loan")||Test==TEXT("storecar")) {
        CheckMeet();
        if(FParse::Param(Cmd,TEXT("ODMuseum"))) {
            Me().Sector.BestEast=387.f;Me().Sector.BestWest=261.f;
            if(!Headless)Island.ShowSector(Me().Sector);
            Warp(FVector(6240.,-242.,79.13),FRotator(0,90,0).Quaternion());
            auto& Walker=Me().Foot;Walker.Active=true;Walker.Grounded=true;
            Walker.Pos=FVector(6240.,-210.,79.1);Walker.Yaw=Walker.Heading=90;Walker.Pitch=-7;
            Me().Input.Handbrake=true;
        }
    }
    if(Test==TEXT("gallery")||Test==TEXT("delivery")) {
        Warp(FShowroom::Exit(),FRotator(0,FShowroom::ExitYaw,0).Quaternion());
        auto& Ped=Me().Foot;
        Ped.Active=true;Ped.Grounded=true;Ped.Pos=FShowroom::Switch(1)+FVector(1.5,-.7,.04);
        Ped.Yaw=Ped.Heading=175;Ped.Pitch=-4;
        Me().Input.Handbrake=true;
    }
    if(Test==TEXT("chair")){
        Warp(FChairlift::Entrance(0)+FVector(5,0,.08),FRotator(0,180,0).Quaternion());
        auto& Ped=Me().Foot;Ped.Active=true;Ped.Grounded=true;Ped.Pos=FChairlift::Stop(0);
        Ped.Yaw=Ped.Heading=135;Me().Input.Handbrake=true;
    }
    if(Test==TEXT("tram")||Test==TEXT("cable")) {
        const bool Cable=Test==TEXT("cable");
        Warp(Cable?FGondola::Entrance(0)-FVector(0,4,0):FTram::Entrance(0)+FVector(0,12,0),FQuat::Identity);
        auto& Ped=Me().Foot;
        Ped.Active=true;Ped.Grounded=true;Ped.Pos=Cable?FGondola::Stop(0):FTram::Station(0);
        Ped.Yaw=Ped.Heading=76;Ped.Pitch=0;Me().Input.Handbrake=true;
    }
    if(Test==TEXT("hitch"))Warp(FVector(4134+Me().V.Wheelbase*.5,2927,14.17),FQuat::Identity);
    if(Test==TEXT("winch"))Warp(FTowWorld::Approach(true),FQuat::Identity);
    if(Test==TEXT("signals"))Warp(FVector(492,-392,4.15),FQuat::Identity);
    if(Test==TEXT("weigh"))Warp(FVector(1018,-135,5.48),FRotator(0,90,0).Quaternion());
    if(Test==TEXT("park")||Test==TEXT("trick")) Warp(FVector(1110,-320,4.28),FQuat::Identity);
    if(Test==TEXT("drag")||Test==TEXT("shifting")||Test==TEXT("reversecheck")) Warp(FVector(1050,0,4.24),FQuat::Identity);
    if(Test==TEXT("shifting"))ManualGearbox=true;
    if(Test==TEXT("smoke")){Warp({-1100,-1380,275},FRotator(7,20,0).Quaternion());Me().S.Speed=68;Me().S.Vel=Me().S.Rot.GetForwardVector()*68;}
    if((Test==TEXT("auto")||Test==TEXT("finish")||Test==TEXT("drift")) && Race) Count=.2f;
    if(Bench && FParse::Param(Cmd,TEXT("ODPair"))) {
        int32 ForcePin;
        FParse::Value(Cmd,TEXT("ODName="),DriverAlias);
        FParse::Value(Cmd,TEXT("ODPeers="),TestPeers);
        FParse::Value(Cmd,TEXT("ODRoomBots="),TestBots);
        TestBots=FMath::Clamp(TestBots,0,15);TestPeers=FMath::Clamp(TestPeers,1,15);
        if(FParse::Param(Cmd,TEXT("ODGarage"))) {
            const bool Server=DriverAlias==TEXT("Vesper");
            Selected=Test==TEXT("pairpace")?Id(Server?TEXT("laurel"):TEXT("coronet")):Id(Server?TEXT("apex"):TEXT("volt"));
            auto& Tune=Tunes.FindOrAdd(Fleet[Selected].Id);
            Tune.Paint=Server?3:6;Tune.Livery=Server?1:4;Tune.Wing=1;Tune.Kit=2;Tune.Outfit=Server?10:3;Tune.Bumper=Server?3:1;
            Tune.RaceNo=Server?87:46;Tune.Motor=Server?2:4;Tune.Ride=1;Tune.Fine[0]=-4;Tune.Fine[11]=Server?-2:5;
            Lamps=Server?1:2;Vehicle(Me(),Selected,true);
        }
        bool RoomCheck=false;
#if !UE_BUILD_SHIPPING
        FString RunId;FGuid Run;
        if(FParse::Value(Cmd,TEXT("ODCodeTest="),RunId)&&FGuid::ParseExact(RunId,EGuidFormats::Digits,Run)){
            RoomCheck=true;
            TestCodePath=FPaths::ProjectSavedDir()/(TEXT("Playtest-")+Run.ToString(EGuidFormats::Digits)+TEXT(".txt"));
        }
#endif
        if(FParse::Value(Cmd,TEXT("ODHost="),ForcePin)) {
            if(RoomCheck)StartRoom();
            else NetStart(true);
            Announce=FParse::Param(Cmd,TEXT("ODListen"))&&!ViaRelay();
            LANCustom=FParse::Param(Cmd,TEXT("ODTuned"));
        } else if(FParse::Value(Cmd,TEXT("ODJoin="),JoinCode)) {
            if(FParse::Param(Cmd,TEXT("ODListen"))){Menu(EScreen::Network,5);ListenForRooms();}
            else if(!RoomCheck)NetStart(false);
        }
    }
#if !UE_BUILD_SHIPPING
    if(Bench&&Race&&Test==TEXT("drive")&&FParse::Param(Cmd,TEXT("ODAdvanceToFlag"))) {
        TGuardValue<FString> RestoreMode(Test,TEXT("auto"));
        for(int I=0;I<120*900&&!Finished;++I)SimStep(1.f/120.f);
        Toast=0;
        UE_LOG(LogTemp,Display,TEXT("OD_FLAG end=%d screen=%d laps=%d elapsed=%.3f"),Finished,int(Screen),Me().Lap,Elapsed);
    }
#endif
    if(!Headless) Animate(0);
    UE_LOG(LogTemp,Display,TEXT("OD_READY fleet=%d events=%d vehicle=%s race=%s mode=%s"),Fleet.Num(),Library.Events.Num(),*Me().V.Name,*Route.Title,*Test);
}
void FSession::Stop() {
    SuitPreview.Clear();
    if(Tow)Tow->Clear(*this);
    LeaveGallery();
    for(auto& R:Racers)R.Foot.Clear();
    if(Combat)Combat->Clear(*this);
    RoomSearch.Reset();
    if(Online) NetStop();
    if(Audio) Audio->Stop();
    if(!Bench) WriteProfile();
}
void FSession::ClearRacers() {
    if(Island.QuarryActive())Island.ResetQuarry(0,false);
    if(FieldLive){Island.ResetHarvest(false);FieldLive=false;}
    LastCut=-15;FieldFill=Unloaded=0;FieldMark=0;
    TramLine=-1;
    Relay=FRelay();Hunt=FPursuit();
    for(auto& R:Racers)R.Foot.Clear();
    if(Arena) {Arena->Clear();Arena.Reset();}
    Watch=0;
    if(!Racers.IsEmpty()&&Me().Actor)Me().Actor->SetActorHiddenInGame(false);
    if(Combat)Combat->Clear(*this);
    while(Racers.Num()>1) {
        auto& R=Racers.Last();
        R.Art.Clear();
        if(R.Actor) R.Actor->Destroy();
        Racers.Pop();
    }
}
void FSession::Vehicle(FRacer& R,int32 Which,bool Preserve) {
    R.Sector.Cancel();
    if(!Fleet.IsValidIndex(Which)) return;
    if(&R==&Me()){TramLine=-1;ShowLoan=false;}
    R.Foot.Clear();R.Art.Clear();
    R.V=Fleet[Which];
    FTuning T;
    if(&R==&Me()||(Online&&(&R-Racers.GetData())<NetSize())) {
        T=Online?NetSetup(R,Which):Tunes.FindRef(R.V.Id);
        if(Race&&!TunedRace())T=T.Cosmetic();
        R.V=T.Apply(R.V);
    } else {
        static const FColor Colors[]={FColor(71,205,224),FColor(251,220,70),FColor(227,61,89),FColor(114,66,218),FColor(229,245,246),FColor(72,230,143),FColor(48,91,220)};
        const int Seat=int(&R-Racers.GetData());
        R.V.Paint=Colors[Seat%UE_ARRAY_COUNT(Colors)];
        if(Race&&SupportsNumber(R.V))T.RaceNo=1+(Seat*17+Event*3)%99;
    }
    R.Appearance=T;
    if(Race&&(Route.Mode==EMode::Teams||Route.Mode==EMode::Football||Route.Mode==EMode::Relay))
        R.V.Paint=R.Team?FColor(255,70,32):FColor(0,218,188);
    if(!Headless && R.Actor) T.Dress(R);
    if(!Preserve) R.S=FState();
}
FString FSession::DepartureName()const {
    if(Fleet[Selected].Air())return TEXT("Airfield");
    if(Fleet[Selected].Sea())return TEXT("Marina");
    static const TCHAR* Sites[]={TEXT("San Francisco"),TEXT("London"),TEXT("Mission"),TEXT("Nob Hill"),TEXT("Sakura Isle"),TEXT("Belvedere"),TEXT("Port Aurora")};
    return Sites[Departure];
}
void FSession::PreviewDeparture() {
    if(Me().V.Air()||Me().V.Sea())return;
    if(Departure==6||!Nav){Warp(Home,FQuat::Identity);return;}
    static const TCHAR* Labels[]={TEXT("Golden Gate"),TEXT("Westminster"),TEXT("Market Street"),TEXT("Nob Hill"),TEXT("Sakura Gardens"),TEXT("Belvedere Downs")};
    const auto* Place=Nav->Landmarks.FindByPredicate([this](const FMapSpot& Spot){return Spot.Name.Contains(Labels[Departure]);});
    if(!Place)return;
    Warp(Place->P,Place->Q);
    if(Nav->Active)Nav->Active=false;
}
void FSession::Warp(FVector P,FQuat Q) {
    Me().Sector.Cancel();
    TramLine=-1;
    auto& R=Me();
    if(R.Foot.Active){R.Foot.Clear();R.Art.Occupied(true);}
    R.Tricks.Reset(false);R.S=FState(); R.S.Pos=P; R.S.Rot=Q;
    if(R.V.Ability==TEXT("canopy")) {
        R.S.Pos.Z=FMath::Max(R.S.Pos.Z,Island.HeightAt(P.X,P.Y)+280.);
        R.S.Vel=Q.GetForwardVector()*12.-FVector::UpVector*4.8;
    }
    R.S.Boost=1; R.Grace=1; R.Blocked=0; Cut=true;
    if(Nav)Nav->NextFix=0;
    if(Tow)Tow->Respawn(*this,0);
    if(Online&&!Hosting)NetRequestWarp();
}
bool FSession::TransformHere(int32 Index) {
    if(!Fleet.IsValidIndex(Index)||Online||Race)return false;
    const auto& V=Fleet[Index];
    const auto Before=Me().S;
    const int Previous=Id(Me().V.Id);
    FVector P=Me().Foot.Active?Me().Foot.Pos:Before.Pos;
    const bool Walking=Me().Foot.Active;
    const bool Water=Island.Terrain(P.X,P.Y)<-.4f;
    if(V.Sea()&&!Water){Notify(TEXT("Move over water to transform into a boat"));return false;}
    if(!V.Air()&&!V.Sea()&&V.Kind!=EKind::Amphibian&&V.Kind!=EKind::Hover&&Water&&P.Z<1.2f){
        Notify(TEXT("Try an amphibian or hovercraft here"));return false;
    }
    if(Combat&&!Online)Combat->Clear(*this);
    const float Heading=Walking?Me().Foot.Yaw:Before.Rot.Rotator().Yaw;
    const auto Q=FRotator(0,Heading,0).Quaternion();
    const float Pace=Walking?0.f:Before.Speed;
    auto Vel=Walking?FVector::ZeroVector:Before.Vel.GetClampedToMaxSize(V.TopSpeed*1.1);
    if(V.Air()&&V.Kind!=EKind::Heli) {
        const float Height=Island.HeightAt(P.X,P.Y);
        const bool Sail=V.Ability==TEXT("canopy");
        const float Clearance=Sail?280.f:FMath::Clamp(V.Width*1.4f,25.f,100.f);
        P.Z=FMath::Max(P.Z,double(Height+Clearance));
        Vel=Sail?Q.GetForwardVector()*14.-FVector::UpVector*4.8:
            Q.GetForwardVector()*FMath::Clamp(Pace,V.TopSpeed*.46f,V.TopSpeed*.95f);
    } else if(V.Kind==EKind::Heli){
        P.Z=FMath::Max(P.Z+2.,double(Island.HeightAt(P.X,P.Y))+4.);
        Vel.Z=FMath::Max(Vel.Z,0.);
    } else if(V.Sea()){
        P.Z=FMath::Max(P.Z,V.Kind==EKind::Sub?-50.:.4);
        Vel=Vel.GetClampedToMaxSize(V.TopSpeed);
    } else {
        if(Water&&P.Z<1.)P.Z=.35;
        else if(Before.Grounded||Walking)P.Z+=.25;
        Vel.Z=FMath::Clamp(Vel.Z,-46.,36.);
    }
    Menu(EScreen::Drive);Selected=Index;Vehicle(Me(),Selected);Warp(P,Q);
    auto& S=Me().S;
    S.Vel=Vel;S.Speed=Vel.Size();S.Boost=FMath::Max(.5f,Before.Boost);
    ShiftEffects(Me(),Previous);
    Me().Input={};Flash=.38f;Notify(TEXT("SHIFT   /   ")+V.Name,1.18f);
    if(!Bench)WriteProfile();
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_HERE model=%s pos=%s speed=%.1f"),*V.Id,*P.ToCompactString(),S.Speed);
    return true;
}
void FSession::Choose(int32 Index) {
    if(!Fleet.IsValidIndex(Index)) return;
    if(IslandTool&&IslandTool->Recording&&IslandTool->ChangeVehicle(*this,Index))return;
    if(Combat&&!Online)Combat->Clear(*this);
    const FSpec& V=Fleet[Index];
    bool AtSea=Me().S.InWater||Me().V.Sea()||Me().S.Pos.Z<1.;
    bool FromAir=Me().V.Air() && Me().S.Pos.Z>18;
    Selected=Index;
    Vehicle(Me(),Selected,true);
    if(V.Sea()&&!AtSea) Warp(Pier,FQuat::Identity);
    else if(V.Air()&&V.Kind!=EKind::Heli && !FromAir) Warp(Airstrip,FQuat::Identity);
    else if((AtSea || FromAir) && !V.Sea()&&!V.Air()&&V.Kind!=EKind::Amphibian&&V.Kind!=EKind::Hover) Warp(Home,FQuat::Identity);
    else {
        auto Old=Me().S;
        Warp(Old.Pos+FVector::UpVector*(Old.Grounded?.12:0.),Old.Rot);
        Me().S.Vel=Old.Vel.GetClampedToMaxSize(V.TopSpeed);
    }
    Notify(V.Name+TEXT("   /   ")+V.Class);
}
void FSession::FreeDrive(bool ResetLocation) {
    League=FClubLeague();
    Career.Leave(*this);
    ClearFilm();
    ClearRacers();
    Track.Build(Scene,{});
    const bool ResetSky=NightShift();
    Race=Finished=Custom=Preview=false;
    StartMode=0;Qualifying=false;RaceSlots.Reset();GridCars.Reset();Parade.Reset();Splits.Reset();Me().Art.Split(0,false);
    if(ResetSky)SetWeather();
    Rules.TyreRate=0;Me().Stint=FStint();
    SectorReset(Me());
    Me().Tricks.Reset();Me().Done=Me().Out=Me().CameraBlocked=false;Me().Input={};Me().Team=0;Me().Penalty=Me().Award=0;
    Lobby.Open=Lobby.Assigned=false;
    Elapsed=Count=Go=0;
    if(ResetLocation) {
        auto& V=Fleet[Selected];
        Vehicle(Me(),Selected);
        Warp(V.Sea()?Pier:V.Air()?Airstrip:Home,FQuat::Identity);
    }
    if(Online)NetGrid();
    Menu(EScreen::Drive);
    Toast=0;
}
void FSession::Change(FRacer& R,const FString& To) {
    if(To.IsEmpty()) return;
    FString Target=To;
    if(To==TEXT("?")) {
        static const TCHAR* Pool[]={TEXT("arrow"),TEXT("spark"),TEXT("behemoth"),TEXT("talon"),TEXT("volt"),TEXT("hammer"),TEXT("comet"),TEXT("nomad"),
            TEXT("dart"),TEXT("rivet"),TEXT("ravenna"),TEXT("savant"),TEXT("saber"),TEXT("sextant"),TEXT("recurve"),TEXT("sylph"),TEXT("nova"),
            TEXT("sumi"),TEXT("orbit"),TEXT("hanko"),TEXT("neon"),TEXT("wildfire"),TEXT("aether"),TEXT("boulder"),TEXT("brio"),TEXT("costa")};
        FRandomStream Dice(ShuffleSeed+R.Next*9241+R.Lap*139+int32(&R-Racers.GetData())*463);
        int Index=Dice.RandRange(0,UE_ARRAY_COUNT(Pool)-1);
        for(int K=0;K<UE_ARRAY_COUNT(Pool);++K) {
            const auto& Candidate=Fleet[Id(Pool[(Index+K)%UE_ARRAY_COUNT(Pool)])];
            if(Candidate.Id==R.V.Id||(Route.StuntRoad()&&(Candidate.TopSpeed<58||Candidate.Width>2.4f)))continue;
            Target=Candidate.Id;break;
        }
    }
    if(Target==R.V.Id) return;
    const int OldModel=Id(R.V.Id);
    FState Before=R.S;
    bool WasFlying=R.V.Air();
    bool Wheels=!WasFlying&&!R.V.Sea();
    Vehicle(R,Id(Target));
    auto& S=R.S;
    const auto& V=R.V;
    S.Pos=Before.Pos; S.Rot=Before.Rot;
    S.Vel=Before.Vel.GetClampedToMaxSize(V.TopSpeed*1.08);
    S.Boost=FMath::Max(Before.Boost,.46f);
    S.Damage=Before.Damage*.58f;
    const bool RollingSwap=Wheels&&!V.Air()&&!V.Sea()&&Before.Grounded&&!Before.InWater&&V.HasTyres()&&Fleet[OldModel].HasTyres();
    if(RollingSwap) {
        // Let drag and engine braking shed overspeed after a gate. Only
        // extreme mismatches (for example a hypercar into a kart) need a cap.
        S.Vel=Before.Vel.GetClampedToMaxSize(FMath::Min(V.TopSpeed*1.48f,V.TopSpeed+27.f));
        S.Support=Before.Support;S.Grounded=true;
        S.MotorLoad=Before.MotorLoad;
    }
    if(Wheels&&!V.Air()&&!V.Sea()) {
        // Keep wheel speed and yaw through an on-road vehicle roulette.
        // Carried wheel contact is overwritten by each new suspension ray.
        S.Omega=Before.Omega.GetClampedToMaxSize(4.);
        S.Speed=S.Vel.Size();S.Surface=Before.Surface;
        S.Steer=FMath::Clamp(Before.Steer,-V.Steer,V.Steer);
        for(auto& W:S.Wheels)W.Speed=S.Vel|S.Rot.GetForwardVector();
    }
    if(Wheels&&!V.Air()&&!V.Sea()&&Route.StuntRoad()) {
        S.JumpTime=Before.JumpTime;S.JumpGravity=Before.JumpGravity;
        S.TrackTangent=Before.TrackTangent;S.Guide=Before.Guide;S.Support=Before.Support;
        S.AirGravity=Before.AirGravity;S.Grounded=Before.Grounded;S.AirTime=Before.AirTime;
    }
    R.Grace=1.2f;
    if(Race && Route.Gates.IsValidIndex(R.Next)) {
        const FVector Dest=NextGate(R).P;
        const FVector Aim=(Dest-S.Pos).GetSafeNormal();
        if(V.Air()) {
            S.Rot=Aim.ToOrientationQuat();
            if(V.Kind!=EKind::Heli) S.Vel=Aim*FMath::Clamp(Before.Vel.Size(),V.TopSpeed*.46,V.TopSpeed*.92);
            S.Pos.Z+=3;
            if(V.Ability==TEXT("canopy")) {
                S.Vel=Aim.GetSafeNormal2D()*14.-FVector::UpVector*4.;
                S.Pos.Z=FMath::Max(S.Pos.Z,Dest.Z+FVector::Dist2D(S.Pos,Dest)*.39);
                S.Rot=Aim.GetSafeNormal2D().ToOrientationQuat();
            }
        } else if(V.Sea()) {
            if(V.Kind==EKind::Sub) S.Pos.Z=FMath::Clamp(S.Pos.Z,-38.,95.);
            else S.Pos.Z=FMath::Clamp(S.Pos.Z,.36,100.);
            S.Rot=Aim.GetSafeNormal2D().ToOrientationQuat();
            S.Vel=S.Rot.GetForwardVector()*FMath::Clamp(Before.Vel.Size(),15.,V.TopSpeed*.8);
            if(S.Pos.Z>2)S.Vel.Z=-FMath::Min(29.,S.Pos.Z*.39);
        } else if(!RollingSwap&&(Route.Group==EEvent::Transform||!Route.External.IsEmpty()) && !Route.StuntRoad()) {
            S.Rot=Aim.GetSafeNormal2D().ToOrientationQuat();
            double H=Island.HeightAt(S.Pos.X,S.Pos.Y);
            S.Pos.Z=FMath::Max(S.Pos.Z,H+.15);
            S.Vel=S.Rot.GetForwardVector()*FMath::Min(Before.Vel.Size(),V.TopSpeed*.78);
            if(WasFlying && S.Pos.Z>H+1) {
                // Choose a touchdown point along the outgoing road. Preserve altitude
                // at the shift and let the suspension take over at contact.
                const FVector Portal=Route.Gates[R.Next-1].P;
                FVector Exit=(Dest-Portal).GetSafeNormal2D();
                const double Descent=FMath::Max(0.,S.Pos.Z-Island.HeightAt(Portal.X,Portal.Y));
                const double Time=FMath::Sqrt(2*Descent/(9.81*Rules.Gravity));
                const double Pace=FMath::Clamp(Before.Vel.Size(),V.TopSpeed*.32,V.TopSpeed*.63);
                const double Run=FMath::Min(Pace*Time,FVector::Dist2D(Dest,Portal)*.61);
                const FVector Landing=Portal+Exit*Run;
                S.Rot=Exit.ToOrientationQuat();
                S.Vel=(Landing-S.Pos).GetSafeNormal2D()*FMath::Clamp(FVector::Dist2D(Landing,S.Pos)/FMath::Max(.32,Time),8.,V.TopSpeed*.92);
                R.Grace=FMath::Max(R.Grace,float(Time+.4));
            }
        }
    }
    S.Speed=S.Vel.Size();
    ShiftEffects(R,OldModel);
    if(&R==&Me()) { Notify(TEXT("SHIFT   /   ")+V.Name,1.18f); Flash=.38f; Cut=true; }
}
void FSession::Launch(FRacer& R,const FGate& Gate) {
    const auto& Goal=NextGate(R);
    const FVector Aim=(Goal.P-R.S.Pos).GetSafeNormal2D();
    if(Aim.IsNearlyZero())return;
    auto& S=R.S;
    S.Rot=Aim.ToOrientationQuat();
    S.Pos.Z=FMath::Max(S.Pos.Z,Island.HeightAt(S.Pos.X,S.Pos.Y)+1.05);
    S.Vel=Aim*Gate.Launch.X+FVector::UpVector*(Gate.Launch.Y*FMath::Sqrt(FMath::Max(.1f,Rules.Gravity)));
    S.Grounded=false;S.InWater=false;S.AirTime=0;
    R.Grace=1.5f;
    if(&R==&Me()){Flash=.86f;Tone(890,.23f);}
}
void FSession::Respawn(FRacer& R,bool Grid) {
    R.Tricks.Reset(Grid);
    R.Meter=FJumpMeter();R.LandingAt=-100;R.PadClock=R.PadSink=R.PadSpeed=0;
    if(!Grid&&LandingRace()&&!R.Award)R.Next=1;
    if(Grid)SectorReset(R);
    else {
        R.Sector.Cancel();
        if(SectorRace()&&!R.Award){R.Next=1;R.SectorAt=-100;}
    }
    if(Arena) {
        if(!Grid&&(R.Out||R.Done||Arena->Pause>0||R.Grace>0||(R.S.Rot.GetUpVector().Z>.2&&R.S.Speed>2.5)))return;
        Arena->Place(*this,R,Grid);
        return;
    }
    const int32 I=int32(&R-Racers.GetData());
    auto& S=R.S;
    if(!Race) {
        if(R.V.Sea()) Warp(Pier,FQuat::Identity);
        else if(R.V.Air()) Warp(Airstrip,FQuat::Identity);
        else {
            FVector P=S.Pos;
            FQuat Q=FRotator(0,S.Rot.Rotator().Yaw,0).Quaternion();
            FGround Hit=Probe(P+FVector::UpVector*2,FVector::DownVector,8);
            if(!Hit.Hit||Hit.Surface==ESurface::Water||P.Z<0) {
                double Min=DBL_MAX;
                for(auto& Road:Island.Roads) for(int J=1;J<Road.Num();J++) {
                    FVector A=FMath::ClosestPointOnSegment(S.Pos,Road[J-1],Road[J]);
                    double D=FVector::DistSquared(A,S.Pos);
                    if(D<Min) {Min=D;P=A;Q=(Road[J]-Road[J-1]).ToOrientationQuat();}
                }
            } else P=Hit.Point;
            Warp(P+FVector::UpVector*.25,Q);
        }
        return;
    }
    if(!Grid&&InStint()&&R.Stint.InLane())return;
    if(!Grid)LoseLap(R);
    if(!Grid&&DriftRace())R.Drift.Bank(R,true);
    if(!Grid&&Hunt.Active) {
        if(R.Done||R.Out||R.Grace>0||Count>0)return;
        if(I==Hunt.Target) {
            Hunt.Heat=FMath::Min(1.f,Hunt.Heat+.25f);Hunt.Jammer=0;Hunt.Cool=5.f;
            if(!I)Notify(TEXT("RUNNER RECOVERY    +25% CAPTURE"));
        } else R.Next=FMath::Min(R.Next,Racers[Hunt.Target].Next);
    }
    if(!Grid&&Bench&&Test==TEXT("gridcheck")&&R.Penalty<4.5f) {
        UE_LOG(LogTemp,Display,TEXT("OD_RECOVERY case=%d driver=%d gate=%d t=%.1f speed=%.1f pos=%s target=%s"),
            Event,I,R.Next,Elapsed,S.Speed,*S.Pos.ToCompactString(),*NextGate(R).P.ToCompactString());
    }
    const auto& Line=CourseFor(R).Gates;
    const FGate& G=Line[FMath::Clamp(R.Next-1,0,Line.Num()-1)];
    FState Restored;
    if(!Grid)Restored.Tyres=S.Tyres;
    if(!Grid&&Opt.Damage)Restored.CopyDamage(S,.58f);
    S=Restored;S.Pos=G.P;S.Rot=G.Q;
    bool Flying=R.V.Air()&&G.P.Z>20;
    if(Grid&&!Practice()) {
        int Slot=GridSlot(I);
        if(Route.Rival||Route.Opposite) {
            Slot=0;
            for(int K=0;K<I;++K)if(Racers[K].Team==R.Team)++Slot;
        }
        FGridStart(*this,R).Place(S,CourseFor(R),Slot);
    }
    if(Route.Mode==EMode::Freestyle&&!Route.Tiles.IsEmpty()&&I>0&&(!Online||I>=NetSize())) {
        float Limit,Lane;
        if(FreestyleLine(R,I,Racers.Num(),G,NextGate(R),Limit,Lane)) {
            const float Across=Grid?float(FGridStart(*this,R).Across(I)):0.f;
            S.Pos+=S.Rot.GetRightVector()*(Lane-Across);
            R.Lane=Lane;
        }
    }
    if(!Grid && !G.FixedRotation && Route.Tiles.IsEmpty()) S.Rot=(NextGate(R).P-G.P).ToOrientationQuat();
    if(QuarryRace()) {
        if(Grid){S.Pos=FQuarry::Start();S.Rot=FQuat::Identity;}
        else QuarryReset(S);
    }
    S.Pos+=S.Rot.GetUpVector()*(R.V.Sea()?.53:.14);
    if(Flying) S.Vel=S.Rot.GetForwardVector()*(R.V.Kind==EKind::Heli?10:R.V.TopSpeed*.48);
    if(PadRace()&&R.V.Kind==EKind::Heli) {
        FVector Flat=(NextGate(R).P-G.P).GetSafeNormal2D();
        if(Flat.IsNearlyZero())Flat=G.X().GetSafeNormal2D();
        S.Rot=Flat.IsNearlyZero()?FQuat::Identity:Flat.ToOrientationQuat();
        S.Pos.Z=G.P.Z+.14;
        S.Vel=G.Touchdown?FVector::ZeroVector:S.Rot.GetForwardVector()*10.;
        S.Rotor=.77f;
    }
    if(FieldRace())FieldReset(R,Grid);
    if(BowlRace())BowlStart(R,I);
    if((!Grid||Practice())&&G.Fast) S.Vel=G.X()*FMath::Min(R.V.TopSpeed*.82f,53.f);
    R.Grace=Grid?.48f:1.75f; R.Blocked=0;
    R.Guide=G.Distance;
    if(!Grid) {
        if(!G.Launch.IsNearlyZero())Launch(R,G);
        R.Penalty+=RecoveryCost()*(WorkZone()?10.f:1.f);R.LastGate=Elapsed;
        // Recovered drivers need a stable launch surface, even if the leaders just collapsed it.
        for(auto& O:Track.Obstacles) if(O.Kind==ETrap::Fall&&FVector::DistSquared(O.Origin,S.Pos)<105*105) {
            O.T=-1.8;O.P=O.Origin;Track.Tiles[O.Tile].Offset=0;
        }
    }
    if(Tow)Tow->Respawn(*this,I);
    if(!I){Cut=true;WrongWay=0;}
}
void FSession::Reset(bool Start) {
    if(League.Active()&&Race&&(Start||Finished)){
        if(Finished)Menu(EScreen::Results);else Notify(TEXT("Championship rounds cannot be restarted"));
        return;
    }
    if(Relay.Active&&!Start&&Online&&!Relay.Running(0)){Notify(TEXT("Only the baton carrier can recover"));return;}
    if(Online&&!Hosting&&Race) {if(!Start&&!Finished) NetReset();else Notify(TEXT("Only the host can restart"));return;}
    if(Race && (Start||Finished)) {if(Qualifying)RaceSlots.Reset();LoadRoute(Route,Custom);return;}
    if(Race&&Me().Done)return;
    if(InStint()&&Me().Stint.InLane()){Notify(TEXT("Pit lane control active"));return;}
    if(Arena) {
        float Before=Me().Penalty;
        Respawn(Me(),false);
        if(!Me().Out)Notify(Me().Penalty>Before?TEXT("RECOVERED    /    LOW BOOST"):TEXT("Stop or roll over to recover"));
        return;
    }
    auto& Recovering=Racers[ControlSeat()];
    float Before=Recovering.Penalty;
    Respawn(Recovering,false);
    if(Race&&Recovering.Penalty>Before)Notify(FString::Printf(TEXT("RECOVERED    +%.1f s"),Recovering.Penalty-Before));
    else Notify(TEXT("VEHICLE RESET"));
}
void FSession::BeginRace(int32 Index) {
    if(!Library.Events.IsValidIndex(Index)) return;
    Event=Index;RaceSlots.Reset();GridCars.Reset();
    LoadRoute(Library.Events[Index]);
}
FString FSession::ResultKey() const {
    FString Key=Route.Title+TEXT("_")+FString::FromInt(TotalLaps);
    if(Route.Returns)Key+=FString::Printf(TEXT("_%dlegs"),Route.Legs());
    if(Hunt.Active) {
        const bool Running=Online&&!Hosting?Lobby.Runner==Lobby.Local:Hunt.Target==0;
        Key+=Running?TEXT("_runner"):TEXT("_patrol");
    }
    if(Route.Rival) {
        int Pick=Online&&!Hosting&&Lobby.Assigned?Lobby.Seats[Lobby.Local].Vehicle:Id(Me().V.Id);
        Key+=TEXT("_")+Fleet[Pick].Id;
    }
    if(InStint())Key+=FString::Printf(TEXT("_tyre%d"),TyreUse);
    if(GateRule||RecoveryRule)Key+=FString::Printf(TEXT("_g%dr%d"),GateRule,RecoveryRule);
    if(Custom||!Route.External.IsEmpty()) {
        const FString Shape=Route.External.IsEmpty()?Draft.ToJson():Route.External;
        Key=FString::Printf(TEXT("Workshop_%08X_%d_%d_%d"),FCrc::StrCrc32(*Shape),TotalLaps,GateRule,RecoveryRule);
    }
    if(DriftMode(Route.Mode))Key+=TEXT("_links");
    if(HotLap())return TimingKey();
    if(Rolling())Key+=TEXT("_rolling");
    return Key;
}
void FSession::LoadRoute(FCourse C,bool Workshop) {
    if(C.Gates.Num()<2) {Notify(TEXT("Add at least two gates"));return;}
    if(Online&&Hosting&&(!C.External.IsEmpty()||Workshop)) {
        FString Payload=C.External.IsEmpty()?Draft.ToJson():C.External;
        if(FTCHARToUTF8(*Payload).Length()>88000) {Notify(TEXT("Shared tracks must fit in 88 KB"));return;}
    }
    ClearRacers();
    Route=MoveTemp(C);
    if(Route.Returns&&DurationChoice!=Route.DurationPreset)Route.SetDuration(DurationChoice);
    if(Route.Returns&&Bench)UE_LOG(LogTemp,Display,TEXT("OD_LONG event=%d legs=%d km=%.2f minutes=%d gates=%d"),Event,Route.Legs(),Route.Length*.001,Route.Minutes,Route.Gates.Num()-1);
    ShuffleSeed=Bench?137+Event:FMath::RandRange(0,100000000);
    if(Route.Tag==TEXT("lift"))Island.SetBridgeAge(-1.f);
    if(Route.Tiles.IsEmpty())Track.Build(Scene,Route.Deck());
    Race=true;Custom=Workshop;
    FeedLeader=FeedCandidate=-1;FeedSince=FeedUntil=0;
    StartMode=StartChoice&&!Workshop&&!Practice()&&!Career.Active()&&!League.Active()&&StartOptions(Route)?FMath::Clamp(StartChoice,0,Online?1:2):0;
    SetWeather();
    if(QuarryRace())Island.ResetQuarry(1371,true);
    if(FieldRace()){FieldLive=true;FieldAerial=AirFieldJob();Island.ResetHarvest(true,FieldAerial);}
    FreestyleEnd=BowlRace()?100.f:0.f;Finished=NewBest=false;
    LastGate=-2;Stopwatch=0;Elapsed=Split=WrongWay=0;Go=Flash=0;Count=3.4f;
    TotalLaps=Route.Closed?(Opt.Laps>0&&!Workshop?Opt.Laps:Route.Laps):1;
    int32 N=SoloField(Route.Mode)||HotLap()?1:Opt.Bots+1;
    if(Career.Active()){N=8;TotalLaps=Route.Closed?Route.Laps:1;}
    if(Online)N=FMath::Min(16,N-1+NetSize());
    if(Hosting&&League.Locked())N=League.Table.Field;
    if(Route.Returns)N=FMath::Max(2,N);
    if(GapRace())N=Route.Opposite?FMath::Max(2,Online?NetSize():1):FMath::Max(2,N);
    if(Route.Tag==TEXT("haul"))N=FMath::Min(N,HaulCapacity);
    Rules.TyreRate=InStint()?float(TyreUse):0.f;
    if(Route.Rival) {
        N=FMath::Max(2,N);
        if(!Allowed(Fleet[Selected],Route))Selected=Id(Route.Vehicle);
    }
    if(Route.Mode==EMode::Intercept){N=FMath::Max(2,N);Hunt.Target=Lobby.Runner<0?(Route.Tag==TEXT("escape")?0:1):FMath::Min(N-1,Lobby.Runner);TotalLaps=1;}
    if(Route.Mode==EMode::Relay){N=FRelay::GridSize(*this);TotalLaps=1;}
    if(IsArena(Route.Mode)) {
        Arena=MakeShared<FArena>();
        Arena->Start(*this);
        N=FMath::Max(N,2);
        if(!Allowed(Fleet[Selected],Route))Selected=Id(Route.Vehicle);
    }
    PrepareGrid(N);
    Racers.SetNum(N);
    int Sides[2]={0,0};
    static const TCHAR* Names[]={TEXT("YOU"),TEXT("Juno"),TEXT("Cruz"),TEXT("Hana"),TEXT("Oz"),TEXT("Max"),TEXT("Liv"),TEXT("Ty"),TEXT("Luca"),TEXT("Ember"),TEXT("Rei"),TEXT("Sol"),TEXT("Kit"),TEXT("Pax"),TEXT("Jett"),TEXT("Bea")};
    for(int32 I=0;I<N;++I) {
        auto& R=Racers[I];
        R.Name=Names[I];
        if(I>0 && !Headless&&!Qualifying) R.Actor=Anchor();
        R.Next=1; R.Lap=1; R.Done=R.Out=false;R.LastJump=-1; R.LapStart=R.PrevLap=R.Time=R.BestLap=R.Award=R.Distance=R.Penalty=R.LastGate=0;
        R.Lane=(I%2-.5f)*4.1f;R.Place=I+1;
        int Car=Selected;
        if((Route.Tag==TEXT("airshow")||Route.Tag==TEXT("classic")||Route.Tag==TEXT("haul")||LandingRace()||PadRace()||SectorRace()||WorkZone()||InStint()||Route.Cycling())&&!Allowed(Fleet[Car],Route))Car=Id(Route.Vehicle);
        if(Route.Mode==EMode::Mixed) Car=Id(I%2?TEXT("spark"):TEXT("behemoth"));
        if((Route.Tag==TEXT("historic")||Route.Tag==TEXT("classic"))&&!VehicleRule&&I>0&&(!Online||I>=NetSize())) {
            static const TCHAR* Classics[]={TEXT("laurel"),TEXT("coronet"),TEXT("corsage")};
            Car=Id(Classics[I%3]);
        }
        if(Route.Mode==EMode::Pursuit && I>0)Car=Id(TEXT("marshal"));
        if(!Route.Rival&&VehicleRule>=2&&I>0&&(!Online||I>=NetSize())&&Route.Mode!=EMode::Mixed&&Route.Mode!=EMode::Pursuit) {
            TArray<int> Compatible;
            for(int K=0;K<Fleet.Num();++K) {
                const FSpec& A=Fleet[K];const FSpec& B=Fleet[Selected];
                if(A.Air()!=B.Air() || A.Sea()!=B.Sea() || A.Width>B.Width*1.34f)continue;
                if(Route.StuntRoad()&&A.Kind==EKind::Hover)continue;
                if((Arena||InStint()||Route.Tag==TEXT("classic")||Route.Cycling()||Route.Tag==TEXT("airshow")||Route.Tag==TEXT("haul"))&&!Allowed(A,Route))continue;
                if(VehicleRule==3?SameClass(A,B):
                   VehicleRule==4?FMath::Abs(A.TopSpeed-B.TopSpeed)<.12f*B.TopSpeed:
                   A.Kind==B.Kind&&FMath::Abs(A.TopSpeed-B.TopSpeed)<.21f*B.TopSpeed)Compatible.Add(K);
            }
            if(!Compatible.IsEmpty())Car=Compatible[(I*7+Event)%Compatible.Num()];
        }
        R.Team=I&1;
        if(Online&&Lobby.Assigned&&I<NetSize()&&Lobby.Course==Event&&!Custom) {
            auto& Seat=Lobby.Seats[I];
            if(Route.Mode!=EMode::Pursuit&&Route.Mode!=EMode::Mixed&&Fleet.IsValidIndex(Seat.Vehicle))Car=Seat.Vehicle;
            R.Team=Seat.Side;
        } else if(Route.Mode==EMode::Football) R.Team=Sides[1]<Sides[0]?1:0;
        if(Route.Mode==EMode::Relay) {
            if(!Online||!Lobby.Assigned||I>=NetSize())R.Team=Sides[0]<=Sides[1]?0:1;
            if(Sides[R.Team]>=8||Sides[1-R.Team]+N-I<=2)R.Team=1-R.Team;
            if(VehicleRule!=1&&I>1&&I>=NetSize())Car=Id(I&1?TEXT("savant"):TEXT("volt"));
        }
        if(Route.Opposite) {R.Team=I&1;R.Lane=(Sides[R.Team]%2-.5f)*4.1f;}
        if(Route.Mode==EMode::Football&&I==N-1&&Sides[1-R.Team]==0)R.Team=1-R.Team;
        if(Route.Rival) {
            if(I>0&&(!Online||!Lobby.Assigned||I>=NetSize()))Car=Id(Sides[0]>Sides[1]?Route.Rival->Vehicle:Route.Vehicle);
            R.Team=Fleet[Car].Id==Route.Rival->Vehicle;
            R.Lane=(Sides[R.Team]%2-.5f)*(Fleet[Car].Air()?FMath::Max(13.f,Fleet[Car].Width*1.3f):Fleet[Car].Sea()?7.f:4.1f);
        }
        if(Route.Mode==EMode::Intercept&&!VehicleRule&&I>0&&(!Online||!Lobby.Assigned||I>=NetSize()))Car=Hunt.Opponent(*this,I);
        if(GridCars.IsValidIndex(I))Car=GridCars[I];
        if(Qualifying)R.Lane=0.f;
        else if(RaceSlots.IsValidIndex(I))R.Lane=(RaceSlots[I]%2-.5f)*4.1f;
        ++Sides[R.Team];
        R.Slide=R.Impact=R.Pitch=R.Fuse=0;
        R.AI=FPilotState();R.Drift=FDriftRun();
        Vehicle(R,Car);
    }
    if(!Route.Tiles.IsEmpty())FGridStart(*this,Me()).Build(*this);
    for(int I=0;I<N;++I) {
        auto& R=Racers[I];Respawn(R,true);
        PitInitialize(R,I);
        if(Route.Mode==EMode::Pursuit && I>0)R.S.Pos-=R.S.Rot.GetForwardVector()*15.;
    }
#if !UE_BUILD_SHIPPING
    if(Bench&&InStint()&&(FParse::Param(FCommandLine::Get(),TEXT("ODPitIn"))||Test==TEXT("pairpit"))) {
        int Next=1;
        while(Next+1<Route.Gates.Num()&&Route.Gates[Next].Distance<Route.Length-1015.f)++Next;
        for(int I=0;I<N;++I) {
            auto& R=Racers[I];R.Next=FMath::Max(2,Next-I);
            Respawn(R);R.Penalty=0;R.S.Vel=R.S.Rot.GetForwardVector()*32.;R.S.Speed=32;
            R.Stint.Request=1;
        }
    }
    if(QuarryRace()&&(Test==TEXT("quarry")||Test==TEXT("film")))Respawn(Me());
#endif
    if(Route.Mode==EMode::Relay)Relay.Begin(*this);
    if(Route.Mode==EMode::Intercept)Hunt.Begin(*this);
    if(Hosting&&League.Active())League.GridReady(*this);
    if(Online)NetGrid();
    Career.StartedWith=Id(Me().V.Id);
    Career.Delta=Career.LastMedal=Career.RoundReward=0;
    PB=Practice()||Qualifying?0:Records.FindRef(ResultKey());
    if(Practice())Count=1.45f;
    PrepareRoll();
    GetTiming();
    RecordStart();
    Menu(EScreen::Drive); Toast=0;
}
FGround FSession::Probe(const FVector& O,const FVector& D,float Range) const {
    if(Arena) {FGround Out;Arena->Floor(O,D,Range,Out);return Out;}
    if(!Track.Tiles.IsEmpty()) {
        auto H=Track.Probe(O,D,Range);
        if(H.Hit) return H;
    }
    if(O.X>1050 && O.X<2400 && FMath::Abs(O.Y+320)<85) {
        auto H=Park.Probe(O,D,Range);
        if(H.Hit) return H;
    }
    return Island.Probe(O,D,Range);
}
void FSession::Tick(float Dt) {
    if(!PC) PC=Driver->GetWorld()->GetFirstPlayerController();
    if(!PC) return;
    FrameMs=FMath::Lerp(FrameMs,Dt*1000,.05f);
    if(Headless&&Bench&&!FParse::Param(FCommandLine::Get(),TEXT("ODPair"))) Dt=1.f/30.f;
    Delta=FMath::Clamp(Dt,.00001f,.08f);
    Total+=Delta;
    Toast=FMath::Max(0.f,Toast-Delta); Flash=FMath::Max(0.f,Flash-Delta*2.6f); Shake=FMath::Max(0.f,Shake-Delta*2.f);Go=FMath::Max(0.f,Go-Delta);
    if(Screen==EScreen::FinishCamera)FinishTick(Delta);else if(Screen==EScreen::Replay)ReviewTick(Delta);else if(Screen==EScreen::Spectate)SpectateTick();else UpdateInput(Delta);
    if(RoomSearch||Announce)RoomTick();
    if(Online) NetTick(Delta);
    if(!ResultsFrozen&&(Screen==EScreen::Drive || Online)) {
        if(Screen!=EScreen::Drive)Me().Input=FControls();
        Buffer+=Delta*((!Online&&(StyleRace()||FinalTiming())&&Me().Done&&!Finished)?3.f:1.f);
        while(Buffer>=1.f/120 && (Screen==EScreen::Drive||Online)) {SimStep(1.f/120);Buffer-=1.f/120;}
    }
    if(!Headless)ControllerFeedback();
    if(Hosting&&Race&&League.Active())League.Tick(*this);
    if(Race && Screen==EScreen::Drive && Count<=0 && Tape&&!FinalTiming()){RecordStep();GhostTick(Delta);}
    if(!Race&&Screen==EScreen::Drive) {
        NavTick();
        if(IslandTool&&IslandTool->Recording)IslandTool->PreviewDrive(*this);
    }
    Traffic(Screen==EScreen::Drive?Delta:0);
    GalleryTick(Delta);
    Animate(Delta);
    if(Bench) TestTick(Dt);
}
void FSession::TestTick(float Dt) {
    ++TestFrame;
#if !UE_BUILD_SHIPPING
    // Only a paired test can hand off its private code, without logging it or
    // passing it on the command line. The normal game never persists a code.
    if(!TestCodePath.IsEmpty()&&TestFrame%6==0){
        if(Hosting&&RoomCode.Len()==8){
            FFileHelper::SaveStringToFile(RoomCode,*TestCodePath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            TestCodePath.Reset();
        }else if(!Online&&!JoinCode.IsEmpty()){
            FString Key;
            if(FPaths::FileExists(TestCodePath)&&FFileHelper::LoadFileToString(Key,*TestCodePath)&&CleanCode(Key).Len()==8){
                TestCodePath.Reset();StartRoom(Key);
            }
        }
    }
#endif
    if((SkyCycle()||Forecast()||Test==TEXT("playback"))&&int(Total/4)!=ClimateLog){
        ClimateLog=int(Total/4);
        UE_LOG(LogTemp,Display,TEXT("OD_CLIMATE t=%.2f age=%.2f sky=%.4f rain=%.3f road=%.3f lights=%d"),Total,Climate.Age,Climate.Hour,Climate.Rain,Rules.Wet,Climate.Lamps());
    }
    if(!Online&&Bench&&RoomSearch&&!LocalRooms.IsEmpty()&&FParse::Param(FCommandLine::Get(),TEXT("ODListen"))) {
        SelectRoom();Typing=false;NetStart(false);
    }
    if((Test==TEXT("foot")||Test==TEXT("footarmed")||Test==TEXT("footloop")||Test==TEXT("swim"))&&TestFrame%15==0) {
        const auto& P=Me().Foot;
        UE_LOG(LogTemp,Display,TEXT("OD_FOOT t=%.2f active=%d swim=%d grounded=%d sprint=%d energy=%.2f pos=%s speed=%.2f parked=%.2f"),
            Total,P.Active,P.Swimming,P.Grounded,P.Sprint,P.Stamina,*P.Pos.ToCompactString(),P.Vel.Size(),Me().S.Speed);
    }
    if(Tow&&TestFrame%30==0&&(Test==TEXT("hitch")||Test==TEXT("winch")||(Route.Tag==TEXT("haul")&&TestFrame%120==0))) {
        const auto Hauling=Tow->Capture();
        const auto& Load=Hauling.Unit[Test==TEXT("hitch")?1:Test==TEXT("winch")?3:
            Test==TEXT("pairhaul")?FMath::Max(0,Me().NetSlot):0];
        UE_LOG(LogTemp,Display,TEXT("OD_CARGO t=%.2f rig=%.2f,%.2f trailer=%.2f,%.2f,%.2f type=%d driver=%d tension=%d gear=%d"),
            Total,Me().S.Pos.X,Me().S.Pos.Y,Load.X,Load.Y,Load.Z,Load.Type,Load.Driver,Load.Tension,Load.Gear);
    }
    if(Test==TEXT("auto")&&Opt.Telemetry&&TestFrame%45==0) {
        const auto& S=Me().S;
        UE_LOG(LogTemp,Display,TEXT("OD_GROUND speed=%.2f ground=%d surface=%d roughness=%.3f displacement=%.1f,%.1f,%.1f,%.1f"),
            S.Speed,int(S.Grounded),int(S.Surface),S.Roughness,1000*S.Wheels[0].Rut,1000*S.Wheels[1].Rut,1000*S.Wheels[2].Rut,1000*S.Wheels[3].Rut);
    }
    if(Test==TEXT("trick")&&TestFrame%3==0) {
        const auto& S=Me().S;const auto& T=Me().Tricks;
        UE_LOG(LogTemp,Display,TEXT("OD_AIR t=%.3f pos=%s vel=%s jump=%.3f air=%.3f guide=%.2f left=%.3f surface=%d ground=%d tilt=%.1f slip=%.1f impact=%.2f land=%d"),
            Total,*S.Pos.ToCompactString(),*S.Vel.ToCompactString(),S.JumpTime,S.AirTime,S.Guide,S.TrickLeft,int(S.Surface),S.Grounded,T.Tilt,T.Slip,T.Impact,T.Landing);
    }
    if(!Headless&&Total>1.5f&&Dt>0)BenchFrames.Add(1000.f*Dt);
#if !UE_BUILD_SHIPPING
    if(Test==TEXT("reversecheck")) {
        auto Hold=[&](FKey K){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
        };
        if(TestFrame==4)Hold(EKeys::S);
        if(Total>1.&&!PC->IsInputKeyDown(EKeys::A))Hold(EKeys::A);
        if(TestFrame%19==0) {
            const auto& S=Me().S;
            UE_LOG(LogTemp,Display,TEXT("OD_REVERSE t=%.2f gear=%d turn=%.3f x=%.2f y=%.2f yaw=%.2f"),Total,S.Gear,Me().Input.Turn,S.Pos.X,S.Pos.Y,S.Rot.Rotator().Yaw);
        }
    }
    if(Test==TEXT("shifting")) {
        auto Press=[&](FKey K,bool Down){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,
                Down?IE_Pressed:IE_Released,Down?1.f:0.f,false,FPlatformTime::Cycles64()));
        };
        auto& S=Me().S;
        if(TestFrame==4)Press(EKeys::W,true);
        if(Total>5.8&&Total<5.93&&S.Gear>1)Press(EKeys::Q,true);
        else if(PC->IsInputKeyDown(EKeys::Q))Press(EKeys::Q,false);
        if(PC->IsInputKeyDown(EKeys::E))Press(EKeys::E,false);
        else if(S.Gear<Me().V.Gears&&S.Rpm>=Me().V.Redline*.89f&&S.Clutch>.94f&&S.ShiftTime<=0&&S.ShiftHeld==0)Press(EKeys::E,true);
        if(TestFrame%28==0)UE_LOG(LogTemp,Display,TEXT("OD_GEAR t=%.2f manual=%d gear=%d clutch=%.2f rpm=%.0f speed=%.1f denied=%.2f"),Total,S.Manual,S.Gear,S.Clutch,S.Rpm,S.Speed,S.ShiftDenied);
    }
    if(Test==TEXT("capture")&&IslandTool&&IslandTool->Recording&&Total>12.5f) {
        IslandTool->EndDrive(*this,false);
        UE_LOG(LogTemp,Display,TEXT("OD_CAPTURE markers=%d distance=%.1f end=%s"),Draft.Markers.Num(),Study.Length,*Draft.Markers.Last().P.ToCompactString());
        if(Headless){IslandTool->Test(*this);Test=TEXT("auto");}
    }
    if(Test==TEXT("shiftfree")) {
        if(TestFrame==49)TransformHere(Id(TEXT("shrike")));
        if(TestFrame==88)TransformHere(Id(TEXT("vesper")));
        if(TestFrame==128)TransformHere(Id(TEXT("vacua")));
    }
    if(Test==TEXT("roomkeys")) {
        const FKey Keys[]={EKeys::Down,EKeys::Enter,EKeys::M,EKeys::Four,EKeys::Five,EKeys::K,
                          EKeys::A,EKeys::S,EKeys::D,EKeys::E,EKeys::BackSpace,EKeys::F,EKeys::Enter};
        const int I=TestFrame/5-1,Stage=TestFrame%5;
        if(I>=0&&I<UE_ARRAY_COUNT(Keys)&&(Stage==0||Stage==2))
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Keys[I],
                Stage==0?IE_Pressed:IE_Released,Stage==0?1.f:0.f,false,FPlatformTime::Cycles64()));
        if(TestFrame==64)UE_LOG(LogTemp,Display,TEXT("OD_CODE input=%d"),Typing&&FieldValue==TEXT("M45KASDF"));
    }
    if(Test==TEXT("search")) {
        const FKey Sequence[]={EKeys::Tab,EKeys::V,EKeys::E,EKeys::S,EKeys::P,EKeys::E,EKeys::R,EKeys::Enter};
        const int I=TestFrame/5-1,Stage=TestFrame%5;
        if(I>=0&&I<UE_ARRAY_COUNT(Sequence)&&(Stage==0||Stage==2))
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Sequence[I],
                Stage==0?IE_Pressed:IE_Released,Stage==0?1.f:0.f,false,FPlatformTime::Cycles64()));
        if(TestFrame==48){
            for(int N:Choices)if(Library.Events.IsValidIndex(N))UE_LOG(LogTemp,Display,TEXT("OD_SEARCH query=%s choice=%d title=%s"),*SearchText,N,*Library.Events[N].Title);
        }
    }
    if(Test==TEXT("mapkeys")) {
        const FKey Sequence[]={EKeys::RightBracket,EKeys::C,EKeys::V,EKeys::Z,EKeys::Y,EKeys::Z,EKeys::V,EKeys::Tab,
            EKeys::V,EKeys::E,EKeys::S,EKeys::P,EKeys::E,EKeys::R,EKeys::Enter,EKeys::Enter,EKeys::Gamepad_DPad_Down};
        const int I=TestFrame/6-1,P=TestFrame%6;
        if(I>=0&&I<UE_ARRAY_COUNT(Sequence)&&(P==0||P==3)){
            auto Send=[&](FKey Key){PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
                 P==0?IE_Pressed:IE_Released,P==0?1.f:0.f,false,FPlatformTime::Cycles64()));};
            if(I>=1&&I<=5)Send(EKeys::LeftControl);
            Send(Sequence[I]);
            if(P==3&&Draft.Markers.IsValidIndex(Edit))UE_LOG(LogTemp,Display,TEXT("OD_MAPKEY key=%s row=%d edit=%d count=%d picker=%d query=%s vehicle=%s pad=%d"),
                *Sequence[I].ToString(),Cursor,Edit,Draft.Markers.Num(),Chart().VehicleMenu,*Chart().Query,*Draft.Markers[Edit].Change,OnPad);
        }
    }
    if(Test==TEXT("draft")) {
        const FKey Sequence[]={EKeys::R,EKeys::U,EKeys::N,EKeys::SpaceBar,EKeys::One,EKeys::Enter};
        const int I=TestFrame/6-1,Phase0=TestFrame%6;
        if(I>=0&&I<UE_ARRAY_COUNT(Sequence)&&(Phase0==0||Phase0==3)){
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Sequence[I],
                Phase0==0?IE_Pressed:IE_Released,Phase0==0?1.f:0.f,false,FPlatformTime::Cycles64()));
        }
        if(TestFrame==54) {
            WorkshopAction(36,1,true);
            const bool Saved=SaveLayout();
            WorkshopAction(37,1,true);WorkshopAction(13,1,true);
            UE_LOG(LogTemp,Display,TEXT("OD_DRAFT saved=%d title=%s rule=%s file=%s closed=%d entries=%d"),Saved,*Draft.Title,ModeName(Draft.Mode),*SlotTitle(),Study.Closed,Library.Events.Num()-BuiltInEvents);
        }
    }
    if(Test==TEXT("controls")) {
        // Send discrete press and release events through the same UE controller
        // as a keyboard and gamepad. Holds span several input polling frames.
        const FKey Sequence[]={EKeys::Down,EKeys::Gamepad_DPad_Down,EKeys::Enter,
            EKeys::D,EKeys::F,EKeys::Gamepad_FaceButton_Right,EKeys::Up,EKeys::Enter,
            EKeys::Gamepad_RightShoulder,EKeys::Gamepad_FaceButton_Bottom,EKeys::Enter,EKeys::W};
        const int I=TestFrame/6-1;
        const int Phase0=TestFrame%6;
        if(I>=0&&I<UE_ARRAY_COUNT(Sequence)&&(Phase0==0||Phase0==3)) {
            const FKey Key=Sequence[I];
            if(Phase0==0||Key!=EKeys::W) {
                PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),Key,
                    Phase0==0?IE_Pressed:IE_Released,Phase0==0?1.f:0.f,false,FPlatformTime::Cycles64()));
            }
            if(Phase0==3)UE_LOG(LogTemp,Display,TEXT("OD_CONTROL key=%s screen=%d row=%d event=%d stars=%d gas=%.0f"),
                *Key.ToString(),int(Screen),Cursor,Event,Favorites.Num(),Me().Input.Gas);
        }
    }
#endif
    if(Test==TEXT("film")&&Finished&&Screen==EScreen::Results)Review(true);
    if((Test==TEXT("film")||Test==TEXT("playback"))&&Screen==EScreen::Replay&&TestFrame%90==0)UE_LOG(LogTemp,Display,TEXT("OD_FILM time=%.2f car=%s gear=%d surface=%d grounded=%d speed=%.2f tiles=%d damage=%.3f fl=%.3f fr=%.3f rl=%.3f rr=%.3f"),FilmHead,*Me().V.Id,Me().S.Gear,int(Me().S.Surface),int(Me().S.Grounded),Me().S.Speed,Route.Tiles.Num(),Me().S.Damage,Me().S.CornerDamage[0],Me().S.CornerDamage[1],Me().S.CornerDamage[2],Me().S.CornerDamage[3]);
    if(Online&&Test==TEXT("pairhaul")&&Hosting&&!Race&&NetSize()>1&&Total>4.f) {
        Selected=Id(TEXT("cardinal"));Opt.Bots=3;BeginRace(216);
    }
    if(Online&&Test==TEXT("pairbank")&&Hosting&&!Race&&NetSize()>1&&Total>4.f){
        Selected=Id(TEXT("panache"));Opt.Bots=0;BeginRace(189);
    }
    if(Online&&Test==TEXT("pairstyle")&&Hosting&&!Race&&NetSize()>1&&Total>4.f){
        Selected=Id(TEXT("savant"));Opt.Bots=2;BeginRace(176);
    }
    if(Online&&Test==TEXT("pairstyle")&&Finished&&TestFrame%180==0) {
        for(auto& R:Racers)UE_LOG(LogTemp,Display,TEXT("OD_STYLE_SYNC slot=%d score=%.0f time=%.3f rank=%d"),R.NetSlot,Score(R),R.Time,Me().Place);
    }
    if(Online&&(TestFrame==400||TestFrame==1450)&&FParse::Param(FCommandLine::Get(),TEXT("ODGarage"))) {
        for(const auto& Entrant:Racers)if(Entrant.NetSlot>=0) {
            const auto& Tune=Entrant.Appearance;
            const auto& Base=Fleet[Id(Entrant.V.Id)];
            UE_LOG(LogTemp,Display,TEXT("OD_BUILD seat=%d race=%d car=%s number=%d paint=%d livery=%d motor=%d ride=%d aero=%d bumper=%d suit=%d kw=%.2f base=%.2f"),
                Entrant.NetSlot,Race,*Entrant.V.Id,Tune.RaceNo,Tune.Paint,Tune.Livery,Tune.Motor,Tune.Ride,Tune.Fine[11],Tune.Bumper,Tune.Outfit,Entrant.V.Power,Base.Power);
        }
    }
    if(Online&&Test==TEXT("paircup")&&NetSize()>TestPeers) {
        if(Hosting&&Total>3.f&&!League.Active()){
            Opt.Bots=TestBots;Opt.Laps=1;
            League.Start(*this,0);StageRace();
        }
        if(!Hosting&&Lobby.Open)Lobby.Seats[Lobby.Local].Ready=1;
        if(Hosting&&Lobby.Open) {
            bool All=true;
            for(int I=1;I<NetSize();++I)All&=Lobby.Seats[I].Ready!=0;
            if(All&&Total>TestNextCup+.8)StageClose(true);
        }
        if(League.Table.Awarded) {
            if(TestNextCup==0)TestNextCup=Total+1.2;
            if(League.Final(*this))TestTime=FMath::Min(float(TestTime),float(TestNextCup+int(Hosting)));
            else if(Hosting&&Total>TestNextCup){League.Next(*this);TestNextCup=0;}
        }else if(!Hosting)TestNextCup=0;
    }
    if(Online&&Test==TEXT("pairlong")&&NetSize()>TestPeers) {
        if(Hosting&&!Race&&Total>3.5f){Selected=Id(TEXT("apex"));Opt.Bots=TestBots;DurationChoice=5;BeginRace(324);}
        if(Race&&TestFrame%90==0) {
            UE_LOG(LogTemp,Display,TEXT("OD_CROSS grid=%d legs=%d field=%d next=%d heading=%.1f"),Me().Team,Route.Legs(),Racers.Num(),Me().Next,Me().S.Rot.GetForwardVector().X);
        }
    }
    if(Online&&Test==TEXT("pairpace")&&NetSize()>TestPeers) {
        if(Hosting&&!Race&&Total>4.f&&!Lobby.Open) {
            Event=318;SetupVehicle=Id(TEXT("laurel"));StartChoice=1;Opt.Bots=TestBots;Opt.Laps=2;StageRace();
        }
        if(!Hosting&&Lobby.Open){
            auto& Player=Lobby.Seats[Lobby.Local];
            Player.Vehicle=Id(TEXT("coronet"));Player.Ready=1;
        }
        if(Hosting&&Lobby.Open&&Total>5.f) {
            bool Ready=true;
            for(int I=1;I<NetSize();++I)Ready&=Lobby.Seats[I].Ready!=0;
            if(Ready)StageClose(true);
        }
        if(Race&&Elapsed>8.f&&TestNextCup==0){
            TestNextCup=Total;
            for(auto& Guest:Racers)if(Guest.NetSlot>=0)
                UE_LOG(LogTemp,Display,TEXT("OD_PACE slot=%d roll=%d car=%s speed=%.1f gate=%d penalty=%.1f"),Guest.NetSlot,Rolling(),*Guest.V.Id,Guest.S.Speed,Guest.Next,Guest.Penalty);
        }
    }
    if(Online&&Test==TEXT("pairpit")&&NetSize()>TestPeers){
        if(!Race) {
            if(Hosting&&Total>3.f&&!Lobby.Open){
                Event=306;StartingSet=2;SetupVehicle=Id(TEXT("arrow"));Opt.Bots=TestBots;Opt.Laps=1;
                Opt.Forecast=2;Opt.Cycle=4;Opt.Hour=1;StageRace();
            }
            if(!Hosting&&Lobby.Open) {
                auto& Seat=Lobby.Seats[Lobby.Local];Seat.Tyre=1;Seat.Ready=1;
            }
            if(Hosting&&Total>4.f&&Lobby.Open&&Lobby.Seats[1].Ready)StageClose(true);
        } else {
            if(TestFrame%240==0) {
                const auto& Guest=Racers[Hosting?1:0];
                UE_LOG(LogTemp,Display,TEXT("OD_QUEUE slot=%d x=%.2f y=%.2f v=%.1f g=%d asked=%d set=%d next=%d wheel=%.2f"),Guest.NetSlot,Guest.S.Pos.X,Guest.S.Pos.Y,Guest.S.Speed,Guest.Next,Guest.Stint.Request,Guest.S.Tyres.Compound,Guest.Stint.Choice,Guest.Input.Turn);
            }
            if(Count>0&&Me().Stint.Choice==FStint::Auto) {
                PitCall(true,-1);
                if(!Hosting)PitCall(true,-1);
            }
            if(Finished&&TestNextCup==0){
                TestNextCup=Total;
                for(auto& Entry:Racers)if(Entry.NetSlot>=0)UE_LOG(LogTemp,Display,TEXT("OD_STOPS_SYNC slot=%d set=%d count=%d time=%.2f"),Entry.NetSlot,Entry.S.Tyres.Compound,Entry.Stint.Stops,Entry.Time);
            }
        }
    }
    if(Online&&Test==TEXT("pairdrift")) {
        if(Hosting&&!Race&&Total>3.5f&&NetSize()>1){Selected=Id(TEXT("crosstalk"));Opt.Bots=4;Opt.Laps=1;BeginRace(260);}
        if(Finished&&TestNextCup==0) {
            TestNextCup=Total+2.;
            TestTime=FMath::Min(float(TestTime),float(TestNextCup+int(Hosting)));
            for(const auto& Entry:Racers)if(Entry.NetSlot>=0)
                UE_LOG(LogTemp,Display,TEXT("OD_DRIFT_SYNC slot=%d pts=%.0f best=%d clips=%d"),Entry.NetSlot,Score(Entry),int(Entry.Drift.Best),Entry.Drift.Clips);
        }
    }
    if(Online&&Test==TEXT("pairgap")&&NetSize()>TestPeers) {
        if(!Race) {
            if(Hosting&&Total>3.f&&!Lobby.Open){Event=278;SetupVehicle=Id(TEXT("rift"));Opt.Bots=TestBots;StageRace();}
            if(!Hosting&&Lobby.Open){Lobby.Seats[Lobby.Local].Vehicle=Id(TEXT("rift"));Lobby.Seats[Lobby.Local].Ready=true;}
            if(Hosting&&Lobby.Open&&Total>4.f&&Lobby.Seats[1].Ready)StageClose(true);
        } else if(Finished&&!TestNextCup) {
            TestNextCup=Total;
            for(auto& R:Racers)UE_LOG(LogTemp,Display,TEXT("OD_GAP_SYNC slot=%d side=%d won=%d time=%.3f hold=%.2f"),R.NetSlot,R.Team,R.Done,R.Time,R.Award);
        }
    }
    if(Online&&Test==TEXT("pairgrid")&&!Race&&NetSize()>TestPeers) {
        if(Hosting&&Total>4.f&&!Lobby.Open){Event=8;SetupVehicle=Id(TEXT("apex"));Opt.Bots=TestBots;StageRace();}
        if(!Hosting&&Lobby.Open){Lobby.Seats[Lobby.Local].Vehicle=Id(TEXT("volt"));Lobby.Seats[Lobby.Local].Ready=true;}
        if(Hosting&&Lobby.Open&&Total>5.f) {
            bool Ready=true;
            for(int I=1;I<NetSize();++I)Ready&=Lobby.Seats[I].Ready!=0;
            if(Ready)StageClose(true);
        }
    }
    if(Online&&Test==TEXT("pairhunt")&&!Race&&NetSize()>1) {
        if(Hosting&&Total>3.f&&!Lobby.Open){Event=147;SetupVehicle=Id(TEXT("saber"));Opt.Bots=2;Lobby.Runner=0;StageRace();StageAction(2,true);}
        if(!Hosting&&Lobby.Open&&Lobby.Runner==Lobby.Local){auto& Seat=Lobby.Seats[Lobby.Local];Seat.Vehicle=Id(TEXT("hanko"));Seat.Ready=1;}
        if(Hosting&&Lobby.Open&&Lobby.Seats[1].Ready&&Total>4.f)StageClose(true);
    }
    if(Hunt.Active&&Test==TEXT("pairhunt")&&TestFrame%360==0) {
        UE_LOG(LogTemp,Display,TEXT("OD_INTERCEPT_SYNC role=%s t=%.3f capture=%.3f pulse=%.3f jam=%.3f"),Hunt.Target?TEXT("patrol"):TEXT("runner"),Elapsed,Hunt.Heat,Hunt.Pulse,Hunt.Escape);
    }
    if(Online&&Test==TEXT("pairrelay")&&!Race&&NetSize()>1) {
        if(Hosting&&Total>3.5f&&!Lobby.Open){Event=144;SetupVehicle=Id(TEXT("apex"));Opt.Bots=2;StageRace();}
        if(!Hosting&&Lobby.Open){auto& Seat=Lobby.Seats[Lobby.Local];Seat.Vehicle=Id(TEXT("volt"));Seat.Side=0;Seat.Ready=1;}
        if(Hosting&&Lobby.Open&&Lobby.Seats[1].Ready&&Total>4.5f)StageClose(true);
    }
    if(Online&&Hosting&&!Race&&NetSize()>1&&Total>4.f&&Test==TEXT("pairarena")){Selected=Id(TEXT("volt"));Opt.Bots=0;BeginRace(137);}
    if(Arena&&Test==TEXT("pairarena")&&TestFrame%240==0) {
        auto P=Arena->Ball-Arena->Origin;
        UE_LOG(LogTemp,Display,TEXT("OD_SPORT_SYNC role=%s t=%.3f ball=%.2f/%.2f score=%d/%d"),Hosting?TEXT("host"):TEXT("guest"),Elapsed,P.X,P.Y,Arena->Goals[0],Arena->Goals[1]);
    }
    if(Online&&Hosting&&!Race&&NetSize()>TestPeers&&Total>4.f&&(Test==TEXT("pairarmed")||Test==TEXT("pair"))) {
        int32 Course=8;
        const bool Stunt=FParse::Value(FCommandLine::Get(),TEXT("ODStunt="),Course);
        Selected=0;
        Opt.Bots=Stunt?TestBots:Test==TEXT("pairarmed")?2:1;
        BeginRace(Course);
    }
    if(Online&&!Race&&NetSize()>1&&Test==TEXT("paircustom")) {
        if(Hosting&&Total>3.5f&&!Lobby.Open){
            Opt.Bots=1;Opt.Damage=true;Draft.Title=TEXT("Overnight Express");
            if(Draft.Parts.Num()){
                auto& Style=Draft.Parts[0].Style;
                Style.Material=3;Style.Neon=6;Style.Edge=3;Style.Gravity=80;Style.Magnet=70;
            }
            ShareRoute(Draft.ToJson());StageRace();
        }
        if(!Hosting&&Lobby.Open){auto& Seat=Lobby.Seats[Lobby.Local];Seat.Vehicle=Id(TEXT("volt"));Seat.Ready=1;}
        if(Hosting&&Lobby.Open&&Lobby.Seats[1].Ready&&Total>4.5f)StageClose(true);
    }
    if(Online&&Race&&Test==TEXT("paircustom")&&Route.Tiles.Num()){
        for(auto& Member:Racers)if(Member.NetSlot==0){
            if(Hosting&&Count>2&&Member.S.Damage==0)
                Member.S.Impact(Member.V,FVector(Member.V.Wheelbase*.5,-Member.V.Width*.42,.2),.027f);
            if(Count>0&&Count<1.9f&&TestFrame%20==0){
                const auto& Style=Route.Tiles[0].Style;
                UE_LOG(LogTemp,Display,TEXT("OD_WIRE surface=%d lights=%d rails=%d gravity=%d magnet=%d fl=%.3f fr=%.3f start=%.2f"),
                    int(Style.Material),int(Style.Neon),int(Style.Edge),int(Style.Gravity),int(Style.Magnet),
                    Member.S.CornerDamage[0],Member.S.CornerDamage[1],Member.S.LaunchCharge);
            }
        }
    }
    if(!Shot.IsEmpty() && (Total>=TestTime-.48f||(FParse::Param(FCommandLine::Get(),TEXT("ODPitIn"))&&InStint()&&Me().Stint.Service>.43f)) && !Headless) {
        FScreenshotRequest::RequestScreenshot(Shot,false,false);
        Shot.Reset();
    }
    if(Total>TestTime || (Finished&&(Test==TEXT("auto")||Test==TEXT("quarry")||Test==TEXT("field")))) {
        if(Test==TEXT("towair"))UE_LOG(LogTemp,Display,TEXT("OD_WAKE_END active=%d wake=%.3f speed=%.3f travelled=%.3f"),Opt.Draft,Me().S.Wake,Me().S.Speed,Me().Distance);
        if(InStint()) {
            auto& P=Me().Stint;
            UE_LOG(LogTemp,Display,TEXT("OD_STOP_STATE phase=%d stops=%d life=%.3f tyre=%d service=%.3f"),P.Phase,P.Stops,Me().S.Tyres.Life(),Me().S.Tyres.Compound,P.Service);
        }
        if(Test==TEXT("trick")) {
            auto& T=Me().Tricks;
            UE_LOG(LogTemp,Display,TEXT("OD_TRICK score=%d turns=%d landing=%d roll=%.1f air=%.2f distance=%.1f"),T.Score,T.Completed,T.Landing,T.Roll,T.AirTime,T.Distance);
        }
        if(Test==TEXT("wreck")||Test==TEXT("crashtest")) {
            const FState& Car=Me().S;
            UE_LOG(LogTemp,Display,TEXT("OD_DAMAGE damage=%.3f power=%.3f corners=%.3f,%.3f,%.3f,%.3f flat=%.3f"),Car.Damage,Car.DriveHealth(Me().V),
                Car.CornerDamage[0],Car.CornerDamage[1],Car.CornerDamage[2],Car.CornerDamage[3],FMath::Max(Car.Puncture(1),Car.Puncture(2)));
            Menu(EScreen::Pause);Cursor=Rows.IndexOfByKey(FString(TEXT("Repair vehicle")));Action(0,true);
            UE_LOG(LogTemp,Display,TEXT("OD_REPAIRED damage=%.3f power=%.3f"),Car.Damage,Car.DriveHealth(Me().V));
        }
        if(BenchFrames.Num()>10) {
            BenchFrames.Sort();double Ms=0;
            for(float N:BenchFrames)Ms+=N;
            UE_LOG(LogTemp,Display,TEXT("OD_FRAME samples=%d average_fps=%.1f p50_ms=%.2f p95_ms=%.2f p99_ms=%.2f"),
                BenchFrames.Num(),1000*BenchFrames.Num()/Ms,BenchFrames[BenchFrames.Num()/2],BenchFrames[BenchFrames.Num()*95/100],BenchFrames[BenchFrames.Num()*99/100]);
        }
        const auto& S=Me().S;
        UE_LOG(LogTemp,Display,TEXT("OD_TEST_DONE t=%.2f pos=%s speed=%.2f grounded=%d gate=%d/%d lap=%d done=%d penalty=%.1f fps=%.1f"),
            Total,*S.Pos.ToCompactString(),S.Speed,S.Grounded,Me().Next,Route.Gates.Num(),Me().Lap,Finished,Me().Penalty,1000.f/FMath::Max(.01f,FrameMs));
        if(Online)for(int I=0;I<Racers.Num();++I)UE_LOG(LogTemp,Display,TEXT("OD_LAN end slot=%d race=%d next=%d done=%d speed=%.2f x=%.2f vehicle=%s time=%.3f"),Racers[I].NetSlot,Event,Racers[I].Next,Racers[I].Done,Racers[I].S.Speed,Racers[I].S.Pos.X,*Racers[I].V.Id,Racers[I].Time);
        FPlatformMisc::RequestExit(false);
    }
}
}
