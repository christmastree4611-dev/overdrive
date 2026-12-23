#pragma once
#include "CoreMinimal.h"
class FInternetAddr;
class FSocket;

namespace OD::LinkWire {
struct FRemoteRoom;

// Keep the same game datagrams and authorisation checks on both transports.
// A relay socket only talks to the configured server. Guest handles never
// become network addresses on the user's machine.
struct FPacketPipe {
    FSocket* UDP=nullptr;
    TSharedPtr<FRemoteRoom> Remote;
    FString AccessCode()const;
    int RoomError()const;
    ~FPacketPipe();
    bool Connect(bool Serve,const FString& Invite);
    bool Ready() const;
    bool Closed() const;
    void Retry();
    void Interrupt();
    void Pulse();
    void Transmit(const FInternetAddr& Address,const uint8* Data,int32 Size);
    bool Receive(FInternetAddr& From,uint8* Data,int32& Got);
};
}
