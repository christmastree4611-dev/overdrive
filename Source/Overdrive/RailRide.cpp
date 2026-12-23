#include "DashShared.h"
#include "ProceduralMeshComponent.h"

namespace OD {
namespace Transit {
// Metro 0/1, gondolas 2/3 and Whitepine seats 4 to 15.
FVector Position(float Now,int Line) {
    if(Line>=4)return FChairlift::Position(Now,Line-4);
    return Line>=2?FGondola::Position(Now,Line-2):FTram::Position(Now,Line);
}
FVector PlatformPos(int Index,int Line) {
    if(Line>=4)return FChairlift::Stop(Index);
    return Line>=2?FGondola::Stop(Index):FTram::Station(Index,Line);
}
int AtStop(float Now,int Line) {
    if(Line>=4)return FChairlift::AtStop(Now,Line-4);
    if(Line<2)return FTram::AtStop(Now,Line);
    const double T=FMath::Fmod(double(Now),FGondola::Period*.5);
    return T>=.72&&T<FGondola::Dwell-.72?FGondola::AtStop(Now,Line-2):INDEX_NONE;
}
const TCHAR* Name(int Index,int Line) {
    if(Line>=4)return Index?TEXT("Whitepine Summit"):TEXT("Whitepine Village");
    return Line<2?FTram::Name(Index):Index?TEXT("Lumen Summit"):TEXT("Lower Station");
}
int FindPlatform(const FVector& P,int& Line,float Now) {
    if(P.X< -3980.&&P.Y< -3250.)for(int I=0;I<2;++I) {
        const auto Offset=P-FChairlift::Stop(I);
        if(FMath::Abs(Offset.Z)>1.58||Offset.SizeSquared2D()>8.35*8.35)continue;
        const float Gap=FChairlift::Period/FChairlift::Count;
        const int N=FMath::FloorToInt((Now+Gap-FChairlift::Dwell)/Gap);
        Line=4+(I*(FChairlift::Count/2)+FChairlift::Count-(N%FChairlift::Count))%FChairlift::Count;
        return I;
    }
    if(P.Y>=3122&&P.Y<=3134)for(int I=0;I<2;++I) {
        const FVector Offset=P-FGondola::Stop(I);
        if(FMath::Abs(Offset.Z)>1.6||Offset.SizeSquared2D()>5.45*5.45)continue;
        // Choose the car due at this station. Switch as soon as the doors close.
        const int Phase=FMath::FloorToInt((Now+FGondola::Ride+.72f)/(FGondola::Period*.5f));
        Line=2+(I^(Phase&1));
        return I;
    }
    if(P.Y<189||P.Y>211||FMath::Abs(P.Z-18.55)>1.04)return INDEX_NONE;
    Line=P.Y<200?0:1;
    for(int I=0;I<FTram::Count;++I) {
        const auto D=P-FTram::Station(I,Line);
        if(FMath::Abs(D.X)<48.&&FMath::Abs(D.Y)<3.13)return I;
    }
    return INDEX_NONE;
}
void Arrival(float Now,int Line,int Platform,int& Destination,float& When) {
    int Prev=AtStop(Now,Line);
    for(int S=1;S<=240;++S) {
        const int Next=AtStop(Now+S,Line);
        if(Next>=0&&Next!=Prev&&(Platform<0||Next==Platform)){Destination=Next;When=Now+S;return;}
        Prev=Next;
    }
    Destination=INDEX_NONE;
}
}
bool FSession::TramInput(float Dt) {
    auto& Ped=Me().Foot;
    if(!Ped.Active||Online||Race){TramLine=-1;return false;}
    const bool Trial=Bench&&(Test==TEXT("tram")||Test==TEXT("cable")||Test==TEXT("chair"));
    auto Press=[&](FKey Key){return PC->WasInputKeyJustPressed(Key);};
    bool Use=Press(EKeys::Enter)||Press(EKeys::Gamepad_FaceButton_Right);
    if(TramLine>=0) {
        if(Press(Bound(EKeys::R))||Press(Bound(EKeys::Gamepad_FaceButton_Top))) {
            TramLine=-1;
            Ped.Clear();
            Me().Art.Occupied(true);Cut=true;Me().Input={};
            Notify(TEXT("Returned to vehicle"));
            return true;
        }
        float X,Y;PC->GetInputMouseDelta(X,Y);
        if(Press(Bound(EKeys::C))||Press(EKeys::Gamepad_Special_Left))TramInside=!TramInside;
        ViewYaw=FMath::UnwindDegrees(ViewYaw+X*.155f+PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX)*Dt*130);
        ViewPitch=FMath::Clamp(ViewPitch+(LegacyLook?1.f:-1.f)*(-Y*.14f+PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY)*Dt*85),-40.f,55.f);
        if(Use||(Trial&&SimTime>10.5f&&!TramRequest))TramRequest=!TramRequest;
        const int Here=Transit::AtStop(SimTime,TramLine);
        if(Here>=0&&TramRequest) {
            const int Line=TramLine;
            Ped.Pos=Transit::PlatformPos(Here,Line);
            Ped.Seated=false;
            Ped.Heading=Ped.Yaw=Line>=4?0:((Line>=2?Here:Line)?90:-90);
            Ped.Grounded=true;Ped.Vel=FVector::ZeroVector;
            TramLine=-1;TramRequest=false;
            Tone(620,.19f);Cut=true;ViewYaw=ViewPitch=0;
            Notify(Transit::Name(Here,Line));
            if(Trial)UE_LOG(LogTemp,Display,TEXT("OD_TRAM exit=%d line=%d t=%.3f pos=%s"),Here,Line,SimTime,*Ped.Pos.ToCompactString());
        }
        return true;
    }
    int Line=0;
    const int Here=Transit::FindPlatform(Ped.Pos,Line,SimTime);
    if(Here<0)return false;
    if(Trial&&SimTime>2.3f&&SimTime<3.2f)Use=true;
    if(!Use)return false;
    if(Transit::AtStop(SimTime,Line)!=Here) {Notify(Line>=4?TEXT("Wait for the next chair"):TEXT("Wait for the doors to open"));return true;}
    if(FMath::Abs(Ped.Pos.X-Transit::PlatformPos(Here,Line).X)>24.) {Notify(TEXT("Walk to the centre of the platform"));return true;}
    if(Combat)Combat->Clear(*this);
    Ped.Pos=Transit::Position(SimTime,Line);
    Ped.Vel=FVector::ZeroVector;Ped.Sprint=false;Ped.Grounded=true;Ped.Stride=Ped.Crouch=Ped.Jump=0;
    Ped.Ahead=Ped.Side=0;Ped.Fast=Ped.Duck=false;
    TramLine=Line;TramRequest=false;TramInside=Line>=2;Ped.Seated=Line>=4;
    ViewYaw=ViewPitch=0;Cut=true;
    Me().Input={};Me().Input.Handbrake=true;
    Tone(980,.15f);
    if(Trial)UE_LOG(LogTemp,Display,TEXT("OD_TRAM board=%d line=%d t=%.3f pos=%s"),Here,Line,SimTime,*Ped.Pos.ToCompactString());
    return true;
}
void FSession::TramStep(FFoot& P,float Dt) {
    if(TramLine>=0) {
        P.Pos=Transit::Position(SimTime,TramLine);
        if(TramLine>=4)P.Heading=P.Yaw=FChairlift::Forward(SimTime,TramLine-4).Rotation().Yaw;
        P.Stamina=FMath::Min(1.f,P.Stamina+Dt*.08f);
        P.Landing=0;
        return;
    }
    // Stay behind the safety edge. Boarding transitions to a seat through a
    // timed door, so a stepping foot never drops into a moving guideway.
    int Line=0;
    const int Here=Transit::FindPlatform(P.Pos,Line,SimTime);
    if(Line<2&&Here>=0&&P.Grounded) {
        const double Edge=FTram::Station(Here,Line).Y+(Line?-2.19:2.19);
        if(Line?P.Pos.Y<Edge:P.Pos.Y>Edge){P.Pos.Y=Edge;P.Vel.Y=0;}
    }
}
void FSession::TramCamera() {
    const FVector Floor=Transit::Position(SimTime,TramLine);
    const double Sign=(TramLine&1)?1.:-1.;
    if(TramInside&&TramLine>=2) {
        const FTransform Pose=TramLine>=4?FChairlift::View(SimTime,TramLine-4):FGondola::View(SimTime,TramLine-2);
        CamPos=Pose.GetLocation();
        CamRot=Pose.GetRotation()*FRotator(ViewPitch,ViewYaw,0).Quaternion();CamFov=Opt.FOV;
    } else if(TramInside) {
        CamPos=Floor+FVector(.85,0,1.61);
        CamRot=FRotator(ViewPitch,ViewYaw+Sign*61.,0).Quaternion();CamFov=Opt.FOV;
    } else {
        const FVector Focus=Floor+FVector(0,0,1.3);
        double Yaw=Sign*1.01+FMath::DegreesToRadians(double(ViewYaw));
        const double Lift=FMath::Clamp(9.+ViewPitch*.25,5.5,25.);
        const double Radius=TramLine>=4?9.:TramLine>=2?16.:26.;
        CamPos=Focus+FVector(FMath::Cos(Yaw)*Radius,FMath::Sin(Yaw)*Radius,Lift);
        CamPos=Island.ClipCamera(Focus+FVector::UpVector*4.2,CamPos);
        CamRot=(Focus-CamPos).ToOrientationQuat();CamFov=74;
    }
    if(Dome)Dome->SetWorldLocation(CamPos*100.);
    Cut=true;
}
void FSession::TramHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    int Line=TramLine;
    const bool Riding=Line>=0;
    const int At=Riding?Transit::AtStop(SimTime,Line):Transit::FindPlatform(PlayerPosition(),Line,SimTime);
    if(!Riding&&At<0)return;
    const bool Open=At>=0&&Transit::AtStop(SimTime,Line)==At;
    if(TramInfo<SimTime||TramPlatform!=(Riding?-1:At)||Line!=TramRoute) {
        TramRoute=Line;TramPlatform=Riding?-1:At;
        Transit::Arrival(SimTime,Line,TramPlatform,TramDestination,TramTime);
        TramInfo=SimTime+.75f;
    }
    FPage D(H,Canvas);
    const auto Tint=Line?Hot:Mint;
    const float X=45,Y=48;
    D.Box(X,Y,399,137,Panel);D.Box(X,Y,5,137,Tint);
    D.Text(Line>=4?TEXT("WHITEPINE   /   CHAIRLIFT"):Line>=2?TEXT("LUMEN   /   GONDOLA"):Line?TEXT("AURORA METRO   /   CORAL"):TEXT("AURORA METRO   /   JADE"),X+18,Y+11,18,Tint);
    const FString Where=At>=0?Transit::Name(At,Line):TEXT("NEXT    ")+FString(Transit::Name(TramDestination,Line));
    D.Text(Where,X+18,Y+40,28,White,0,310);
    D.Text(Open?TEXT("OPEN"):FString::Printf(TEXT("%d s"),FMath::Max(0,FMath::CeilToInt(TramTime-SimTime))),X+382,Y+45,20,Lemon,1);
    const FString Prompt=!Riding?TEXT("Board"):Open?(Line>=4?TEXT("Leave chair"):Line>=2?TEXT("Leave gondola"):TEXT("Leave train")):TramRequest?TEXT("Cancel stop request"):TEXT("Leave at next stop");
    D.Text(TEXT("ENTER   or   Pad B     ")+Prompt,X+18,Y+80,18,White,0,359);
    D.Text(Riding?TEXT("C    Change view      R    Return to vehicle"):Line>=4?TEXT("Board as the chair rounds the platform"):TEXT("Board at the centre when the doors open"),X+18,Y+108,16,Ash);
}
}
