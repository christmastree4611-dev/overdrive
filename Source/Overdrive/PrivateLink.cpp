#include "PrivateLink.h"
#include "Session.h"
#include "SessionDirectory.h"
#include "Common/UdpSocketBuilder.h"
#include "Sockets.h"
#include "SocketSubsystem.h"
#include "WebSocketsModule.h"
#include "IWebSocket.h"
#include "Containers/Queue.h"
#include <atomic>

namespace OD::LinkWire {
namespace {
// The only non-TLS endpoint is a loopback transport for automated tests.
// No network address or URL can be supplied by another player.
FString Server() {
#if !UE_BUILD_SHIPPING
    if(FParse::Param(FCommandLine::Get(),TEXT("ODLocalRelay")))return TEXT("ws://127.0.0.1:35817/overdrive");
#endif
    return TEXT("wss://overdrive-rooms-4611.onrender.com/overdrive");
}
}
constexpr int32 MaxDatagram=1400;
struct FRemoteRoom {
    TSharedPtr<IWebSocket> Socket;
    TArray<uint8> Pending;
    TQueue<TArray<uint8>> Received;
    std::atomic_int Depth{0};
    std::atomic_bool Failed{false},Joined{false};
    bool Host=false,Closing=false;
    FString Access,Ticket,Code;
    std::atomic_int Reason{0};

    void Read(const void* Data,SIZE_T Size,SIZE_T More) {
        if(Failed||Size>MaxDatagram+2||More>MaxDatagram+2||
            Size+More+Pending.Num()>MaxDatagram+2) {Failed=true;return;}
        Pending.Append(static_cast<const uint8*>(Data),int32(Size));
        if(More)return;
        if(Pending.Num()==4&&!Pending[0]&&!Pending[1]&&Pending[2]==0x7b&&Pending[3]==5){
            Reason=5;Failed=true;return;
        }
        if(!Joined){
            if(Pending.Num()<4||Pending[0]||Pending[1]||Pending[2]!=0x7b){Failed=true;return;}
            if(Pending[3]==3||Pending[3]==4){Reason=Pending[3];Failed=true;return;}
            if(Host&&Pending.Num()==12&&Pending[3]==1){
                for(int I=4;I<12;++I)Code.AppendChar(TCHAR(Pending[I]));
                if(FSession::CleanCode(Code)!=Code){Failed=true;return;}
            } else if(Host||Pending.Num()!=4||Pending[3]!=2){Failed=true;return;}
            Pending.Reset();Joined=true;return;
        }
        if(Pending.Num()<10||Host!=bool(Pending[0]||Pending[1])){Failed=true;return;}
        if(Depth>=384){Pending.Reset();return;}
        ++Depth;
        Received.Enqueue(MoveTemp(Pending));
    }
    void Start(bool Serve,const FString& Request,const FString& Seat=FString()) {
        Host=Serve;
        Access=Request;
        TMap<FString,FString> Headers;
        Headers.Add(TEXT("Authorization"),TEXT("Bearer ")+Access);
        if(!Host){
            Ticket=Seat.IsEmpty()?FGuid::NewGuid().ToString(EGuidFormats::Digits):Seat;
            Headers.Add(TEXT("X-Aurora-Driver"),Ticket);
        }
        Socket=FWebSocketsModule::Get().CreateWebSocket(Server(),FString(TEXT("aurora-drive-v1")),Headers);
        Socket->SetTextMessageMemoryLimit(1402);
        Socket->OnRawMessage().AddRaw(this,&FRemoteRoom::Read);
        Socket->OnConnectionError().AddLambda([this](const FString&){Failed=true;});
        Socket->OnClosed().AddLambda([this](int32,const FString&,bool){Failed=true;});
        Socket->Connect();
    }
    ~FRemoteRoom(){
        if(!Socket)return;
        Socket->OnRawMessage().Clear();
        Socket->OnConnectionError().Clear();
        Socket->OnClosed().Clear();
        if(!Closing&&Socket->IsConnected()){
            // Proxies can terminate WebSockets independently on the two legs.
            // End the room explicitly instead of relying on a TCP close.
            if(Joined&&!Failed){
                const uint8 Leave[]={0,0,0x7b,6};
                Socket->Send(Leave,sizeof(Leave),true);
            }
            Socket->Close();
        }
    }
};
FPacketPipe::~FPacketPipe(){
    if(UDP){UDP->Close();ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM)->DestroySocket(UDP);}
}
bool FPacketPipe::Connect(bool Serve,const FString& Invite) {
    if(!Invite.IsEmpty()) {
        if(Serve?Invite!=TEXT("CREATE"):(!Invite.StartsWith(TEXT("JOIN-"))||Invite.Len()!=13||FSession::CleanCode(Invite.Mid(5))!=Invite.Mid(5)))return false;
        Remote=MakeShared<FRemoteRoom>();
        Remote->Start(Serve,Invite);
        return true;
    }
    const auto Bind=FParse::Param(FCommandLine::Get(),TEXT("ODPair"))?FIPv4Address::InternalLoopback:FIPv4Address::Any;
    UDP=FUdpSocketBuilder(TEXT("Aurora session")).BoundToEndpoint(FIPv4Endpoint(Bind,Serve?Port:0)).AsNonBlocking().WithReceiveBufferSize(512*1024).Build();
    return UDP!=nullptr;
}
FString FPacketPipe::AccessCode() const {return Remote&&Remote->Joined?Remote->Code:FString();}
int FPacketPipe::RoomError() const {return Remote?Remote->Reason.load():0;}
void FPacketPipe::Retry() {
    if(!Remote||Remote->Reason)return;
    const auto Previous=Remote;
    Remote=MakeShared<FRemoteRoom>();
    Remote->Start(Previous->Host,Previous->Access,Previous->Ticket);
}
void FPacketPipe::Pulse(){
    if(Remote&&Ready()){
        const uint8 Ping[]={0,0,0x7b,7};
        Remote->Socket->Send(Ping,sizeof(Ping),true);
    }
}
void FPacketPipe::Interrupt(){
    if(Remote&&!Remote->Host){Remote->Failed=true;Remote->Closing=true;Remote->Socket->Close();}
}
bool FPacketPipe::Ready()const {return UDP||(Remote&&Remote->Joined&&!Remote->Failed);}
bool FPacketPipe::Closed()const {return Remote&&Remote->Failed;}
void FPacketPipe::Transmit(const FInternetAddr& Address,const uint8* Data,int32 Size){
    if(UDP){
        int Sent=0;
        UDP->SendTo(Data,Size,Sent,Address);
    }else if(Remote&&Remote->Joined&&!Remote->Failed&&Size<=MaxDatagram){
        uint8 Packet[MaxDatagram+2];
        const uint16 Id=Remote->Host?uint16(Address.GetPort()):0;
        Packet[0]=uint8(Id);Packet[1]=uint8(Id>>8);
        FMemory::Memcpy(Packet+2,Data,Size);
        Remote->Socket->Send(Packet,Size+2,true);
    }
}
bool FPacketPipe::Receive(FInternetAddr& From,uint8* Data,int32& Got) {
    if(UDP){
        uint32 Available=0;
        return UDP->HasPendingData(Available)&&UDP->RecvFrom(Data,MaxDatagram,Got,From);
    }
    TArray<uint8> Packet;
    if(!Remote||!Remote->Received.Dequeue(Packet))return false;
    --Remote->Depth;
    From.SetIp(FIPv4Address::InternalLoopback.Value);
    From.SetPort(Remote->Host?(Packet[0]|(Packet[1]<<8)):Port);
    Got=Packet.Num()-2;
    FMemory::Memcpy(Data,Packet.GetData()+2,Got);
    return true;
}
}
