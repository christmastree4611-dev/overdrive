#include "Session.h"
#include "DriveTow.h"
#include "GameFramework/PlayerController.h"
#include "OverdriveGame.h"

namespace OD {
bool FSession::Allowed(const FSpec& V,const FCourse& C) const {
    if(C.Cycling()&&!V.Pedals())return false;
    if((C.Tag==TEXT("historic")||C.Tag==TEXT("classic"))&&V.RaceClass!=FName(TEXT("Historic")))return false;
    if(C.HasPits()&&(!V.HasTyres()||V.Kind!=EKind::Car||V.Width>2.9f||V.Length>7.f))return false;
    if(C.Tag==TEXT("harvest"))return V.Id==C.Vehicle;
    if(C.Tag==TEXT("skyseed")&&V.Id!=TEXT("willow")&&V.Id!=TEXT("wisp"))return false;
    if(C.Tag==TEXT("quarry")&&V.Id!=TEXT("ore")&&V.Id!=TEXT("inchworm")&&V.Id!=TEXT("trowel")&&V.Id!=TEXT("quarry"))return false;
    if(C.Tag==TEXT("haul")&&!FTowWorld::Tractor(V))return false;
    if(C.Tag==TEXT("landing")&&((V.Kind!=EKind::Car&&V.Kind!=EKind::Bike&&V.Kind!=EKind::Amphibian)||V.Width>3.3f))return false;
    if(C.Tag==TEXT("pads")&&(V.Kind!=EKind::Heli||V.Ability==TEXT("jetpack")||V.Ability==TEXT("airship")))return false;
    if(C.Tag==TEXT("sector")&&V.Kind!=EKind::Bike&&V.Kind!=EKind::Car&&V.Kind!=EKind::Amphibian)return false;
    if(C.Tag==TEXT("airshow")&&V.Kind!=EKind::Plane&&V.Kind!=EKind::Jet)return false;
    if(C.Rival)return V.Id==C.Vehicle||V.Id==C.Rival->Vehicle;
    if(C.Mode==EMode::Intercept&&(V.Length>10||V.Width>3.4f||V.Kind==EKind::Sub))return false;
    if(C.Mode==EMode::Relay&&(V.Width>2.75f||V.Length>7.5f||V.Kind==EKind::Hover))return false;
    if(IsArena(C.Mode)&&(V.Kind!=EKind::Car&&V.Kind!=EKind::Bike))return false;
    const auto& Starter=Fleet[Id(C.Vehicle)];
    if(V.Air()!=Starter.Air()||V.Sea()!=Starter.Sea())return false;
    if((VehicleRule==1||C.Mode==EMode::Mixed)&&V.Id!=Starter.Id)return false;
    if(VehicleRule==3&&!SameClass(V,Starter))return false;
    if(VehicleRule==4&&FMath::Abs(V.TopSpeed-Starter.TopSpeed)>Starter.TopSpeed*.12f)return false;
    if(C.StuntRoad()&&V.Kind==EKind::Hover)return false;
    return true;
}
// A received layout lives in one transient library slot. Local Workshop
// slots and the in-progress draft are never replaced by a network peer.
int32 FSession::CacheSessionRoute(const FCourse& C) {
    if(SharedEvent>=BuiltInEvents&&Library.Events.IsValidIndex(SharedEvent))
        Library.Events[SharedEvent]=C;
    else SharedEvent=Library.Events.Add(C);
    return SharedEvent;
}
void FSession::ShareRoute(const FString& Source) {
    if(!Hosting)return;
    if(FTCHARToUTF8(*Source).Length()>88000){Notify(TEXT("Shared tracks must fit in 88 KB"));return;}
    FCourse Share;
    if(!ExternalCourse(Source,Share)){Notify(TEXT("Check the layout before sharing"));return;}
    StartEventSetup(CacheSessionRoute(Share));
}
void FSession::StageRace() {
    if(!Hosting||Race||!Library.Events.IsValidIndex(Event))return;
    const auto& C=Library.Events[Event];
    if(Event>=BuiltInEvents&&(C.External.IsEmpty()||FTCHARToUTF8(*C.External).Length()>88000)) {
        Notify(TEXT("Shared tracks must fit in 88 KB"));return;
    }
    if(C.SoloJob()){Notify(TEXT("This job is for one driver"));return;}
    if(C.Tag==TEXT("haul")&&NetSize()>HaulCapacity){Notify(TEXT("Freight races support up to five trucks"));return;}
    Lobby.Init(Event,SetupVehicle);Lobby.Local=0;Lobby.Seats[0].Tyre=StartingSet;
    if(Library.Events[Event].Mode==EMode::Intercept)Lobby.Runner=FMath::Clamp(Lobby.Runner,0,FMath::Max(1,NetSize()-1+(Opt.Bots>0)));
    NetGrid();Menu(EScreen::Staging);
    UE_LOG(LogTemp,Display,TEXT("OD_LOBBY host event=%d drivers=%d"),Event,NetSize());
}
void FSession::StageRows() {
    if(!Lobby.Open||!Library.Events.IsValidIndex(Lobby.Course))return;
    auto& Seat=Lobby.Seats[Lobby.Local];
    const auto& RaceInfo=Library.Events[Lobby.Course];
    auto Add=[&](FString K,FString V=FString()){Rows.Add(K);Values.Add(V);};
    int CountReady=0;
    for(int I=0;I<NetSize();++I)CountReady+=Lobby.Seats[I].Ready;
    Add(Hosting?TEXT("Start grid"):Seat.Ready?TEXT("Cancel ready"):TEXT("Ready"),FString::Printf(TEXT("%d / %d"),CountReady,NetSize()));
    Add(TEXT("Vehicle"),RaceInfo.Mode==EMode::Pursuit&&!Hosting?TEXT("Interceptor"):Fleet[Seat.Vehicle].Name);
    if(RaceInfo.Mode==EMode::Teams||RaceInfo.Mode==EMode::Football||RaceInfo.Mode==EMode::Relay)Add(TEXT("Team"),Seat.Side?TEXT("Ember"):TEXT("Lagoon"));
    if(RaceInfo.HasPits())Add(TEXT("Starting tyres"),FStint::Name(Seat.Tyre));
    if(RaceInfo.Mode==EMode::Intercept) {
        if(Hosting)Add(TEXT("Runner"),Lobby.Runner==0?FString(TEXT("Host")):Lobby.Runner>=NetSize()?FString(TEXT("AI")):SeatName(Lobby.Runner));
        else Add(TEXT("Your role"),Lobby.Local==Lobby.Runner?TEXT("Runner"):TEXT("Patrol"));
    }
    Add(Hosting?(League.Locked()?TEXT("End series"):TEXT("Cancel race")):TEXT("Disconnect"));
}
void FSession::StageAction(int Index,bool Accept) {
    if(!Lobby.Open||!Library.Events.IsValidIndex(Lobby.Course))return;
    auto& Seat=Lobby.Seats[Lobby.Local];
    if(auto Other=Library.Events[Lobby.Course].Rival;Other&&Index==1) {
        Seat.Vehicle=Id(Fleet[Seat.Vehicle].Id==Other->Vehicle?Library.Events[Lobby.Course].Vehicle:Other->Vehicle);
        Seat.Ready=Hosting;Refresh();return;
    }
    if(Index==0&&Accept) {
        if(Hosting)StageClose(true);
        else {Seat.Ready=!Seat.Ready;Refresh();}
    } else if(Index==1&&Accept) {
        if(!Hosting&&Library.Events[Lobby.Course].Mode==EMode::Pursuit){Notify(TEXT("Interceptors are assigned by role"));return;}
        Event=Lobby.Course;
        Picking=true;Menu(EScreen::Fleet);Cursor=FMath::Max(0,Choices.IndexOfByKey(Seat.Vehicle));PreviewVehicle();
    } else if(Index==Rows.Num()-1&&Accept) {
        if(Hosting)StageClose(false);else {NetStop();FreeDrive();Notify(TEXT("Disconnected"));}
    } else if(Index==2&&Library.Events[Lobby.Course].Mode==EMode::Intercept) {
        if(!Hosting){Notify(TEXT("The host assigns the runner"));return;}
        const int ChoicesCount=FMath::Clamp(NetSize()+(Opt.Bots>0),2,16);
        Lobby.Runner=(Lobby.Runner+1)%ChoicesCount;
        Refresh();
    } else if(Index==2&&Library.Events[Lobby.Course].HasPits()){
        Seat.Tyre=(Seat.Tyre+1)%5;Seat.Ready=Hosting;StartingSet=Seat.Tyre;Refresh();
    } else if(Index==2&&Rows.Num()==4) {
        Seat.Side=1-Seat.Side;Seat.Ready=Hosting;Refresh();
    }
}
void FSession::StageClose(bool Launch) {
    if(!Hosting) {
        Lobby.Seats[Lobby.Local].Ready=false;
        Refresh();Notify(TEXT("Waiting for the host   /   Use Disconnect to leave"));
        return;
    }
    if(!Lobby.Open)return;
    if(Launch)for(int I=1;I<NetSize();++I)if(!Lobby.Seats[I].Ready) {
        Notify(TEXT("Waiting for ")+SeatName(I)+TEXT(" to get ready"));return;
    }
    if(Launch&&Library.Events[Lobby.Course].Rival&&NetSize()>1&&(!Opt.Bots||NetSize()==16)) {
        bool Both=false;
        for(int I=1;I<NetSize();++I)Both|=Lobby.Seats[0].Vehicle!=Lobby.Seats[I].Vehicle;
        if(!Both){Notify(TEXT("Choose at least one driver for each route"));return;}
    }
    Lobby.Open=false;Lobby.Assigned=Launch;
    if(!Launch) {
        if(League.Locked()){FreeDrive();Menu(EScreen::Network);return;}
        NetGrid();Menu(EScreen::Setup);return;
    }
    Selected=Lobby.Seats[0].Vehicle;
    for(int I=0;I<NetSize();++I) {
        const auto& Seat=Lobby.Seats[I];
        UE_LOG(LogTemp,Display,TEXT("OD_LOBBY start slot=%d car=%s ready=%d team=%d"),I,*Fleet[Seat.Vehicle].Id,Seat.Ready,Seat.Side);
    }
    BeginRace(Lobby.Course);
}
void FSession::SpectateTick() {
    if(!Online||!Race||!Finished||Racers.Num()<2){Menu(EScreen::Results);return;}
    auto Press=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(Press(EKeys::Escape)||Press(EKeys::Gamepad_FaceButton_Right)||Press(EKeys::RightMouseButton)){
        Racers[ViewSeat()].Art.SetCockpit(false);
        Watch=0;Menu(EScreen::Results);return;
    }
    int Step=(Press(EKeys::D)||Press(EKeys::Right)||Press(EKeys::Gamepad_RightShoulder))-
        (Press(EKeys::A)||Press(EKeys::Left)||Press(EKeys::Gamepad_LeftShoulder));
    if(Step) {
        Racers[ViewSeat()].Art.SetCockpit(false);
        Watch=1+(Watch-1+Step+Racers.Num()-1)%(Racers.Num()-1);
        Cut=true;
    }
    if(Press(EKeys::C)||Press(EKeys::Gamepad_Special_Left)){Opt.Camera=(Opt.Camera+1)%5;Cut=true;}
}
}
