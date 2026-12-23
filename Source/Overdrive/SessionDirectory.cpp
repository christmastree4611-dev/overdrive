#include "SessionDirectory.h"
#include "Session.h"
#include "Common/UdpSocketBuilder.h"
#include "Sockets.h"
#include "SocketSubsystem.h"

namespace OD {
// Hosts advertise only when explicitly listed and available to join.
// A local advertisement never carries the join code or a driver identifier.
struct FDirectory {
    static constexpr uint16 BeaconPort=35792;
    struct FNotice {
        uint32 Payload=0x41555241,Version=LinkWire::Version;
        LinkWire::FDriverLabel Name;
        uint8 Count=0;
    };
    FSocket* Socket=nullptr;
    bool Sender=false;
    double SendAt=0;
    TSharedPtr<FInternetAddr> Destination;
    ~FDirectory() {
        if(Socket){Socket->Close();ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(Socket);}
    }
    bool Start(bool Host,bool Test) {
        Sender=Host;
        const FIPv4Address Group(239,255,43,91);
        const FIPv4Address Bind=Test?FIPv4Address::InternalLoopback:FIPv4Address::Any;
        FUdpSocketBuilder Builder(TEXT("Port Aurora local listings"));
        Builder.AsNonBlocking().BoundToEndpoint(FIPv4Endpoint(Bind,Host?0:BeaconPort));
        if(Host) {
            Destination=FIPv4Endpoint(Test?Bind:Group,BeaconPort).ToInternetAddr();
            Builder.WithMulticastTtl(1).WithMulticastLoopback();
        } else {
            Builder.AsReusable();
            if(!Test)Builder.JoinedToGroup(Group);
        }
        Socket=Builder.Build();
        return Socket!=nullptr;
    }
};

void FSession::ListenForRooms() {
    if(Online||Screen!=EScreen::Network)return;
    RoomIndex=0;LocalRooms.Reset();
    RoomSearch=MakeShared<FDirectory>();
    if(!RoomSearch->Start(false,Bench)) {
        RoomSearch.Reset();
        Notify(TEXT("Local listings unavailable   /   Enter an address"));
    }
    Refresh();
}

void FSession::SelectRoom() {
    if(!LocalRooms.IsValidIndex(RoomIndex))return;
    ConnectTo=LocalRooms[RoomIndex].Address;
    RoomSearch.Reset();LocalRooms.Reset();RoomIndex=0;
    FieldValue.Reset();Typing=true;ReplaceField=false;NetworkField=2;Cursor=2;
    Refresh();
}
void FSession::RoomTick() {
    const bool Send=Hosting&&Announce&&!Race&&NetSize()<LinkWire::Seats;
    if(RoomSearch&&(RoomSearch->Sender?!Send:(Online||Screen!=EScreen::Network))) {
        RoomSearch.Reset();LocalRooms.Reset();RoomIndex=0;
    }
    if(Send&&!RoomSearch) {
        RoomSearch=MakeShared<FDirectory>();
        if(!RoomSearch->Start(true,Bench)) {
            RoomSearch.Reset();Announce=false;
            Notify(TEXT("Could not list session   /   Direct join still available"));Refresh();
            return;
        }
    }
    if(!RoomSearch)return;
    auto& D=*RoomSearch;
    if(D.Sender) {
        if(Total<D.SendAt)return;
        D.SendAt=Total+.8;
        FDirectory::FNotice Notice{};
        Notice.Name.Set(DriverAlias.IsEmpty()?FString(TEXT("Port Aurora")):DriverAlias);Notice.Count=NetSize();
        int32 Bytes=0;
        D.Socket->SendTo(reinterpret_cast<const uint8*>(&Notice),sizeof(Notice),Bytes,*D.Destination);
        return;
    }
    bool Changed=LocalRooms.RemoveAll([this](const FOpenRoom& R){return Total-R.Last>3.6f;})>0;
    uint32 Pending=0;
    int Budget=24;
    while(Budget-->0&&D.Socket->HasPendingData(Pending)) {
        uint8 Packet[512];
        auto From=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->CreateInternetAddr();
        int32 Got=0;
        if(!D.Socket->RecvFrom(Packet,sizeof(Packet),Got,*From))break;
        if(Got!=sizeof(FDirectory::FNotice))continue;
        FDirectory::FNotice Incoming{};
        FMemory::Memcpy(&Incoming,Packet,sizeof(Incoming));
        if(Incoming.Payload!=0x41555241||Incoming.Version!=LinkWire::Version||!Incoming.Count||Incoming.Count>=LinkWire::Seats)continue;
        const auto IP=From->ToString(false);
        FIPv4Address Address;
        if(!FIPv4Address::Parse(IP,Address)||!(Address.IsLoopbackAddress()||Address.IsSiteLocalAddress()||Address.IsLinkLocal()))continue;
        const FString Name=Incoming.Name.Read();
        if(Name.IsEmpty())continue;
        int Index=LocalRooms.IndexOfByPredicate([&](const FOpenRoom& R){return IP==R.Address;});
        if(Index<0) {
            if(LocalRooms.Num()>=16)continue;
            Index=LocalRooms.AddDefaulted();Changed=true;
            if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_LOCAL found=%s room=%s drivers=%d"),*IP,*Name,Incoming.Count);
        }
        auto& Room=LocalRooms[Index];
        Changed|=Room.Name!=Name||Room.Players!=Incoming.Count;
        Room={Name,IP,Incoming.Count,Total};
    }
    if(Changed) {
        RoomIndex=FMath::Clamp(RoomIndex,0,FMath::Max(0,LocalRooms.Num()-1));Refresh();
    }
}
}
