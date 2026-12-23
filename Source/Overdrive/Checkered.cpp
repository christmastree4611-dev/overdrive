#include "DashShared.h"
#include "ProceduralMeshComponent.h"

namespace OD {
// A rival behind at the line can still win on corrected time. Continue only
// while a live driver can improve on the player's classified finish.
void FSession::ClassifyTime() {
    int Threat=-1;
    for(int I=1;I<Racers.Num();++I) {
        const auto& R=Racers[I];
        if(R.Done||R.Out||Elapsed+R.Penalty>=Me().Time)continue;
        if(Threat<0||R.Distance>Racers[Threat].Distance)Threat=I;
    }
    if(Threat<0) {
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_CLASSIFIED place=%d adjusted=%.3f reviewedAt=%.3f"),Rank(),Me().Time,Elapsed);
        Watch=0;Cut=true;WrapUp();return;
    }
    if(Watch!=Threat){Watch=Threat;Cut=true;}
}
void FSession::Coast(FRacer& R,float Dt) {
    // Results are locked. Preserve suspension and wheel motion after the line.
    FState& S=R.S;
    FControls C;
    C.Gas=R.V.Air()?.41f:0.f;
    C.Turn=R.Input.Turn*FMath::Clamp(1.f-FlagSeconds*1.44f,0.f,.5f);
    C.Pitch=R.Input.Pitch*.2f;
    Simulate(S,R.V,C,Rules,Dt,[this](auto& Origin,auto& Down,float Max){return Probe(Origin,Down,Max);});
    if(S.Pos.Z<270) {
        const double Half=FMath::Clamp(R.V.Width*.5,.36,2.75);
        Island.Resolve(S.Pos,S.Vel,Half,R.V.Height);
    }
    if(Track.Tiles.Num())Track.Constrain(S,R.V.Width*.5f);
}
bool FSession::BeginFinishCamera() {
    const bool Popped=FuseRace()&&Me().Out;
    if(!FinishCamera||Headless||Online||BowlRace()||WorkZone()||Arena||Hunt.Active||Relay.Active||
       (!Popped&&(Me().Out||!Me().Done||Me().S.Speed<1.5f))||
       (Bench&&Test!=TEXT("finish")&&Test!=TEXT("fuse")))return false;
    auto& R=Me();
    R.Art.SetCockpit(false);
    FlagSeconds=FlagRemainder=0;
    const double Length=FMath::Clamp(double(R.V.Length),3.2,24.);
    FlagRate=Popped?.24f:FMath::Clamp(float(Length*1.98/R.S.Speed),.084f,.44f);
    FlagPosition=R.S.Pos;
    FlagForward=Popped?R.S.Rot.GetForwardVector():R.S.Vel.GetSafeNormal();
    if(FlagForward.IsNearlyZero())FlagForward=R.S.Rot.GetForwardVector();
    auto Side=R.S.Rot.GetRightVector();
    FVector Eye=R.S.Pos+R.S.Rot.GetUpVector()*1.5;
    auto Room=[&](double Sign){
        auto Goal=Eye+Side*(Length*Sign*1.65)+FlagForward*(Length*1.88);
        return FVector::DistSquared(Eye,Island.ClipCamera(Eye,Goal));
    };
    FlagSide=Room(1.)>=Room(-1.)?1.f:-1.f;
    Screen=EScreen::FinishCamera;
    Toast=0;Shake=0;Buffer=0;
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_FINISH place=%d time=%.4f velocity=%.2f at=%s rate=%.3f"),
        R.Place,R.Time,R.S.Speed,*FlagPosition.ToCompactString(),FlagRate);
    return true;
}
void FSession::FinishTick(float Dt) {
    auto Press=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    if(!Career.Active()&&(Press(Bound(EKeys::T))||Press(Bound(EKeys::Gamepad_LeftThumbstick)))){Reset(true);return;}
    FlagSeconds+=Dt;
    if(FlagSeconds>=1.85f||Press(EKeys::Enter)||Press(EKeys::SpaceBar)||Press(EKeys::Escape)||
       Press(EKeys::Gamepad_FaceButton_Bottom)||Press(EKeys::Gamepad_FaceButton_Right)||Press(EKeys::LeftMouseButton)) {
        if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_FINISH_RESULTS time=%.4f travelled=%.2f"),Me().Time,FVector::Dist(Me().S.Pos,FlagPosition));
        FlagSeconds=FlagRemainder=Buffer=0;
        Menu(EScreen::Results);
        return;
    }
    FlagRemainder+=Dt*FlagRate;
    constexpr float Step=1.f/120;
    while(FlagRemainder>=Step) {
        FlagRemainder-=Step;SimTime+=Step;
        Rules.Time=SimTime;
        for(auto& R:Racers)if(!R.Out&&(!R.Done||Elapsed-R.LastGate<1.6f))Coast(R,Step);
    }
}
void FSession::FlagCamera() {
    const auto& R=Me();
    const FVector Up=R.S.Rot.GetUpVector(),Side=R.S.Rot.GetRightVector();
    const double Length=FMath::Clamp(FMath::Max(double(R.V.Length),R.V.Width*.85),3.7,30.);
    const FVector Focus=R.S.Pos+Up*FMath::Clamp(R.V.Height*.51,.53,5.);
    const double Progress=FMath::Clamp(double(FlagSeconds/1.85),0.,1.);
    const double T=Progress*Progress*(3.-2.*Progress);
    const double Along=FMath::Lerp(1.45,-1.28,T);
    const double Offset=1.39+.24*FMath::Cos(T*UE_DOUBLE_PI*2.);
    CamPos=Focus+(FlagForward*Along+Side*(FlagSide*Offset)+Up*(.19+.23*T))*Length;
    if(R.Out&&FuseRace())CamPos=Focus+(FlagForward*(-1.17+T*1.1)+Side*(FlagSide*(1.18+.63*T))+Up*(.53+.34*T))*Length;
    CamPos=Island.ClipCamera(Focus,CamPos);
    if(!R.V.Air()&&!R.V.Sea()&&R.S.Surface!=ESurface::Stunt&&!Route.StuntRoad()) {
        auto Floor=Island.Probe(CamPos+FVector(0,0,1.3),FVector::DownVector,3);
        if(Floor.Hit)CamPos.Z=FMath::Max(CamPos.Z,Floor.Point.Z+.32);
    }
    FVector Sight=Focus+FlagForward*(Length*.035);
    CamRot=FRotationMatrix::MakeFromXZ(Sight-CamPos,Up).ToQuat();
    CamFov=FMath::Clamp(float(FMath::RadiansToDegrees(2*FMath::Atan2(Length,1.04*FVector::Distance(Focus,CamPos)))),38.f,76.f);
    if(Dome)Dome->SetWorldLocation(CamPos*100.);
    Cut=true;
}
void FSession::FinishHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    const float Y=D.Ht-172.f;
    const bool Win=Route.Mode==EMode::Metro?Me().Time<ArrivalTime():Me().Place==1&&Racers.Num()>1;
    const auto Colour=Me().Out?Hot:Win?Lemon:Mint;
    const FString RankText=Me().Out?FString(TEXT("OUT")):Route.Mode==EMode::Metro?(Win?FString(TEXT("WIN")):FString(TEXT("LATE"))):Racers.Num()>1?TEXT("P")+Num(Me().Place):TEXT("FINISH");
    const float Width=Racers.Num()>1?130.f:212.f;
    const float At=45.f+Width;
    D.Box(45,Y,Width,119,Colour);D.Box(At,Y,435,119,Panel);
    D.Text(RankText,45+Width*.5,Y+21,75,Ink,.5,Width-23);
    D.Text(Me().Out?TEXT("FUSE OUT"):Route.Title,At+19,Y+12,28,White,0,391);
    D.Text(HotLap()?(Me().BestLap>0?Time(Me().BestLap):FString(TEXT("NO TIME"))):Time(Me().Time),At+19,Y+53,46,Colour,0,228);
    D.Text(NewBest?TEXT("PERSONAL BEST"):HotLap()?FString(TEXT("BEST LAP")):Me().V.Name,At+416,Y+68,17,White,1,155);
    D.Text(TEXT("ENTER   /   A     Results"),D.W-48,Y+75,20,White,1);
    D.Bar(45,Y+119,435+Width,4,FlagSeconds/1.85f,Colour);
}
}
