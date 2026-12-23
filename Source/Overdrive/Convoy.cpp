#include "Session.h"
#include "PrivateLink.h"
#include "HAL/PlatformApplicationMisc.h"
#include "CargoFrame.h"
#include "SessionDirectory.h"
#include "RiderFrame.h"
#include "RoomMenu.h"
#include "Arena.h"
#include "Combat.h"
#include "OverdriveGame.h"
#include "Common/UdpSocketBuilder.h"
#include "GameFramework/PlayerController.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "InputCoreTypes.h"

namespace OD {
namespace LinkWire {
void FGarageCard::Pack(int32 Car,FTuning Value) {
    auto List=Value.Fields();
    if(List.Num()!=UE_ARRAY_COUNT(Fields)) {Model=-1;return;}
    for(int I=0;I<List.Num();++I)Fields[I]=int8(*List[I]);
    Model=int16(Car);
}
bool FGarageCard::Unpack(FTuning& Out) const {
    if(Model<0)return false;
    FTuning New;
    auto List=New.Fields();
    if(List.Num()!=UE_ARRAY_COUNT(Fields))return false;
    for(int I=0;I<List.Num();++I) {
        const auto Range=FTuning::Limits(I);
        if(Fields[I]<Range.X||Fields[I]>Range.Y)return false;
        *List[I]=Fields[I];
    }
    Out=New;return true;
}
struct FGarageData {
    FGarageCard Card;
    FTuning Tune;
    bool Accept(const FGarageCard& Other) {
        if(Card.Same(Other)||!Other.Unpack(Tune))return false;
        Card=Other;return true;
    }
    void Select(int Car,const FTuning& T) {
        static_assert(sizeof(FTuning)==37*sizeof(int32));
        if(Card.Model==Car&&!FMemory::Memcmp(&Tune,&T,sizeof(Tune)))return;
        Card.Pack(Car,T);Tune=T;
    }
};
struct FHaulPacket {
    uint32 Magic=Version,Code=0,Identity=0,Epoch=0,Sequence=0;
    FHaulFrame Payload;
};
struct FActionBlock {
    uint32 Magic=Version,Code=0,Identity=0,Epoch=0;
    FCombatEffects Payload;
};
struct FBlueprintBlock {
    uint32 Magic=Version,Code=0,Identity=0,Epoch=0,Size=0,Index=0;
    uint8 Bytes[1024]{};
};
struct FInput {
    uint32 Magic=Version,Code=0,Identity=0,Counter=0,Epoch=0,Recover=0,Warp=0;
    int32 Car=0;
    float X=0,Y=0,Z=0,Yaw=0;
    int8 Pedals[6]={};
    uint8 Buttons=0,Last=0,Ready=0,Side=0;
    int16 Pick=0;
    FCombatCommand Weapon;
    FDriverLabel Alias;
    uint16 Latency=0;
    uint8 Lamps=0,Call=0,Tyre=FStint::Auto;
    FGarageCard Build;
};
struct FPose {
    float X=0,Y=0,Z=0,U=0,V=0,W=0,QX=0,QY=0,QZ=0,QW=1;
    float RPM=0,Boost=0,Damage=0,Distance=0,Time=0,Penalty=0,Steer=0,Lean=0,Deployed=0,Progress=0;
    float AX=0,AY=0,AZ=0,Trim=0,Rotor=0,Transition=0,GearDown=1;
    int16 Car=0,Next=1;
    uint8 Gear=0,Lap=1,Flags=0;
    uint8 Spare=0,Wake=0,Fuse=0,Wear[4]{},Launch=0,Bite=0;
    FStintFrame Rubber;
    FRiderFrame Rider;
    uint8 Returns=0,Hops=0,Manuals=0,Chain=0;
    FCombatPose Weapon;
};
struct FFrame {
    uint32 Magic=Version,Code=0,Identity=0,Counter=0,Epoch=0,Ack=0;
    float Count=0,Elapsed=0,Bridge=-1.f,Clock=0;
    int32 Race=-1;
    uint8 You=0,People=0,Total=0,First=0,Size=0;
    uint8 Hour=0,Wet=0,Laps=1,Bots=0,Boost=1,Gravity=1,Assist=1,Flags=0,End=0;
    int16 Stage=-1;
    FClimateFrame Climate;
    uint8 Cycle=0,Forecast=0,TyreUse=1,Rolling=0;
    uint8 Field=0,Assigned=0,GateRule=0,RecoveryRule=0;
    FGridSeat Grid[Seats];
    FDriftReadout Drift;
    FArenaFrame Sport;
    FPose Pose[Batch];
};
static_assert(sizeof(FDrivers)<1200&&sizeof(FInput)<256);
static_assert(sizeof(FHaulPacket)!=sizeof(FFrame)&&sizeof(FHaulPacket)!=sizeof(FDrivers)&&sizeof(FHaulPacket)!=sizeof(FActionBlock)&&sizeof(FHaulPacket)!=sizeof(FBlueprintBlock));
static_assert(sizeof(FDrivers)!=sizeof(FFrame)&&sizeof(FDrivers)!=sizeof(FActionBlock)&&sizeof(FDrivers)!=sizeof(FBlueprintBlock));
static_assert(sizeof(FFrame)<1200 && sizeof(FActionBlock)<1200 && sizeof(FActionBlock)!=sizeof(FFrame));
struct FPeer {
    TSharedPtr<FInternetAddr> Address;
    uint32 Identity=0,Ack=0,Recover=0,Warp=0,CourseEpoch=0;
    float Age=0;
    uint16 Latency=0;
    FString Name;
    FGarageData Garage;
    bool Gone=false;
};
struct FEstimate {
    FPose Pose;
    FVector Spin=FVector::ZeroVector,Acceleration=FVector::ZeroVector;
    float Age=0,Clock=0;
    uint32 Frame=0;
    void Take(const FPose& P,float Stamp,uint32 Sequence,bool Cut) {
        const float Dt=Stamp-Clock;
        if(!Cut&&Frame&&Dt>=.008f&&Dt<=.18f) {
            const FQuat Before=FQuat(Pose.QX,Pose.QY,Pose.QZ,Pose.QW).GetNormalized();
            FQuat Step=FQuat(P.QX,P.QY,P.QZ,P.QW).GetNormalized()*Before.Inverse();
            if(Step.W<0)Step=Step*-1.;
            const FVector Change(P.U-Pose.U,P.V-Pose.V,P.W-Pose.W);
            Spin=FMath::Lerp(Spin,(Step.ToRotationVector()/Dt).GetClampedToMaxSize(8.),.68);
            Acceleration=FMath::Lerp(Acceleration,(Change/Dt).GetClampedToMaxSize(38.),.52);
        } else Spin=Acceleration=FVector::ZeroVector;
        Pose=P;Age=0;Clock=Stamp;Frame=Sequence;
    }
};
struct FPredicted {
    FVector P=FVector::ZeroVector;
    FQuat Q=FQuat::Identity;
    uint32 Counter=0;
    double SentAt=0;
};
static bool Local(const FIPv4Address& A) {
    return A.IsLoopbackAddress() || A.IsSiteLocalAddress() || A.IsLinkLocal();
}
template<typename T>
static void Send(FPacketPipe& Socket,const FInternetAddr& Address,const T& Data) {
    static_assert(sizeof(Data)<=1400);
    Socket.Transmit(Address,reinterpret_cast<const uint8*>(&Data),sizeof(Data));
}
static bool IsValidPose(const FPose& A,const FSession& S) {
    const double N=FQuat(A.QX,A.QY,A.QZ,A.QW).SizeSquared();
    return A.Rubber.Valid()&&S.Fleet.IsValidIndex(A.Car) && N>.85 && N<1.16 && FMath::Abs(A.X)<24200 && FMath::Abs(A.Y)<24200 && FMath::Abs(A.Z)<24200
        && FMath::Abs(A.U)<800 && FMath::Abs(A.V)<800 && FMath::Abs(A.W)<800 && FMath::Abs(A.RPM)<60000
        && FMath::IsFinite(A.Steer+A.Lean+A.Deployed+A.Time+A.Penalty+A.Damage+A.Distance+A.Boost+A.Progress)
        && FMath::Abs(A.AX)<26000&&FMath::Abs(A.AY)<26000&&FMath::Abs(A.AZ)<26000
        && FMath::IsFinite(A.Trim+A.Rotor+A.Transition+A.GearDown);
}
static void Fill(FPose& A,const FRacer& R,int32 ID,bool Lit) {
    const auto& S=R.S;
    A.X=S.Pos.X; A.Y=S.Pos.Y; A.Z=S.Pos.Z;
    A.U=S.Vel.X; A.V=S.Vel.Y; A.W=S.Vel.Z;
    A.QX=S.Rot.X;A.QY=S.Rot.Y;A.QZ=S.Rot.Z;A.QW=S.Rot.W;
    A.RPM=S.Rpm;A.Boost=S.Boost;A.Damage=S.Damage;A.Steer=S.Steer;A.Lean=S.Lean;A.Deployed=S.Deployed;
    A.AX=S.Anchor.X;A.AY=S.Anchor.Y;A.AZ=S.Anchor.Z;A.Trim=S.Trim;A.Rotor=S.Rotor;A.Transition=S.Transition;A.GearDown=S.GearDown;
    A.Spare=uint8(R.Team&1)|uint8((64+FMath::Clamp(int(S.Slip),-63,63))<<1);A.Distance=R.Distance;A.Time=R.Time;A.Penalty=R.Penalty;A.Progress=R.Award;
    for(int W=0;W<4;++W)A.Wear[W]=uint8(FMath::RoundToInt(S.CornerDamage[W]*255));
    A.Rubber.Capture(R);
    if(R.V.Pedals()){
        A.Rider.Capture(S);
        A.Returns=FMath::Min(R.Tricks.Returns,255);A.Hops=FMath::Min(R.Tricks.Hops,255);
        A.Manuals=FMath::Min(R.Tricks.Manuals,255);A.Chain=FMath::Min(R.Tricks.Chain,255);
    }
    A.Launch=uint8(FMath::RoundToInt(S.LaunchCharge*255));A.Bite=uint8(FMath::RoundToInt(S.LaunchTime*255));
    A.Wake=uint8(FMath::RoundToInt(S.Wake*255));A.Fuse=uint8(FMath::RoundToInt(R.Fuse*51));
    A.Car=ID;A.Next=R.Next;A.Gear=S.Gear+1;A.Lap=R.Lap;
    A.Flags=(S.Grounded?1:0)|(S.InWater?2:0)|(R.Done?4:0)|(R.Out?8:0)|(S.Boosting?16:0)|(S.Engaged?32:0)
        |((R.Input.Brake>.05f||R.Input.Handbrake||S.Accel<-3.8f)?64:0)|(Lit?128:0);
}
}
using namespace LinkWire;
struct FConvoy {
    FPacketPipe Socket;
    float RoomWait=0,NextPulse=0;
    bool Acknowledged=false,Interrupted=false;
    float NextRetry=0;
    TSharedPtr<FInternetAddr> Host;
    TArray<FPeer> Clients;
    FEstimate Estimates[Seats];
    FPredicted History[128];
    FVector Correct=FVector::ZeroVector;
    FQuat TurnBy=FQuat::Identity;
    uint32 Identity=0,Epoch=0,Counter=0,Recover=0,Warp=0,ServerFrame=0;
    float SendTime=0,LastHeard=0;
    uint32 LastAck=0,PendingResult=0,HaulSequence=0,LastRoster=0,WarpSent=0;
    FGarageData Shared[Seats],Submitted;
    uint32 LastBatch[(Seats+Batch-1)/Batch]{};
    bool ReorderTest=false;
    double NextRoster=0;
    float RoundTrip=0,Jitter=0;
    FString Names[Seats];
    uint16 Ping[Seats]{};
    int Slot=0,Human=1;
    TArray<uint8> Layout;
    TBitArray<> Blocks;
    uint32 LayoutEpoch=0,Complete=0,NextBlock=0;
    FCourse Imported;
    void ReceiveBlock(FSession& G,const FBlueprintBlock& B);
    bool Joined=false;
    FOptions LocalOptions;
    int32 InitialVehicle=0,InitialClass=0,InitialGate=0,InitialPenalty=0,InitialCombat=0,InitialWear=1,InitialStart=0;
    void ReadClient(FSession& Game,const FInput& I,const FInternetAddr& Sender);
    void ReadServer(FSession& Game,const FFrame& A);
    void ReadRoster(FSession& Game,const FDrivers& A);
    void Publish(FSession& Game,bool End=false);
    void Submit(FSession& Game,bool Quit=false);
};

FTuning FSession::NetSetup(const FRacer& R,int32 Car)const {
    if(!Link||!Fleet.IsValidIndex(Car))return {};
    const int Local=int(&R-Racers.GetData());
    const int Slot=!Hosting?(Local==0?Link->Slot:Local==Link->Slot?0:Local):Local;
    if(Slot<0||Slot>=NetSize())return {};
    // Race tuning is frozen to the model that was approved on the grid.
    // A forced vehicle or a different transform uses its factory setup.
    if(Race&&(!Lobby.Assigned||Lobby.Seats[Slot].Vehicle!=Car))return {};
    if(!Local)return Tunes.FindRef(Fleet[Car].Id);
    const FGarageData& D=Hosting?Link->Clients[Slot-1].Garage:Link->Shared[Slot];
    return D.Card.Model==Car?D.Tune:FTuning();
}
bool FSession::ViaRelay()const{return Link&&Link->Socket.Remote.IsValid();}
FString FSession::CleanCode(const FString& Source) {
    FString Out;
    for(TCHAR Char:Source){
        if(FChar::IsWhitespace(Char)||Char=='-')continue;
        const TCHAR Upper=FChar::ToUpper(Char);
        if(Out.Len()>=8||!FCString::Strchr(RoomMenu::Keys,Upper))return {};
        Out.AppendChar(Upper);
    }
    return Out;
}
void FSession::StartRoom(const FString& Code) {
    if(Online||Race)return;
    const bool Serve=Code.IsEmpty();
    const FString Key=CleanCode(Code);
    if(!Serve&&Key.Len()!=8){RoomStatus=TEXT("Check all eight characters and try again.");return;}
    RoomCode.Reset();
    RoomPending=true;
    RoomStatus=TEXT("Connecting to the internet service…");
    NetStart(Serve,Serve?FString(TEXT("CREATE")):TEXT("JOIN-")+Key);
    if(!Online){RoomPending=false;RoomStatus=TEXT("Can't connect. Check your internet connection.");}
    if(!Bench||!FParse::Param(FCommandLine::Get(),TEXT("ODPair")))Menu(EScreen::Network,0);
}
void FSession::CopyInvite(){
    if(RoomPending||!Hosting||RoomCode.Len()!=8){Notify(TEXT("Wait for the room to open"));return;}
    FPlatformApplicationMisc::ClipboardCopy(*RoomMenu::Format(RoomCode));
    Notify(TEXT("Room code copied"));
}
void FSession::NetStart(bool Serve,const FString& Invite) {
    if(Online||Race)return;
    if(Me().Foot.Active){TramLine=-1;Me().Foot.Clear();Me().Art.Occupied(true);Cut=true;}
    auto* System=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
    if(!System) {Notify(TEXT("Network is unavailable"));return;}
    FIPv4Address Address;
    const bool Relayed=!Invite.IsEmpty();
    if(!Serve && !Relayed && (!FIPv4Address::Parse(ConnectTo,Address) || !Local(Address) || JoinCode.Len()!=4)) {
        Notify(TEXT("Enter a local address and a four digit code"));return;
    }
    RoomSearch.Reset();LocalRooms.Reset();RoomIndex=0;
    Link=MakeShared<FConvoy>();
    if(!Link->Socket.Connect(Serve,Invite)) {Notify(Relayed?TEXT("Could not start multiplayer"):TEXT("Could not open session port"));Link.Reset();return;}
    if(Island.QuarryActive())Island.ResetQuarry(0,false);
    if(FieldLive){Island.ResetHarvest(false);FieldLive=false;FieldFill=0;Me().Art.Payload(0);}
    if(Combat)Combat->Clear(*this);
    Online=true; Hosting=Serve;Typing=false;LANCustom=false;
    Link->Identity=FGuid::NewGuid().A|1u;
    Link->Joined=Serve;
    Link->ReorderTest=Bench&&FParse::Param(FCommandLine::Get(),TEXT("ODReverseBatches"));
    Link->LocalOptions=Opt;Link->InitialVehicle=Selected;Link->InitialClass=VehicleRule;
    Link->InitialGate=GateRule;Link->InitialPenalty=RecoveryRule;Link->InitialCombat=CombatRule;Link->InitialWear=TyreUse;Link->InitialStart=StartChoice;
    if(Relayed) {
        // The authenticated room fixes the peer list. The LAN discovery code
        // stays unused and no UDP socket is opened for this connection.
        Pin=0;Announce=false;
        NetworkNote=TEXT("Connecting to private relay");
        if(Serve)NetGrid();
        else Link->Host=FIPv4Endpoint(FIPv4Address::InternalLoopback,Port).ToInternetAddr();
    } else if(Serve) {
        int32 Force;
        Pin=1000+int32(FGuid::NewGuid().B%9000);
        if(Bench&&FParse::Value(FCommandLine::Get(),TEXT("ODHost="),Force)) Pin=Force;
        TArray<TSharedPtr<FInternetAddr>> Adapters;
        System->GetLocalAdapterAddresses(Adapters);
        FString IP=TEXT("127.0.0.1");
        for(auto& E:Adapters) {
            if(FIPv4Address::Parse(E->ToString(false),Address) && Address.IsSiteLocalAddress()) { IP=E->ToString(false);break; }
        }
        NetworkNote=FString::Printf(TEXT("%s    /    Code %04d"),*IP,Pin);
        NetGrid();
        UE_LOG(LogTemp,Display,TEXT("OD_LAN host opened"));
    } else {
        Pin=FCString::Atoi(*JoinCode);
        Link->Host=FIPv4Endpoint(Address,Port).ToInternetAddr();
        NetworkNote=TEXT("Connecting to ")+ConnectTo;
    }
    Refresh();
}
// Host-owned settings are effective for this session only. Guest changes
// to local volume, camera, telemetry and accessibility stay with the driver.
FOptions FSession::PersonalOptions() const {
    FOptions Out=Opt;
    if(Online&&!Hosting&&Link) {
        const auto& O=Link->LocalOptions;
        Out.Hour=O.Hour;Out.Weather=O.Weather;Out.Cycle=O.Cycle;Out.Forecast=O.Forecast;Out.Bots=O.Bots;Out.Laps=O.Laps;
        Out.Boost=O.Boost;Out.Gravity=O.Gravity;Out.Assist=O.Assist;
        Out.ABS=O.ABS;Out.TC=O.TC;Out.Collide=O.Collide;Out.Damage=O.Damage;
        Out.Draft=O.Draft;Out.Catchup=O.Catchup;
    }
    return Out;
}
int32 FSession::PersonalVehicle() const {
    if(Career.Active())return Career.PreviousChoice;
    return Online&&!Hosting&&Link?Link->InitialVehicle:Selected;
}
void FSession::LostRoom(const FString& MessageText) {
    if(!Hosting&&Race&&Finished) {
        // Preserve complete or provisional race positions, including the
        // championship table, until the guest dismisses them.
        ResultsFrozen=true;
        Watch=0;Cut=true;
        Menu(EScreen::Results);
        Notify(TEXT("Session closed    /    Last results saved on screen"),3.f);
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_LAST_RESULTS event=%d field=%d time=%.3f"),Event,Racers.Num(),Me().Time);
        return;
    }
    const int ReturnRow=Hosting?0:1;
    NetStop();FreeDrive();RoomStatus=MessageText;
    Menu(EScreen::Network,ReturnRow);
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_ROOM failure %s"),*MessageText);
    Notify(MessageText,3.f);
}
void FSession::NetStop() {
    RoomPending=false;RoomCode.Reset();RoomStatus.Reset();FieldValue.Reset();
    if(!Link)return;
    if(!ResultsFrozen){if(Hosting)Link->Publish(*this,true);else Link->Submit(*this,true);}
    ResultsFrozen=false;
    if(!Hosting) {
        if(Tow){Tow->Clear(*this);Tow->Build(*this);}
        Opt=PersonalOptions();Selected=PersonalVehicle();VehicleRule=Link->InitialClass;
        GateRule=Link->InitialGate;RecoveryRule=Link->InitialPenalty;CombatRule=Link->InitialCombat;TyreUse=Link->InitialWear;StartChoice=Link->InitialStart;
        SetWeather();
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_RESTORED vehicle=%s gravity=%d bots=%d wet=%d"),*Fleet[Selected].Id,Opt.Gravity,Opt.Bots,Opt.Weather);
    }
    if(SharedEvent>=BuiltInEvents&&Library.Events.IsValidIndex(SharedEvent)) {
        if(Event==SharedEvent)Event=0;
        Library.Events.RemoveAt(SharedEvent);
    }
    SharedEvent=INDEX_NONE;
    Link.Reset();
    RoomSearch.Reset();Announce=false;
    Online=Hosting=Typing=LANCustom=false;
    ClearRacers();Me().NetSlot=-1;Me().Remote=false;
    Lobby=FStaging();League=FClubLeague();
    NetworkNote.Reset();
}
void FSession::LeagueChanged(){if(Link&&Hosting)Link->NextRoster=0;}
int32 FSession::NetSize() const {return !Link?1:Hosting?Link->Clients.Num()+1:Link->Human;}
void FSession::NetGrid() {
    if(!Link)return;
    if(Hosting) {
        ++Link->Epoch;Link->NextRoster=0;
        Link->Layout.Reset();
        const bool Offer=Lobby.Open&&Library.Events.IsValidIndex(Lobby.Course)&&Lobby.Course>=BuiltInEvents;
        if(Offer||(Race&&(Custom||!Route.External.IsEmpty()))) {
            auto Raw=Offer?Library.Events[Lobby.Course].External:Route.External.IsEmpty()?Draft.ToJson():Route.External;
            FTCHARToUTF8 Str(*Raw);
            Link->Layout.Append((const uint8*)Str.Get(),Str.Length());
            Link->NextBlock=0;
        }
    }
    for(int I=0;I<Racers.Num();++I) {
        FRacer& R=Racers[I];
        R.NetSlot=I<NetSize()?I:-1;
        if(Hosting&&League.Locked()&&I>0&&Link->Clients.IsValidIndex(I-1)&&Link->Clients[I-1].Gone) {
            R.NetSlot=-1;R.Name=SeatName(I);
            if(Lobby.Open)Lobby.Seats[I].Ready=1;
        }
        R.Remote=!Hosting&&I!=0;
        if(I>0&&R.NetSlot>=0) R.Name=FString::Printf(TEXT("Driver %02d"),I+1);
    }
    if(Hosting&&!Race)for(int I=0;I<Link->Clients.Num();++I) {
        int J=I+1;
        if(!Racers.IsValidIndex(J)) {
            auto& R=Racers.AddDefaulted_GetRef();R.NetSlot=J;
            R.Name=FString::Printf(TEXT("Driver %02d"),J+1);
            if(!Headless)R.Actor=Anchor();
            Vehicle(R,Fleet.IsValidIndex(Link->Clients[I].Garage.Card.Model)?Link->Clients[I].Garage.Card.Model:0);
            R.S.Pos=Me().S.Pos-Me().S.Rot.GetForwardVector()*double(J*7);
            R.S.Rot=Me().S.Rot;
            R.Grace=1;
        }
    }
    if(Link)for(auto& Est:Link->Estimates)Est=FEstimate();
    if(Hosting)LabelRacers();
}
void FSession::NetReset(){ if(Link && !Hosting) ++Link->Recover; }
void FSession::NetRequestWarp(){
    if(Link&&!Hosting&&!Race) {
        ++Link->Warp;Link->WarpSent=Link->Counter+1;
        Link->Correct=FVector::ZeroVector;Link->TurnBy=FQuat::Identity;
    }
}
void FConvoy::ReadClient(FSession& G,const FInput& I,const FInternetAddr& Sender) {
    if(I.Magic!=Version||I.Code!=uint32(G.Pin)||!I.Identity||I.Tyre>4||I.Call>30||!G.Fleet.IsValidIndex(I.Car))return;
    FIPv4Address Addr;
    if(!FIPv4Address::Parse(Sender.ToString(false),Addr)||!Local(Addr))return;
    int32 N=Clients.IndexOfByPredicate([&](const FPeer& P){return P.Identity==I.Identity && *P.Address==Sender;});
    if(N<0) {
        if(G.Race || G.League.Locked() || I.Last || Clients.Num()>=Seats-1)return;
        if(G.Lobby.Open&&G.Library.Events[G.Lobby.Course].Tag==TEXT("haul")&&Clients.Num()+1>=HaulCapacity)return;
        FPeer New; New.Address=Sender.Clone();New.Identity=I.Identity;New.Warp=I.Warp;New.Recover=I.Recover;
        New.Name=I.Alias.Read();
        if(I.Build.Model==I.Car)New.Garage.Accept(I.Build);
        N=Clients.Add(New);
        if(G.Lobby.Open)G.Lobby.Seats[N+1]={G.Lobby.Seats[0].Vehicle,uint8((N+1)&1),false};
        G.NetGrid();
        G.Notify(G.SeatName(N+1)+TEXT(" joined"));
        UE_LOG(LogTemp,Display,TEXT("OD_LAN join seat=%d"),N+1);
        G.Refresh();
    }
    auto& Peer=Clients[N];
    if((Peer.Gone&&G.League.Locked())||Peer.Ack>=I.Counter || !G.Racers.IsValidIndex(N+1))return;
    Peer.Ack=I.Counter;Peer.Age=0; Peer.Gone=I.Last!=0;
    Peer.Latency=FMath::Min(1500,int(I.Latency));
    FRacer& R=G.Racers[N+1];
    if(Peer.Gone) {
        R.Input={};
        if(G.Relay.Active||G.League.Locked()) {
            if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_SUBSTITUTE slot=%d time=%.3f"),N+1,G.Elapsed);
            R.NetSlot=-1;
        } else if(!R.Done)R.Out=true;
        return;
    }
    if(I.Epoch!=Epoch)return;
    Peer.CourseEpoch=I.Epoch;
    R.RemoteLamps=I.Lamps<=2?I.Lamps:0;
    if(G.Lobby.Open) {
        auto& Seat=G.Lobby.Seats[N+1];
        const bool Valid=G.Fleet.IsValidIndex(I.Pick)&&G.Allowed(G.Fleet[I.Pick],G.Library.Events[G.Lobby.Course]);
        if(Valid&&I.Build.Model==I.Pick)Peer.Garage.Accept(I.Build);
        if(Valid&&Peer.Garage.Card.Model==I.Pick&&(Seat.Ready!=(I.Ready!=0)||Seat.Vehicle!=I.Pick||Seat.Side!=I.Side||Seat.Tyre!=I.Tyre)) {
            Seat.Vehicle=I.Pick;Seat.Ready=I.Ready!=0;Seat.Side=I.Side&1;Seat.Tyre=I.Tyre;
            if(G.Screen==EScreen::Staging)G.Refresh();
        }
        R.Input=FControls();return;
    }
    if(!G.Race) {
        const bool Modified=I.Build.Model==I.Car&&Peer.Garage.Accept(I.Build);
        if(Modified||G.Fleet[I.Car].Id!=R.V.Id) {
            G.Vehicle(R,I.Car,true);NextRoster=0;
        }
        if(Peer.Warp!=I.Warp && FMath::Abs(I.X)<16000 && FMath::Abs(I.Y)<12000 && I.Z> -65 && I.Z<3000 && FMath::Abs(I.Yaw)<361) {
            if(G.Tow)G.Tow->Respawn(G,N+1);
            R.S=FState();R.S.Pos=FVector(I.X,I.Y,I.Z);R.S.Rot=FRotator(0,I.Yaw,0).Quaternion();R.Grace=1.4;
        }
    }
    if(G.InStint()) {
        auto& Plan=R.Stint;
        if(!Plan.InLane())Plan.Request=I.Call==R.Lap||I.Call==R.Lap+1?I.Call:0;
        if(Plan.Phase==FStint::Track||Plan.Phase==FStint::Entering){
            Plan.Choice=I.Tyre;
            if(Plan.Phase==FStint::Entering)Plan.Set=I.Tyre==FStint::Auto?G.SelectSet(R,G.TotalLaps-R.Lap):I.Tyre;
        }
    }
    Peer.Warp=I.Warp;
    if(Peer.Recover!=I.Recover) {
        if(G.Race&&!R.Done&&!R.Out&&G.Relay.Racing(N+1))G.Respawn(R);
        Peer.Recover=I.Recover;
    }
    auto& C=R.Input;
    C.Gas=FMath::Clamp(I.Pedals[0]/127.f,0.f,1.f); C.Brake=FMath::Clamp(I.Pedals[1]/127.f,0.f,1.f);
    C.Turn=I.Pedals[2]/127.f; C.Pitch=I.Pedals[3]/127.f; C.Roll=I.Pedals[4]/127.f; C.Lift=I.Pedals[5]/127.f;
    if(G.Armed()&&G.Combat)G.Combat->ReceiveCommand(G,N+1,I.Weapon);
    R.RemoteGuide=I.Buttons&128;
    C.Manual=(I.Buttons&16)&&R.V.HasGearbox()&&!R.S.InWater;
    C.Shift=C.Manual?(I.Buttons&32?1:I.Buttons&64?-1:0):0;
    C.Handbrake=I.Buttons&1; C.Boost=I.Buttons&2; C.Special=I.Buttons&4; C.Gear=I.Buttons&8;
}
void FConvoy::Submit(FSession& G,bool Quit) {
    FInput I{};
    auto& S=G.Me().S;
    FControls C=G.Screen==EScreen::Drive?G.Me().Input:FControls();
    I.Code=G.Pin;I.Identity=Identity;I.Counter=++Counter;I.Epoch=Epoch;I.Warp=Warp;I.Recover=Recover;I.Last=Quit;
    if(G.Lobby.Open) {
        const auto& Seat=G.Lobby.Seats[G.Lobby.Local];
        I.Pick=Seat.Vehicle;I.Ready=Seat.Ready;I.Side=Seat.Side;I.Tyre=Seat.Tyre;
    }
    I.Latency=FMath::Clamp(FMath::RoundToInt(RoundTrip),0,1500);I.Alias.Set(G.DriverAlias);
    I.Car=G.Id(G.Me().V.Id);I.X=S.Pos.X;I.Y=S.Pos.Y;I.Z=S.Pos.Z;I.Yaw=S.Rot.Rotator().Yaw;
    I.Lamps=uint8(G.Lamps);
    if(G.InStint()){I.Call=G.Me().Stint.Request;I.Tyre=G.Me().Stint.Choice;}
    if(!G.Race) {
        if(G.Lobby.Open&&G.Fleet.IsValidIndex(I.Pick))Submitted.Select(I.Pick,G.Tunes.FindRef(G.Fleet[I.Pick].Id));
        else Submitted.Select(I.Car,G.Me().Appearance);
        I.Build=Submitted.Card;
    }
    I.Pedals[0]=C.Gas*127;I.Pedals[1]=C.Brake*127;I.Pedals[2]=C.Turn*127;
    I.Pedals[3]=C.Pitch*127;I.Pedals[4]=C.Roll*127;I.Pedals[5]=C.Lift*127;
    if(G.Armed()&&G.Combat)I.Weapon=G.Combat->Command(G);
    I.Buttons=(C.Handbrake?1:0)|(C.Boost?2:0)|(C.Special?4:0)|(C.Gear?8:0)|(C.Manual?16:0)|(C.Shift>0?32:C.Shift<0?64:0)|(G.AircraftGuide?128:0);
    History[Counter%128]={S.Pos,S.Rot,Counter,FPlatformTime::Seconds()};
    Send(Socket,*Host,I);
}
void FConvoy::Publish(FSession& G,bool End) {
    if(!Clients.Num()) return;
    if(!End&&G.Total>=NextRoster) {
        NextRoster=G.Total+.48;
        FDrivers Drivers{};
        Drivers.Table=G.League.Table;
        Drivers.Code=G.Pin;Drivers.Epoch=Epoch;Drivers.Count=G.NetSize();Drivers.Sequence=Counter+1;
        for(int I=0;I<Drivers.Count;++I) {
            Drivers.Names[I].Set(G.SeatName(I));
            Drivers.Ping[I]=G.Latency(I);
            if(G.Racers.IsValidIndex(I))Drivers.Builds[I].Pack(G.Id(G.Racers[I].V.Id),G.Racers[I].Appearance);
        }
        for(const auto& P:Clients)if(!P.Gone) {
            Drivers.Identity=P.Identity;
            Send(Socket,*P.Address,Drivers);
        }
    }
    if((G.Race||G.Lobby.Open)&&Layout.Num()&&!End) {
        int32 Total=(Layout.Num()+1023)/1024;
        // Groups are repeated until each pilot reports the new event epoch.
        for(int N=0;N<FMath::Min(4,Total);++N) {
            FBlueprintBlock B{};
            B.Code=G.Pin;B.Epoch=Epoch;B.Size=Layout.Num();B.Index=NextBlock++%Total;
            int Offset=B.Index*1024;
            FMemory::Memcpy(B.Bytes,Layout.GetData()+Offset,FMath::Min(1024,Layout.Num()-Offset));
            for(auto& P:Clients) if(!P.Gone && P.CourseEpoch!=Epoch) {
                B.Identity=P.Identity;Send(Socket,*P.Address,B);
            }
        }
    }
    if(!End&&G.Armed()&&G.Combat) {
        FActionBlock ActionPacket{};
        if(G.Combat->Effects(ActionPacket.Payload)) {
            ActionPacket.Epoch=Epoch;ActionPacket.Code=G.Pin;
            for(const auto& Peer:Clients) if(!Peer.Gone&&Peer.CourseEpoch==Epoch) {
                ActionPacket.Identity=Peer.Identity;
                Send(Socket,*Peer.Address,ActionPacket);
            }
        }
    }
    // One tick may span several datagrams. Give all groups the same
    // sequence so a late group can still update its own racers.
    ++Counter;
    if(!End&&G.Tow&&(!G.Race||G.Route.Tag==TEXT("haul"))) {
        FHaulPacket Packet{};
        Packet.Code=G.Pin;Packet.Epoch=Epoch;Packet.Sequence=Counter;Packet.Payload=G.Tow->Capture();
        for(const auto& Peer:Clients)if(!Peer.Gone&&Peer.CourseEpoch==Epoch) {
            Packet.Identity=Peer.Identity;Send(Socket,*Peer.Address,Packet);
        }
    }
    const int Groups=(G.Racers.Num()+Batch-1)/Batch;
    for(int Index=0;Index<Groups;++Index) {
        const int K=(ReorderTest&&(Counter&1)?Groups-1-Index:Index)*Batch;
        FFrame Out{};
        Out.Code=G.Pin;Out.Counter=Counter;Out.Epoch=Epoch;Out.Clock=G.SimTime;
        Out.Race=G.Race?(Layout.Num()?-2:G.Event):-1;Out.Total=G.Racers.Num();Out.First=K;Out.Size=FMath::Min(Batch,G.Racers.Num()-K);
        if(G.Arena)G.Arena->Save(Out.Sport,G.Finished);
        if(G.StyleRace()){Out.Sport.End=G.Finished;Out.Sport.Pause=G.FreestyleEnd;}
        if(G.Relay.Active)G.Relay.Save(Out.Sport);
        if(G.Hunt.Active)G.Hunt.Save(Out.Sport);
        if(G.Lobby.Open&&G.Library.Events[G.Lobby.Course].Mode==EMode::Intercept)Out.Sport.Possession=G.Lobby.Runner;
        Out.Stage=G.Lobby.Open?(Layout.Num()?-2:G.Lobby.Course):-1;
        Out.Assigned=G.Lobby.Assigned;Out.Field=G.VehicleRule;Out.GateRule=G.GateRule;Out.RecoveryRule=G.RecoveryRule;
        for(int J=0;J<=Clients.Num();++J)Out.Grid[J]=G.Lobby.Seats[J];
        Out.Bridge=G.Island.BridgeAge();
        Out.People=Clients.Num()+1;Out.Count=G.Count;Out.Elapsed=G.Elapsed;Out.End=End;
        Out.TyreUse=G.TyreUse;Out.Rolling=G.Race?G.Rolling():G.Lobby.Open&&G.StartChoice>0&&!G.League.Active();
        Out.Climate=G.Climate.Frame();Out.Cycle=G.Opt.Cycle;Out.Forecast=G.Opt.Forecast;
        Out.Hour=G.Opt.Hour;Out.Wet=G.Opt.Weather;Out.Laps=G.Race&&G.Route.Returns?G.Route.DurationPreset:G.TotalLaps;Out.Bots=G.Opt.Bots;Out.Gravity=G.Opt.Gravity;Out.Boost=G.Opt.Boost;Out.Assist=G.Opt.Assist;
        Out.Flags=(G.Opt.Collide?1:0)|2|(G.Opt.TC?4:0)|(G.Opt.ABS?8:0)|(G.Armed()?16:0)|(G.Opt.Draft?32:0)|(G.Opt.Catchup?64:0)|(G.LANCustom?128:0);
        for(int J=0;J<Out.Size;++J) {
            auto& R=G.Racers[K+J];
            const int Mode=K+J==0?G.Lamps:R.RemoteLamps;
            Fill(Out.Pose[J],R,G.Id(R.V.Id),Mode==1||(Mode==0&&(G.Climate.Lamps())));
            if(G.Armed()&&G.Combat)Out.Pose[J].Weapon=G.Combat->Pose(G,K+J);
        }
        for(int I=0;I<Clients.Num();++I) {
            auto& P=Clients[I];
            if(P.Gone)continue;
            Out.Identity=P.Identity;Out.Ack=P.Ack;Out.You=I+1;
            if(G.DriftRace())Out.Drift=G.Racers[I+1].Drift.Read();
            Send(Socket,*P.Address,Out);
        }
    }
}
void FConvoy::ReceiveBlock(FSession& G,const FBlueprintBlock& B) {
    if(B.Magic!=Version||B.Identity!=Identity||B.Code!=uint32(G.Pin)||B.Epoch<=Epoch||B.Epoch<LayoutEpoch||B.Epoch==Complete||
        !B.Size||B.Size>88000||B.Index>=(B.Size+1023)/1024)return;
    if(LayoutEpoch!=B.Epoch || uint32(Layout.Num())!=B.Size) {
        LayoutEpoch=B.Epoch;
        Layout.SetNumZeroed(B.Size);
        Blocks.Init(false,(B.Size+1023)/1024);
    }
    const int32 Offset=B.Index*1024;
    FMemory::Memcpy(Layout.GetData()+Offset,B.Bytes,FMath::Min(1024,Layout.Num()-Offset));
    Blocks[B.Index]=true;
    if(!Blocks.Contains(false)) {
        FUTF8ToTCHAR Text(reinterpret_cast<const ANSICHAR*>(Layout.GetData()),Layout.Num());
        FString Json(Text.Length(),Text.Get());
        if(G.ExternalCourse(Json,Imported)) {
            Complete=LayoutEpoch;
            UE_LOG(LogTemp,Display,TEXT("OD_LAN workshop gates=%d bytes=%d"),Imported.Gates.Num(),Layout.Num());
        }
    }
}
void FConvoy::ReadServer(FSession& G,const FFrame& A) {
    if(A.Magic!=Version||A.Identity!=Identity||A.Code!=uint32(G.Pin)||A.Epoch<Epoch||!A.Counter||
       A.First>=Seats||A.First%Batch!=0||!A.Size||A.Counter<=LastBatch[A.First/Batch]||
       (A.Counter<ServerFrame&&ServerFrame-A.Counter>3)||!FMath::IsFinite(A.Clock)||
       A.People<2||A.Total<A.People||A.Total>Seats||!A.You||A.You>=A.People||A.Size!=FMath::Min(Batch,int(A.Total)-A.First)||
       A.Hour>3||A.Wet>2||A.Cycle>4||A.Forecast>4||A.TyreUse<1||A.TyreUse>2||A.Rolling>1||!A.Climate.Valid()||A.Laps>30||A.Gravity>2||A.Boost>2||A.Assist>2||A.Bots>15||
       !(A.Count>=-1 && A.Count<=6) || !(A.Elapsed>=0&&A.Elapsed<86400) ||
       (A.Race!=-1&&A.Race!=-2&&!G.Library.Events.IsValidIndex(A.Race))) return;
    if(A.End) {LastHeard=99;return;}
    if(A.Stage< -2||(A.Stage!=-1&&A.Race!=-1)||A.Stage>=G.BuiltInEvents||A.Field>4||A.GateRule>2||A.RecoveryRule>2)return;
    for(int I=0;I<A.People;++I)if(!G.Fleet.IsValidIndex(A.Grid[I].Vehicle)||A.Grid[I].Side>1||A.Grid[I].Tyre>4)return;
    if((A.Race==-2||A.Stage==-2)&&Complete!=A.Epoch)return;
    for(int I=0;I<A.Size;++I)if(!IsValidPose(A.Pose[I],G))return;
    const bool Latest=A.Counter>ServerFrame;
    ServerFrame=FMath::Max(A.Counter,ServerFrame);
    LastBatch[A.First/Batch]=A.Counter;
    const auto& Echo=History[A.Ack%128];
    if(A.Ack>LastAck&&Echo.Counter==A.Ack) {
        const float Ms=float((FPlatformTime::Seconds()-Echo.SentAt)*1000.);
        if(Ms>=0&&Ms<1500) {
            Jitter=RoundTrip?FMath::Lerp(Jitter,FMath::Abs(Ms-RoundTrip),.106f):0.f;
            RoundTrip=RoundTrip?FMath::Lerp(RoundTrip,Ms,.16f):Ms;
        }
        LastAck=A.Ack;
    }
    LastHeard=0;
    bool NewEpoch=!Joined || Epoch!=A.Epoch;
    const bool Offering=A.Stage!=-1;
    if(NewEpoch&&(A.Stage==-2||A.Race==-2))G.CacheSessionRoute(Imported);
    const int32 OfferIndex=A.Stage==-2?G.SharedEvent:A.Stage;
    if(Latest&&(Offering||A.Assigned)) {
        G.Lobby.Local=A.You;G.Lobby.Course=Offering?OfferIndex:A.Race==-2?G.SharedEvent:A.Race;
        G.VehicleRule=A.Field;
        G.Lobby.Assigned=A.Assigned!=0;
        bool Change=false;
        if(G.Library.Events.IsValidIndex(G.Lobby.Course)&&G.Library.Events[G.Lobby.Course].Mode==EMode::Intercept&&A.Sport.Possession<Seats) {
            Change=G.Lobby.Runner!=A.Sport.Possession;
            G.Lobby.Runner=A.Sport.Possession;
        }
        for(int I=0;I<A.People;++I) {
            if(!NewEpoch&&I==A.You)continue;
            const auto& Prior=G.Lobby.Seats[I];const auto& Incoming=A.Grid[I];
            Change|=Prior.Ready!=Incoming.Ready||Prior.Vehicle!=Incoming.Vehicle||Prior.Side!=Incoming.Side||Prior.Tyre!=Incoming.Tyre;
            G.Lobby.Seats[I]=Incoming;
        }
        if(Change&&!NewEpoch&&G.Screen==EScreen::Staging)G.Refresh();
    }
    if(NewEpoch) {
        const bool ShowRoom=G.RoomPending&&G.Screen==EScreen::Network;
        G.RoomPending=false;G.RoomStatus.Reset();
        Slot=A.You; Human=A.People; Epoch=A.Epoch;Joined=true;PendingResult=0;WarpSent=0;
        for(auto& Item:Shared)Item=FGarageData();
        G.LANCustom=(A.Flags&128)!=0;
        G.Lobby.Open=false;G.Lobby.Assigned=A.Assigned!=0;
        G.NetworkNote=FString::Printf(TEXT("Connected   /   Driver %02d"),Slot+1);
        G.StartChoice=A.Rolling;G.TyreUse=A.TyreUse;G.Opt.Bots=A.Bots;G.Opt.Laps=A.Laps;G.GateRule=A.GateRule;G.RecoveryRule=A.RecoveryRule;
        // Open two-way events always have one lap. Share the host's leg
        // preset in the same byte and leave ordinary circuit settings intact.
        if(A.Race>=0&&G.Library.Events.IsValidIndex(A.Race)&&G.Library.Events[A.Race].Returns) {
            G.DurationChoice=FMath::Clamp(int(A.Laps),0,8);G.Opt.Laps=0;
        }
        G.Opt.Assist=A.Assist;G.Opt.Boost=A.Boost;G.Opt.Gravity=A.Gravity;
        G.CombatRule=1;
        G.Opt.Collide=A.Flags&1;G.Opt.Damage=true;G.Opt.TC=A.Flags&4;G.Opt.ABS=A.Flags&8;
        G.Opt.Draft=A.Flags&32;G.Opt.Catchup=A.Flags&64;
        if(A.Race==-2) {G.Selected=A.Assigned?G.Lobby.Seats[Slot].Vehicle:G.Id(Imported.Vehicle);G.BeginRace(G.SharedEvent);}
        else if(A.Race>=0) {G.Selected=G.Id(G.Library.Events[A.Race].Vehicle);G.BeginRace(A.Race);}
        else {G.FreeDrive(false);G.Notify(G.NetworkNote);}
        G.Racers.SetNum(A.Total);
        for(int I=1;I<A.Total;++I) {
            auto& R=G.Racers[I];
            R.Remote=true;
            if(!R.Actor&&!G.Headless)R.Actor=G.Anchor();
            R.NetSlot=I<A.People?(I==Slot?0:I):-1;
            if(R.NetSlot>=0)R.Name=I==Slot?TEXT("Host"):FString::Printf(TEXT("Driver %02d"),I+1);
        }
        Correct=FVector::ZeroVector;TurnBy=FQuat::Identity;
        G.Me().NetSlot=Slot;
        G.LabelRacers();
        if(ShowRoom&&!Offering&&A.Race==-1)G.Menu(EScreen::Network,0);
        if(Offering){
            G.Lobby.Open=true;G.Event=OfferIndex;G.Lobby.Course=OfferIndex;
            G.Menu(EScreen::Staging);G.Toast=0;
            UE_LOG(LogTemp,Display,TEXT("OD_LOBBY joined event=%d seat=%d name=%s"),A.Stage,Slot,*G.Library.Events[OfferIndex].Title);
        }
        UE_LOG(LogTemp,Display,TEXT("OD_LAN sync slot=%d race=%d total=%d epoch=%u"),Slot,A.Race,A.Total,Epoch);
    }
    if(Latest) {
        G.Opt.Hour=A.Hour;G.Opt.Weather=A.Wet;G.Opt.Cycle=A.Cycle;G.Opt.Forecast=A.Forecast;
        G.Climate.Restore(A.Climate,A.Climate,0);
        G.Rules.Wet=G.Climate.Water;
    }
    if(Latest&&A.Bridge>=-1&&A.Bridge<=23) {
        if(A.Bridge>=0&&A.Bridge<1&&G.Island.BridgeAge()<0)G.Notify(TEXT("BRIDGE LIFT   /   HOLD THE STRIPED LANE"),3.2f);
        G.Island.SetBridgeAge(A.Bridge);
    }
    if(Latest&&G.Race){G.Count=A.Count;G.Elapsed=A.Elapsed;}
    if(Latest&&G.DriftRace())G.Me().Drift.Restore(A.Drift);
    if(Latest&&G.Relay.Active)G.Relay.Receive(G,A.Sport,Slot);
    if(Latest&&G.Hunt.Active)G.Hunt.Receive(G,A.Sport,Slot);
    for(int I=0;I<A.Size;++I) {
        int ServerIndex=A.First+I;
        int Local=ServerIndex==Slot?0:ServerIndex==0?Slot:ServerIndex;
        if(!G.Racers.IsValidIndex(Local))continue;
        if(!Local&&!G.Race&&WarpSent) {
            if(A.Ack<WarpSent)continue;
            WarpSent=0;
        }
        auto& E=Estimates[Local];
        auto& R=G.Racers[Local];auto& S=R.S;
        auto& P=A.Pose[I];
        bool Changed=G.Fleet[P.Car].Id!=R.V.Id;
        const int PriorModel=Changed&&G.Race&&E.Frame?G.Id(R.V.Id):-1;
        if(Changed || !E.Frame) {
            if(!Local&&(!G.Race||!E.Frame))G.Selected=P.Car;
            if(!Local&&G.Race&&!E.Frame)G.Career.StartedWith=P.Car;
            G.Vehicle(R,P.Car,!Changed);
            if(!Local&&PriorModel>=0){G.Flash=.38f;G.Notify(TEXT("SHIFT   /   ")+R.V.Name,1.18f);}
        }
        bool Snap=Changed||!E.Frame||NewEpoch||(G.Relay.Active&&FVector::DistSquared(S.Pos,FVector(P.X,P.Y,P.Z))>49.);
        E.Take(P,A.Clock,A.Counter,Snap);
        FVector Position(P.X,P.Y,P.Z), Velocity(P.U,P.V,P.W);
        FQuat Q=FQuat(P.QX,P.QY,P.QZ,P.QW).GetNormalized();
        if(!Local) {
            auto& Old=History[A.Ack%128];
            if(A.Ack && A.Ack==Old.Counter) {
                Correct=Position-Old.P;
                TurnBy=Q*Old.Q.Inverse();
                // A fast aircraft can legitimately move several metres
                // during one delayed input. Reserve cuts for real warps.
                const double Threshold=9.+Velocity.Size()*FMath::Clamp(.00065*RoundTrip+.001*Jitter,0.,.105);
                if(Correct.Size()>Threshold)Snap=true;
                S.Vel=FMath::Lerp(S.Vel,Velocity,.14);
            }
        }
        if(Snap) {
            S.Pos=Position;S.Vel=Velocity;S.Rot=Q;
            if(G.Relay.Active){S.Speed=Velocity.Size();S.Grounded=P.Flags&1;}
            if(!Local){Correct=FVector::ZeroVector;TurnBy=FQuat::Identity;G.Cut=true;}
        }
        if(G.Race&&(G.Route.Mode==EMode::Teams||G.Route.Mode==EMode::Football||G.Relay.Active)&&(R.Team!=(P.Spare&1)||Changed||NewEpoch)) {
            R.V.Paint=P.Spare&1?FColor(255,70,32):FColor(0,218,188);
            if(R.Actor&&!G.Headless){R.Art.Clear();R.Appearance.Dress(R);}
        }
        if(PriorModel>=0)G.ShiftEffects(R,PriorModel);
        for(int W=0;W<4;++W)S.CornerDamage[W]=P.Wear[W]/255.f;
        if(R.V.Pedals()) {
            if(Local||Snap)P.Rider.Apply(S,P.Rider,0);
            if(G.BowlRace()) {
                R.Tricks.Returns=P.Returns;R.Tricks.Hops=P.Hops;
                R.Tricks.Manuals=P.Manuals;R.Tricks.Chain=P.Chain;
            }
        }
        if(Local||Snap||(G.Count<=0&&P.Bite)){
            S.LaunchCharge=P.Launch/255.f;S.LaunchTime=P.Bite/255.f;
        }
        S.Wake=P.Wake/255.f;
        S.Boost=P.Boost;S.Damage=P.Damage;R.Team=P.Spare&1;
        if(Local){R.S.Slip=(P.Spare>>1)-64;R.Input.Brake=(P.Flags&64)?1.f:0.f;R.RemoteLamps=(P.Flags&128)?1:2;}
        S.Anchor=FVector(P.AX,P.AY,P.AZ);
        if(Local||Snap){S.Trim=P.Trim;S.Rotor=P.Rotor;S.Transition=P.Transition;S.GearDown=P.GearDown;S.Engaged=P.Flags&32;}
        if(!Local&&(R.V.Ability==TEXT("grapple")||R.V.Ability==TEXT("tow"))){S.Engaged=P.Flags&32;S.Deployed=P.Deployed;}
        if(G.Race&&!Local&&P.Next!=R.Next&&!NewEpoch&&!R.Stint.InLane()) {
            R.LastGate=A.Elapsed;G.Tone(734,.08);G.Split=A.Elapsed+P.Penalty;
            if(G.Route.Tag==TEXT("airshow")&&P.Next>R.Next) {
                const float Cost=P.Penalty-R.Penalty;
                G.Notify(Cost>.1f?FString::Printf(TEXT("GATE PENALTY    +%.0f s"),Cost):FString(TEXT("PERFECT GATE")),1.32f);
            }
        }
        R.Next=G.Race?FMath::Clamp(int(P.Next),1,G.CourseFor(R).Gates.Num()-((P.Flags&4)?0:1)):1;
        R.Lap=FMath::Clamp(int(P.Lap),1,30);
        if(G.InStint()){
            auto& Plan=R.Stint;
            const int Prior=Plan.Phase;
            P.Rubber.Apply(R,ServerIndex,!Local);
            if(!Local&&Prior!=Plan.Phase) {
                if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_STOP guest slot=%d phase=%d set=%d tread=%.2f road=%.2f"),ServerIndex,Plan.Phase,S.Tyres.Compound,S.Tyres.Life(),G.Rules.Wet);
                if(Plan.Phase==FStint::Leaving){Plan.Release=G.Elapsed;G.Tone(1220,.17f);}
                if(Plan.Phase==FStint::Working){Plan.Duration=3.15f+4.1f*S.Damage;Plan.Work=Plan.Duration*Plan.Service;}
                if(Plan.Phase==FStint::Track){Plan.Request=0;G.Notify(TEXT("EXIT    /    YOUR CONTROL"),1.85f);}
            }
        }
        R.Distance=P.Distance;R.Time=P.Time;R.Penalty=P.Penalty;R.Award=P.Progress;
        if(!(R.Done||R.Out)&&(P.Flags&12))R.LastGate=A.Elapsed;
        if(G.FuseRace()) {
            const float Seconds=P.Fuse/51.f;
            if(!Local&&!R.Out)G.FuseTone(R.Fuse,Seconds);
            R.Fuse=Seconds;
            if(!R.Out&&(P.Flags&8)&&!NewEpoch)G.FusePop(R);
        }
        R.Done=P.Flags&4;R.Out=P.Flags&8;
        if(G.Armed()&&G.Combat)G.Combat->ReceivePose(G,Local,P.Weapon);
    }
    if(!G.Race||G.Finished)return;
    if(G.Arena&&Latest)G.Arena->Receive(A.Sport,G);
    if(G.StyleRace()&&Latest)G.FreestyleEnd=A.Sport.Pause;
    // Rankings depend on the whole field. Wait for every batch to have
    // crossed this tick or a later tick before committing a local result.
    const bool Sport=G.Arena||G.StyleRace();
    if(!PendingResult&&(Sport?bool(A.Sport.End):(G.Me().Done||G.Me().Out)))PendingResult=A.Counter;
    if(!PendingResult)return;
    for(int I=0;I<A.Total;I+=Batch)if(LastBatch[I/Batch]<PendingResult)return;
    if(G.FinalTiming()) {
        G.ClassifyTime();
        if(!G.Finished)PendingResult=0;
    } else if(G.StyleRace()) {
        if(!G.Racers.ContainsByPredicate([](const FRacer& R){return !R.Done&&!R.Out;}))G.WrapUp();
    } else if(G.Arena) {
        if(G.Me().Done||G.Me().Out)G.Arena->Finish(G);
    } else if(G.Me().Done||G.Me().Out)G.WrapUp();
}

void FSession::NetTick(float Dt) {
    if(!Link||ResultsFrozen)return;
    auto& L=*Link;
    if(ViaRelay()) {
#if !UE_BUILD_SHIPPING
        if(Bench&&!Hosting&&Race&&Elapsed>2.2f&&!L.Interrupted&&FParse::Param(FCommandLine::Get(),TEXT("ODRejoinCheck"))){
            L.Interrupted=true;L.Socket.Interrupt();
        }
#endif
        const int Error=L.Socket.RoomError();
        if(Error){
            LostRoom(Hosting?TEXT("Room service at capacity or room closed. Please try again."):
                Error==4?TEXT("Room full. Try another room."):L.Acknowledged?
                TEXT("The host closed the room."):TEXT("Code not found. Check it with your host."));
            return;
        }
        // An idle free instance may take a minute to start. Only retry transport
        // failures here. An explicit rejection always returns to the menu.
        if(!L.Acknowledged&&!L.Socket.Ready()){
            L.RoomWait+=Dt;
            if(L.RoomWait>95.f){LostRoom(TEXT("Connection timed out. Check your internet and try again."));return;}
            if(L.RoomWait>5.f)RoomStatus=TEXT("Waking up the server. This can take a minute.");
            if(L.Socket.Closed()&&L.RoomWait>=L.NextRetry){
                L.Socket.Retry();L.NextRetry=L.RoomWait+4.f;
            }
            return;
        }
        const bool Resume=!Hosting&&L.Acknowledged&&!Finished&&L.Joined;
        if(Resume&&L.LastHeard>2.f&&!L.RoomWait)L.Socket.Interrupt();
        if(Resume&&!L.Socket.Ready()&&L.RoomWait<5.5f){
            if(!L.RoomWait)Notify(TEXT("Reconnecting to host"));
            L.RoomWait+=Dt;
            if(L.Socket.Closed()&&L.RoomWait>=L.NextRetry){
                L.Socket.Retry();L.NextRetry=L.RoomWait+.68f;
            }
            return;
        }
        if(L.Socket.Closed()||(L.RoomWait>5.5f&&L.Acknowledged)){
            LostRoom(TEXT("Disconnected from the room. Please reconnect."));
            return;
        }
        if(Total>=L.NextPulse){L.NextPulse=Total+3.f;L.Socket.Pulse();}
        if(L.Acknowledged&&L.RoomWait>0) {
            L.RoomWait=L.NextRetry=L.LastHeard=0;
            L.SendTime=1.f;
            Notify(TEXT("Reconnected"));
            if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_ROOM resumed slot=%d"),L.Slot);
        }
        if(!L.Acknowledged){
            L.Acknowledged=true;L.RoomWait=L.NextRetry=0;
            if(Hosting){
                RoomCode=L.Socket.AccessCode();
                RoomPending=false;RoomStatus.Reset();
            }else RoomStatus=TEXT("Waiting for the host…");
            NetworkNote=Hosting?TEXT("Room open"):TEXT("Waiting for the host");
            if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_ROOM ready host=%d"),Hosting);
            Refresh();
        }
    }
    int32 Limit=128;
    auto Sender=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
    while(Limit-->0) {
        alignas(8) uint8 Packet[1400];
        int Got=0;
        if(!L.Socket.Receive(*Sender,Packet,Got))break;
        if(Hosting&&Got==sizeof(FInput)) {
            FInput I;FMemory::Memcpy(&I,Packet,sizeof(I));L.ReadClient(*this,I,*Sender);
        } else if(!Hosting&&Got==sizeof(FHaulPacket)&&*Sender==*L.Host&&Tow) {
            FHaulPacket Freight{};FMemory::Memcpy(&Freight,Packet,sizeof(Freight));
            if(Freight.Magic==Version&&Freight.Identity==L.Identity&&Freight.Code==uint32(Pin)&&Freight.Epoch==L.Epoch&&
                Freight.Sequence>L.HaulSequence&&Cargo::Valid(Freight.Payload,Racers.Num())) {
                L.HaulSequence=Freight.Sequence;Tow->Apply(Freight.Payload,L.Slot);
            }
        } else if(!Hosting&&Got==sizeof(FDrivers)&&*Sender==*L.Host) {
            FDrivers GroupPacket{};FMemory::Memcpy(&GroupPacket,Packet,sizeof(GroupPacket));L.ReadRoster(*this,GroupPacket);
        } else if(!Hosting&&Got==sizeof(FActionBlock)&&*Sender==*L.Host) {
            FActionBlock ActionPacket{};FMemory::Memcpy(&ActionPacket,Packet,sizeof(ActionPacket));
            if(Armed()&&Combat&&ActionPacket.Magic==Version&&ActionPacket.Identity==L.Identity&&ActionPacket.Epoch==L.Epoch&&ActionPacket.Code==uint32(Pin)&&
                ActionPacket.Payload.Count<=UE_ARRAY_COUNT(ActionPacket.Payload.Items))Combat->ReceiveEffects(*this,ActionPacket.Payload);
        } else if(!Hosting&&Got==sizeof(FBlueprintBlock)&&*Sender==*L.Host) {
            FBlueprintBlock B;FMemory::Memcpy(&B,Packet,sizeof(B));L.ReceiveBlock(*this,B);
        } else if(!Hosting&&Got==sizeof(FFrame)&&*Sender==*L.Host) {
            FFrame A;FMemory::Memcpy(&A,Packet,sizeof(A));L.ReadServer(*this,A);
        }
    }
    if(Hosting) {
        for(int J=L.Clients.Num()-1;J>=0;--J) {
            auto& P=L.Clients[J];
            P.Age+=Dt;
            if(P.Age>.31 && Racers.IsValidIndex(J+1)) Racers[J+1].Input=FControls();
            if(P.Age>7 || P.Gone) {
                if(Race||League.Locked()) {
                    P.Gone=true;
                    if(League.Locked()&&Lobby.Open&&!Lobby.Seats[J+1].Ready){Lobby.Seats[J+1].Ready=1;Refresh();}
                    if(Racers.IsValidIndex(J+1)&&!Racers[J+1].Done) {
                        auto& R=Racers[J+1];
                        if(Relay.Active||League.Locked()){R.Out=false;R.NetSlot=-1;R.Name=SeatName(J+1);}
                        else R.Out=true;
                    }
                } else {
                    if(Racers.IsValidIndex(J+1)) {
                        if(Tow)for(int K=J+1;K<Racers.Num();++K)Tow->Respawn(*this,K);
                        auto& R=Racers[J+1];R.Art.Clear();if(R.Actor)R.Actor->Destroy();
                        if(Combat)Combat->ForgetDriver(J+1);
                        Racers.RemoveAt(J+1);
                    }
                    if(Lobby.Open) {
                        for(int Index=J+1;Index<L.Clients.Num();++Index)Lobby.Seats[Index]=Lobby.Seats[Index+1];
                        if(Lobby.Runner>J+1)--Lobby.Runner;
                        else if(Lobby.Runner==J+1)Lobby.Runner=1;
                    }
                    L.Clients.RemoveAt(J);NetGrid();Notify(TEXT("Driver disconnected"));Refresh();
                }
            }
        }
    } else {
        L.LastHeard+=Dt;
        if(L.LastHeard>7) {
            LostRoom(L.Joined?TEXT("Session ended or host unavailable"):TEXT("Unable to join. Check the build and join before the race."));return;
        }
        for(int I=1;I<Racers.Num();++I) {
            auto& E=L.Estimates[I];if(!E.Frame)continue;
            const auto& P=E.Pose;
            auto& S=Racers[I].S;
            // Allow half the estimated transit time, discounting the wait
            // until the next server tick. Bound the forecast under loss.
            const float Delay=FMath::Clamp((L.RoundTrip-16.f-.7f*L.Jitter)*.0005f,0.f,.065f);
            const float Horizon=FMath::Clamp(.116f+L.Jitter*.00045f,.116f,.16f);
            const bool Stopped=Racers[I].Done||Racers[I].Out||Count>0;
            const double Lead=Stopped?0.:FMath::Min(E.Age+Delay,Horizon);
            const double Advance=Stopped?0.:FMath::Clamp((Horizon-Lead)*20.,0.,1.)*Dt;
            E.Age+=Dt;
            S.Vel=FVector(P.U,P.V,P.W)+E.Acceleration*Lead;
            const FVector Goal=FVector(P.X,P.Y,P.Z)+S.Vel*Lead-E.Acceleration*(.5*Lead*Lead);
            const FQuat Start=FQuat(P.QX,P.QY,P.QZ,P.QW).GetNormalized();
            const FQuat Q=FQuat::MakeFromRotationVector(E.Spin*Lead)*Start;
            const double K=1.-FMath::Exp(-Dt*FMath::Clamp(24.-.10*L.Jitter,13.,24.));
            const bool WarpPose=Stopped||FVector::DistSquared(S.Pos,Goal)>16.*16.;
            S.Pos=WarpPose?Goal:FMath::Lerp(S.Pos+S.Vel*Advance,Goal,K);
            S.Rot=WarpPose?Q:FQuat::Slerp(FQuat::MakeFromRotationVector(E.Spin*Advance)*S.Rot,Q,K);
            S.Omega=Stopped?FVector::ZeroVector:E.Spin;
            S.Rpm=P.RPM;S.Gear=P.Gear-1;S.Steer=P.Steer;S.Lean=P.Lean;S.Deployed=P.Deployed;
            S.Speed=S.Vel.Size();S.Grounded=P.Flags&1;S.InWater=P.Flags&2;S.Boosting=P.Flags&16;S.Engaged=P.Flags&32;
            for(auto& Tire:S.Wheels)Tire.Spin+=Dt*S.Speed/Racers[I].V.WheelRadius;
        }
        double K=1-FMath::Exp(-Dt*10.);
        Me().S.Pos+=L.Correct*K;L.Correct*=1-K;
        FQuat Turn=FQuat::Slerp(FQuat::Identity,L.TurnBy,K);
        Me().S.Rot=(Turn*Me().S.Rot).GetNormalized();L.TurnBy=L.TurnBy*Turn.Inverse();
    }
    L.SendTime+=Dt;
    if(L.SendTime>=(Hosting?1.f/30:L.Joined?1.f/60:.36f)) {
        L.SendTime=0;
        if(Hosting)L.Publish(*this);else L.Submit(*this);
    }
}
FString FSession::SeatName(int32 Seat)const {
    if(!Link||Seat<0||Seat>=NetSize())return {};
    FString Name;
    if(Hosting)Name=Seat?Link->Clients[Seat-1].Name:DriverAlias;
    else Name=Seat==Link->Slot?DriverAlias:Link->Names[Seat];
    if(Hosting&&Seat&&League.Locked()&&Link->Clients[Seat-1].Gone)
        return (Name.IsEmpty()?FString::Printf(TEXT("Driver %02d"),Seat+1):Name.Left(12))+TEXT(" AI");
    if(!Name.IsEmpty())return Name;
    return Seat?FString::Printf(TEXT("Driver %02d"),Seat+1):FString(TEXT("Host"));
}
int32 FSession::Latency(int32 Seat)const {
    if(!Link||Seat<1||Seat>=NetSize())return 0;
    if(Hosting)return Link->Clients[Seat-1].Latency;
    return Seat==Link->Slot?FMath::RoundToInt(Link->RoundTrip):Link->Ping[Seat];
}
void FSession::LabelRacers() {
    if(!Link)return;
    for(int I=1;I<Racers.Num();++I) {
        auto& R=Racers[I];
        if(R.NetSlot>=0&&R.NetSlot<NetSize())R.Name=SeatName(R.NetSlot);
    }
}
void FConvoy::ReadRoster(FSession& G,const FDrivers& A) {
    if(A.Magic!=Version||A.Identity!=Identity||A.Code!=uint32(G.Pin)||!Joined||A.Epoch!=Epoch||A.Count!=Human||A.Count>Seats||A.Sequence<=LastRoster)return;
    LastRoster=A.Sequence;
    G.League.Receive(G,A.Table);
    bool Changed=false;
    for(int I=0;I<Human;++I) {
        const FString Name=A.Names[I].Read();
        if(Name!=Names[I]){Names[I]=Name;Changed=true;}
        Ping[I]=FMath::Min(int(A.Ping[I]),1500);
        const auto& Build=A.Builds[I];
        if(I==Slot||!G.Fleet.IsValidIndex(Build.Model)||!Shared[I].Accept(Build))continue;
        const int Local=I==0?Slot:I;
        if(G.Racers.IsValidIndex(Local)) {
            auto& R=G.Racers[Local];
            if(G.Fleet[Build.Model].Id==R.V.Id)G.Vehicle(R,Build.Model,true);
        }
    }
    if(Changed) {
        G.LabelRacers();
        if(G.Screen==EScreen::Staging)G.Refresh();
        if(G.Bench)UE_LOG(LogTemp,Display,TEXT("OD_ROSTER local=%d host=%s guest=%s count=%d ping=%.1f"),Slot,*Names[0],*Names[1],Human,RoundTrip);
    }
}
}
