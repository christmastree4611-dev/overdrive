#include "DashShared.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Actor.h"
#include "Combat.h"
#include "ProceduralMeshComponent.h"

namespace OD {
struct FGallery {
    struct FPlinth {
        TArray<int32> Collection;
        int32 Index=0,Drawn=-1;
        FVehicleArt Art;
        AActor* Actor=nullptr;
        FState Pose;
        int32 Car()const {return Collection.IsValidIndex(Index)?Collection[Index]:INDEX_NONE;}
        void Rotate(int32 D){if(Collection.Num())Index=(Index+D+Collection.Num())%Collection.Num();}
    } Stands[3];
    int32 Stage=0;
    int32 Close=-1;
    float Viewed=0;
    bool Visible=false;
    void Init(FSession& G) {
        for(int I=0;I<G.Fleet.Num();++I) {
            const auto& V=G.Fleet[I];
            if(V.Air()||V.Sea()||V.Height>3.25f||V.Length>8.75f||V.Width>4.5f)continue;
            const bool Wild=V.Kind!=EKind::Car||!V.Ability.IsEmpty()||V.Travel>.3f||V.Height>1.79f;
            const bool Super=V.TopSpeed>85.f||V.Aero>.9f||V.Grip>1.39f;
            Stands[Wild?2:Super?0:1].Collection.Add(I);
        }
        const TCHAR* Lead[]={TEXT("flux"),TEXT("nova"),TEXT("talon")};
        for(int I=0;I<3;++I) {
            auto& P=Stands[I];
            P.Index=FMath::Max(0,P.Collection.IndexOfByKey(G.Id(Lead[I])));
        }
    }
};
void FSession::LeaveGallery() {
    LeaveMeet();
    if(!Gallery)return;
    for(auto& P:Gallery->Stands) {
        P.Art.Clear();
        if(IsValid(P.Actor))P.Actor->Destroy();
        P.Actor=nullptr;
    }
    Gallery.Reset();
}
void FSession::GalleryTick(float Dt) {
    MeetTick(Dt);
    const bool Near=!Race&&!Online&&FVector::DistSquared(PlayerPosition(),FShowroom::Stand(1))<FMath::Square(138.);
    if(!Near) {
        if(Gallery&&Gallery->Visible) {
            for(auto& P:Gallery->Stands)if(P.Actor)P.Actor->SetActorHiddenInGame(true);
            Gallery->Visible=false;
        }
        return;
    }
    if(!Gallery) {
        Gallery=MakeShared<FGallery>();
        Gallery->Init(*this);
    }
    const bool Show=Screen==EScreen::Drive||Screen==EScreen::Pause||Screen==EScreen::Garage;
    const bool Change=Gallery->Visible!=Show;
    Gallery->Visible=Show;
    bool Assembled=false;
    for(int I=0;I<3;++I) {
        auto& P=Gallery->Stands[I];
        if(P.Actor&&Change)P.Actor->SetActorHiddenInGame(!Show);
        if(!Show||!Fleet.IsValidIndex(P.Car()))continue;
        P.Pose.Pos=FShowroom::Stand(I);
        P.Pose.Rot=FRotator(0,FShowroom::Yaw(I,SimTime),0).Quaternion();
        P.Pose.Grounded=true;
        if(Headless)continue;
        if(P.Car()!=P.Drawn) {
            if(Assembled)continue;
            if(!P.Actor)P.Actor=Anchor();
            if(!P.Actor)continue;
            P.Art.Clear();
            const auto& V=Fleet[P.Car()];
            P.Art.Build(P.Actor,V,V.Paint);
            P.Art.Occupied(false);
            P.Drawn=P.Car();Assembled=true;
        }
        P.Actor->SetActorLocationAndRotation(P.Pose.Pos*100.,P.Pose.Rot);
        P.Art.Update(P.Pose,Dt);
    }
    if(Bench&&Test==TEXT("gallery")&&Gallery->Stage==0) {
        UE_LOG(LogTemp,Display,TEXT("OD_GALLERY active=%d cars=%d/%d/%d"),GallerySlot(),Gallery->Stands[0].Collection.Num(),Gallery->Stands[1].Collection.Num(),Gallery->Stands[2].Collection.Num());
        Gallery->Stage=1;
    }
}
int FSession::GallerySlot() const {
    if(Meet){int32 Slot=MeetSlot();if(Slot>=0)return 4+Slot;}
    if(Race||Online||!Gallery||!Gallery->Visible)return -1;
    const auto& Foot=Me().Foot;
    const FVector Here=PlayerPosition();
    if(FVector::DistSquared(Here,FShowroom::Garage())<FMath::Square(FShowroom::GarageRange))return 3;
    if(Foot.Active)for(int I=0;I<3;++I)
        if(FVector::DistSquared(Here,FShowroom::Switch(I))<FMath::Square(FShowroom::Range))return I;
    return -1;
}
bool FSession::GalleryInput() {
    const int I=GallerySlot();
    if(I<0)return false;
    if(I>=4)return MeetInput(I-4);
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    const bool Trial=Bench&&Test==TEXT("delivery");
    const bool Use=Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Right)||(Trial&&Gallery->Stage==1&&Total>.9f);
    if(I==3) {
        if(!Use)return false;
        if(!Me().Foot.Active&&Me().S.Speed>2.f){Notify(TEXT("Stop in the service bay"));return true;}
        if(Me().Foot.Active) {
            if(Combat)Combat->Clear(*this);
            Warp(Me().V.Sea()||Me().V.Air()||Me().V.Length>9?Me().S.Pos:FShowroom::Garage(),FRotator(0,-90,0).Quaternion());
        }
        Menu(EScreen::Garage);
        return true;
    }
    auto& P=Gallery->Stands[I];
    if(Use&&Fleet.IsValidIndex(P.Car())) {
        const int Model=P.Car();
        if(Combat)Combat->Clear(*this);
        Selected=Model;
        Vehicle(Me(),Selected);
        Warp(FShowroom::Exit(),FRotator(0,FShowroom::ExitYaw,0).Quaternion());
        Me().Input={};
        Notify(TEXT("Test drive   /   ")+Me().V.Name);
        Tone(900,.14f);
        if(Trial)UE_LOG(LogTemp,Display,TEXT("OD_DELIVERY active=%d choice=%d vehicle=%s at=%s"),Me().Foot.Active,Selected,*Me().V.Id,*Me().S.Pos.ToCompactString());
        return true;
    }
    const bool Next=Press(EKeys::E)||Press(EKeys::Gamepad_RightShoulder)||(Trial&&Gallery->Stage==0&&Total>.4f);
    const bool Prev=Press(EKeys::Q)||Press(EKeys::Gamepad_LeftShoulder);
    if(Next||Prev) {
        P.Rotate(Next?1:-1);
        Gallery->Close=I;Gallery->Viewed=Total;
        Tone(530,.073f);
        if(Trial){Gallery->Stage=1;UE_LOG(LogTemp,Display,TEXT("OD_CONSOLE stand=%d preview=%d"),I,P.Car());}
    }
    return false;
}
bool FSession::GalleryView() {
    if(Meet&&MeetView())return true;
    if(!Gallery||Gallery->Close<0)return false;
    auto& Ped=Me().Foot;
    const float Age=Total-Gallery->Viewed;
    if(Age>4.5f||GallerySlot()!=Gallery->Close||FMath::Abs(Ped.Ahead)+FMath::Abs(Ped.Side)>.07f||Ped.Jump>0||
       (Armed()&&Combat&&(Combat->Aiming()||Combat->WheelOpen()))) {
        Gallery->Close=-1;
        Cut=true;
        return false;
    }
    const int I=Gallery->Close;
    const auto& Stand=Gallery->Stands[I];
    const auto& V=Fleet[Stand.Car()];
    const double Factor=FMath::Clamp(V.Length*.213,.72,1.43);
    const double Offset=.58+.19*FMath::Sin(Age*.87);
    const FVector Aim=Stand.Pose.Pos+FVector(0,0,V.Height*.48);
    CamPos=Aim+FVector(6.3*FMath::Cos(Offset),6.3*FMath::Sin(Offset),1.15)*FMath::Min(1.23,Factor);
    CamRot=(Aim-CamPos).ToOrientationQuat();
    CamFov=Factor>1.23?62.f:55.f;
    if(Dome)Dome->SetWorldLocation(CamPos*100.);
    return true;
}
void FSession::GalleryContact(FVector& Point,FVector& Velocity,double Radius,double Height) const {
    if(Meet)MeetContact(Point,Velocity,Radius,Height);
    if(!Gallery||!Gallery->Visible||FVector::DistSquared2D(Point,FShowroom::Stand(1))>26*26)return;
    for(auto& P:Gallery->Stands) {
        if(!Fleet.IsValidIndex(P.Car()))continue;
        const FVector Rel=Point-P.Pose.Pos;
        const FSpec& V=Fleet[P.Car()];
        if(Rel.Z>V.Height||Rel.Z<-Height||Rel.SizeSquared2D()>81.)continue;
        const FVector Local=P.Pose.Rot.UnrotateVector(Rel);
        const double X=Radius+V.Length*.48-FMath::Abs(Local.X);
        const double Y=Radius+V.Width*.48-FMath::Abs(Local.Y);
        if(X<=0||Y<=0)continue;
        const FVector Normal=X<Y?P.Pose.Rot.GetForwardVector()*(Local.X>0?1.:-1.):P.Pose.Rot.GetRightVector()*(Local.Y>0?1.:-1.);
        Point+=Normal*FMath::Min(X,Y);
        Velocity-=Normal*FMath::Min(0.,Velocity|Normal);
    }
}
void FSession::GalleryHUD(AODHUD& H,UCanvas* Canvas) {
    if(Meet)MeetHUD(H,Canvas);
    if(!Gallery||!Gallery->Visible)return;
    using namespace Dash;
    const int I=GallerySlot();
    if(I<0) {
        const FVector Pos=PlayerPosition();
        if(FVector::DistSquared(Pos,FVector(-56,-344,4.2))>FMath::Square(25.)||Me().S.Speed>14.f)return;
        FPage D(H,Canvas);
        D.Box(45,192,388,66,Panel);D.Box(45,192,5,66,Mint);
        D.Text(TEXT("AURORA   /   MOTOR GALLERY"),62,201,20,Mint);
        D.Text(Me().Foot.Active?TEXT("Walk up to a console to choose a vehicle."):TEXT("J   Step out     /     Drive into the service bay"),62,230,17,White,0,360);
        return;
    }
    FPage D(H,Canvas);
    if(I==3) {
        D.Box(45,114,350,89,Panel);D.Box(45,114,5,89,Lemon);
        D.Text(TEXT("Service bay"),63,124,28,White);
        D.Text(Me().S.Speed>2.f?TEXT("Stop to service your vehicle"):TEXT("ENTER   or   Pad B     Tune vehicle"),63,166,17,Lemon);
        return;
    }
    const auto& P=Gallery->Stands[I];
    if(!Fleet.IsValidIndex(P.Car()))return;
    const auto& V=Fleet[P.Car()];
    const TCHAR* Themes[]={TEXT("PERFORMANCE"),TEXT("STREET"),TEXT("SPECIALISTS")};
    D.Box(45,114,400,170,Panel);D.Box(45,114,5,170,Mint);
    D.Text(FString::Printf(TEXT("%s      %02d / %02d"),Themes[I],P.Index+1,P.Collection.Num()),63,124,18,Mint);
    D.Text(V.Name,63,151,32,White,0,355);
    D.Text(FString::Printf(TEXT("%s    /    %.0f kW    /    %.0f kg"),*V.Class,V.Power,V.Mass),63,192,19,Ash,0,358);
    D.Text(TEXT("Q / E   or   LB / RB     Change vehicle"),63,226,17,White);
    D.Text(TEXT("ENTER   or   Pad B     Test drive"),63,251,18,Lemon);
}
}
