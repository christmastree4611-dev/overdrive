#include "DashShared.h"
#include "GameFramework/Actor.h"
#include "ProceduralMeshComponent.h"

namespace OD {
namespace {
struct FBuildCard {
    const TCHAR* Model;
    const TCHAR* Name;
    const TCHAR* Idea;
    int Paint,Finish,Livery,Wheel,Kit,Neon;
    enum ESetup {Track,Drift,Drag,Touring,Gravel} Style;
};
// Two lines of five, each with a deliberately different setup and a stock comparison.
constexpr FBuildCard Entries[]={
    {TEXT("ironclad"),TEXT("Sun King"),TEXT("A long final gear for straight-line speed"),3,1,2,2,1,3,FBuildCard::Drag},
    {TEXT("apex"),TEXT("Indigo"),TEXT("A lowered AWD sprinter with front bite"),6,3,3,3,2,4,FBuildCard::Track},
    {TEXT("volt"),TEXT("Mint Julep"),TEXT("Quiet torque and a softer rear axle"),2,2,1,1,4,2,FBuildCard::Touring},
    {TEXT("savant"),TEXT("Silver Arrow"),TEXT("Aero balance for high-speed direction changes"),8,4,4,2,2,1,FBuildCard::Track},
    {TEXT("rift"),TEXT("Dune Runner"),TEXT("Long suspension travel for gravel stages"),1,2,3,1,3,3,FBuildCard::Gravel},
    {TEXT("nova"),TEXT("Tangerine"),TEXT("Rear drive and a tight differential for slides"),1,3,1,3,2,3,FBuildCard::Drift},
    {TEXT("savile"),TEXT("Blue Hour"),TEXT("A grand tourer with a wider power band"),5,3,2,4,1,1,FBuildCard::Touring},
    {TEXT("vacua"),TEXT("Night Shift"),TEXT("An aero package for the suction fan"),7,1,4,4,1,2,FBuildCard::Track},
    {TEXT("dart"),TEXT("Redline"),TEXT("Short gearing and instant rear rotation"),4,2,3,2,3,4,FBuildCard::Drift},
    {TEXT("wavecrest"),TEXT("Emerald Break"),TEXT("Launch hard before extending the foils"),10,3,2,1,2,2,FBuildCard::Drag}
};
static_assert(UE_ARRAY_COUNT(Entries)==FCarMeet::Count);
constexpr FBuildCard HeritageEntries[]={
    {TEXT("laurel"),TEXT("The Red Line"),TEXT("Taller top gear for the Downs straight"),4,1,0,0,0,0,FBuildCard::Touring},
    {TEXT("coronet"),TEXT("Orchard Special"),TEXT("A short final drive for the return climb"),3,1,0,0,0,0,FBuildCard::Track},
    {TEXT("corsage"),TEXT("Good Company"),TEXT("A tight rear diff for steering on power"),10,1,0,0,0,0,FBuildCard::Drift},
    {TEXT("costa"),TEXT("Sunday Best"),TEXT("A lighter roadster on street tyres"),8,3,0,0,0,0,FBuildCard::Touring},
    {TEXT("brio"),TEXT("Clubsport"),TEXT("Firmer springs and more front camber"),2,1,0,0,0,0,FBuildCard::Track},
    {TEXT("juniper"),TEXT("The Comet"),TEXT("Long legs and low drag for speed boards"),7,1,0,0,0,0,FBuildCard::Touring},
    {TEXT("ravenna"),TEXT("Brass Band"),TEXT("The single seater in hillclimb trim"),9,1,0,0,0,0,FBuildCard::Track},
    {TEXT("cleo"),TEXT("Lake Como"),TEXT("Touring trim for long coastal roads"),6,1,0,0,0,0,FBuildCard::Touring},
    {TEXT("juno"),TEXT("Lucky Seven"),TEXT("Track tyres and closer ratios for the Estate"),10,1,0,0,0,0,FBuildCard::Track},
    {TEXT("fanfare"),TEXT("Last Dance"),TEXT("High torque and a locking differential"),1,3,0,0,0,0,FBuildCard::Drift}
};
static_assert(UE_ARRAY_COUNT(HeritageEntries)==FCarMeet::Count);
const FVector PierCentre(160.,-1173.,4.055),LawnCentre(6420.,1140.,32.055);
FTuning ShowBuild(int I,bool Historic) {
    const auto& Card=Historic?HeritageEntries[I]:Entries[I];
    FTuning T;
    T.Paint=Card.Paint;T.Finish=Card.Finish;T.Livery=Card.Livery;T.Kit=Card.Kit;T.Rims=Card.Wheel;
    T.Tint=I%3+1;T.Glow=Card.Neon;T.Lights=I%4+1;T.Motor=2;T.Brakes=3;T.Weight=2;T.Tyres=2;
    if(Historic) {
        // Preserve the original bodywork and lamp colours of the period cars.
        T.Tint=0;T.Lights=0;T.Outfit=11;T.Rims=0;
        static constexpr int Numbers[]={53,28,64,15,18,36,39,11,7,59};
        T.RaceNo=Numbers[I];
        T.Weight=I==3?4:2;
        T.Tyres=Card.Style==FBuildCard::Track?3:1;
        T.Motor=Card.Style==FBuildCard::Drift?4:2;
        T.Gearbox=Card.Style==FBuildCard::Track?-2:2;
        if(Card.Style==FBuildCard::Track){T.Spring=1;T.Fine[0]=-5;T.Fine[1]=-3;T.Fine[11]=1;}
        if(Card.Style==FBuildCard::Drift){T.Diff=4;T.Gearbox=-1;T.Fine[8]=2;}
        if(I==5)T.Aero=0;
        return T;
    }
    switch(Card.Style) {
    case FBuildCard::Track:
        T.Ride=2;T.Addons=3;T.Tyres=4;T.Brakes=4;T.Wing=3;T.Aero=3;T.Exhaust=2;T.Spring=1;T.Turbo=2;
        T.Fine[0]=-7;T.Fine[1]=-5;T.Fine[2]=-1;T.Fine[3]=2;T.Fine[4]=-1;T.Fine[10]=2;T.Fine[11]=3;
        break;
    case FBuildCard::Drift:
        T.Ride=1;T.Drive=1;T.Diff=4;T.Gearbox=-2;T.Turbo=3;T.Tyres=1;T.Wing=2;T.Exhaust=4;
        T.Fine[0]=-10;T.Fine[2]=-3;T.Fine[7]=3;T.Fine[8]=2;
        break;
    case FBuildCard::Drag:
        T.Motor=4;T.Turbo=4;T.Gearbox=3;T.Drive=3;T.Tyres=4;T.Ride=1;T.Wing=1;T.Exhaust=3;
        T.Fine[4]=-2;T.Fine[7]=-2;
        break;
    case FBuildCard::Touring:
        T.Ride=1;T.Exhaust=1;T.Wing=1;T.Addons=1;T.Gearbox=1;T.Turbo=1;T.Fine[7]=-2;T.Fine[9]=1;
        break;
    case FBuildCard::Gravel:
        T.Ride=4;T.Exhaust=4;T.Wing=4;T.Drive=3;T.Addons=2;T.Gearbox=-1;T.Spring=-1;T.Fine[8]=2;T.Fine[9]=3;
        break;
    }
    return T;
}
}
struct FPearlMeet {
    struct FSpot {
        FRacer Car;
        int32 Model=-1,Mode=0,Drawn=-1;
        uint64 Skin=0;
    } Spots[FCarMeet::Count];
    bool Visible=false,Historic=false;
    const FVector& Centre()const {return Historic?LawnCentre:PierCentre;}
    const FBuildCard& Card(int I)const {return Historic?HeritageEntries[I]:Entries[I];}
    static FVector Slot(int I,bool East){return East?FVector(6400.+10.*(I%5),I<5?1124.:1156.,32.055):FCarMeet::Slot(I);}
    static FVector Walk(int I,bool East){return East?Slot(I,true)+FVector(-2.55,I<5?1.7:-1.7,0.):FCarMeet::WalkUp(I);}
    static FVector Exit(bool East){return East?FVector(6464.,1140.,32.12):FCarMeet::Exit();}
    int Close=-1,Stage=0;
    float FocusAt=0;
    FTuning Setup(FSession& G,int I) const {
        const auto& Slot=Spots[I];
        if(Slot.Mode==1)return FTuning();
        if(Slot.Mode==2)return G.Tunes.FindRef(G.Fleet[Slot.Model].Id);
        return ShowBuild(I,Historic);
    }
};
void FSession::CheckMeet() {
    const bool East=FParse::Param(FCommandLine::Get(),TEXT("ODHeritage"));
    Warp(FPearlMeet::Exit(East),FRotator(0,East?0:-90,0).Quaternion());
    if(Test==TEXT("pier"))return;
    auto& Ped=Me().Foot;Ped.Active=true;Ped.Grounded=true;
    Ped.Pos=FPearlMeet::Walk(1,East);Ped.Yaw=Ped.Heading=East?-33:145;Ped.Pitch=-8;
    Me().Input.Handbrake=true;
}
void FSession::LeaveMeet() {
    if(!Meet)return;
    for(auto& P:Meet->Spots){
        P.Car.Art.Clear();
        if(IsValid(P.Car.Actor))P.Car.Actor->Destroy();
    }
    Meet.Reset();
}
void FSession::MeetTick(float Dt) {
    const double West=FVector::DistSquared(PlayerPosition(),PierCentre);
    const double East=FVector::DistSquared(PlayerPosition(),LawnCentre);
    const double Dist=FMath::Min(West,East);
    if(Meet&&Meet->Historic!=(East<West))LeaveMeet();
    if(Race||Online||Dist>550.*550.){if(Meet)LeaveMeet();return;}
    if(Dist>215.*215.&&!Meet)return;
    if(!Meet){
        Meet=MakeShared<FPearlMeet>();Meet->Historic=East<West;
        for(int I=0;I<FCarMeet::Count;++I) {
            auto& P=Meet->Spots[I];P.Model=Id(Meet->Card(I).Model);
            P.Car.S.Pos=Meet->Slot(I,Meet->Historic);
            P.Car.S.Rot=FRotator(0,Meet->Historic?(I<5?90.f:-90.f):FCarMeet::Yaw(I),0).Quaternion();
            P.Car.S.Grounded=true;
        }
    }
    const bool Show=Dist<235.*235.&&(Screen==EScreen::Drive||Screen==EScreen::Pause||Screen==EScreen::Garage);
    const bool Change=Meet->Visible!=Show;Meet->Visible=Show;
    bool Built=false;
    for(int I=0;I<FCarMeet::Count;++I){
        auto& P=Meet->Spots[I];
        auto& R=P.Car;
        if(Change&&R.Actor)R.Actor->SetActorHiddenInGame(!Show);
        if(!Show)continue;
        const auto T=Meet->Setup(*this,I);
        if((P.Mode!=P.Drawn||P.Skin!=T.StyleCode())&&!Built) {
            R.V=T.Apply(Fleet[P.Model]);R.Appearance=T;
            if(!Headless) {
                if(!R.Actor)R.Actor=Anchor();
                if(!R.Actor)continue;
                R.Art.Clear();T.Dress(R);R.Art.Occupied(false);
                R.Actor->SetActorLocationAndRotation(R.S.Pos*100.,R.S.Rot);
                R.Art.Lighting(true,false,false);R.Art.Update(R.S,Dt);
                Built=true;
            }
            P.Skin=T.StyleCode();P.Drawn=P.Mode;
        }
    }
    if(Bench&&(Test==TEXT("meet")||Test==TEXT("loan")||Test==TEXT("storecar"))&&!Meet->Stage&&Total>.35f) {
        Meet->Stage=1;
        UE_LOG(LogTemp,Display,TEXT("OD_PIER space=%d cars=%d power=%.1f"),MeetSlot(),FCarMeet::Count,Meet->Spots[1].Car.V.Power);
    }
}
int32 FSession::MeetSlot() const {
    if(Race||Online||!Meet||!Meet->Visible||!Me().Foot.Active)return -1;
    const auto P=Me().Foot.Pos;
    for(int I=0;I<FCarMeet::Count;++I)
        if(FVector::DistSquared(P,Meet->Walk(I,Meet->Historic))<4.4*4.4||FVector::DistSquared(P,Meet->Spots[I].Car.S.Pos)<3.2*3.2)return I;
    return -1;
}
const FRacer* FSession::MeetModel() const {
    const int I=MeetSlot();
    return I>=0&&Meet->Spots[I].Drawn>=0?&Meet->Spots[I].Car:nullptr;
}
bool FSession::MeetInput(int32 Space) {
    if(!Meet||Space<0||Space>=FCarMeet::Count)return false;
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto& P=Meet->Spots[Space];
    const bool Trial=Bench&&(Test==TEXT("meet")||Test==TEXT("loan")||Test==TEXT("storecar"));
    const bool Auto=Trial&&Meet->Stage==1&&Total>.65f;
    const bool Prev=Press(EKeys::Q)||Press(EKeys::Gamepad_LeftShoulder);
    if(Prev||Press(EKeys::E)||Press(EKeys::Gamepad_RightShoulder)||Auto) {
        if(!Auto)P.Mode=(P.Mode+(Prev?2:1))%3;
        Meet->Close=Space;Meet->FocusAt=Total;Cut=true;
        if(Trial)Meet->Stage=2;
        Tone(680,.08f);return true;
    }
    const bool Take=Trial&&Meet->Stage==2&&Total>1.45f;
    const bool Save=Press(EKeys::F)||Press(EKeys::Gamepad_FaceButton_Left)||(Take&&Test==TEXT("storecar"));
    if(!Save&&!Press(EKeys::Enter)&&!Press(EKeys::Gamepad_FaceButton_Right)&&!(Take&&Test==TEXT("loan")))return false;
    const FTuning T=Meet->Setup(*this,Space);
    const int Saved=Save?StoreStyle(P.Model,T):-1;
    if(Save&&Saved<0){Notify(TEXT("All four setups are in use. Enter for a test drive."));return true;}
    if(Combat)Combat->Clear(*this);
    Selected=P.Model;
    auto& R=Me();
    R.Foot.Clear();R.Art.Clear();R.Appearance=T;R.V=T.Apply(Fleet[Selected]);
    if(!Headless&&R.Actor)T.Dress(R);
    ShowLoan=!Save;R.Input={};
    Warp(Meet->Exit(Meet->Historic),FRotator(0,Meet->Historic?0:FCarMeet::ExitYaw,0).Quaternion());
    Meet->Close=-1;
    if(Trial) {
        Meet->Stage=3;
        UE_LOG(LogTemp,Display,TEXT("OD_PIER drive=%s loan=%d slot=%d match=%d power=%.1f yaw=%.1f"),*R.V.Id,ShowLoan,Saved,
            !Save||Tunes.FindRef(R.V.Id).StyleCode()==T.StyleCode(),R.V.Power,R.S.Rot.Rotator().Yaw);
    }
    Notify(Save?FString::Printf(TEXT("Saved to slot %d    /    %s"),Saved+1,*R.V.Name):TEXT("Test drive    /    ")+R.V.Name);
    Tone(950,.14f);return true;
}
bool FSession::MeetView() {
    if(!Meet||Meet->Close<0)return false;
    const auto& Ped=Me().Foot;const int I=Meet->Close;const float Time=Total-Meet->FocusAt;
    if(Time>6.5f||I!=MeetSlot()||FMath::Abs(Ped.Ahead)+FMath::Abs(Ped.Side)>.1f||Ped.Jump>0){
        Meet->Close=-1;Cut=true;return false;
    }
    const auto& R=Meet->Spots[I].Car;
    const FVector Target=R.S.Pos+FVector(0,0,.43*R.V.Height);
    const double Side=((Ped.Pos-R.S.Pos)|R.S.Rot.GetRightVector())>0?-1.:1.;
    const double Angle=Side*(.64+.27*FMath::Sin(Time*.74));
    CamPos=Target+R.S.Rot.RotateVector(FVector(FMath::Cos(Angle),FMath::Sin(Angle),.17)*FMath::Max(5.8,R.V.Length*1.62));
    CamRot=(Target-CamPos).ToOrientationQuat();
    CamFov=54;
    if(Dome)Dome->SetWorldLocation(CamPos*100.);
    return true;
}
void FSession::MeetContact(FVector& Point,FVector& Velocity,double Radius,double Height) const {
    if(!Meet||!Meet->Visible||FVector::DistSquared2D(Point,Meet->Centre())>65.*65.)return;
    for(const auto& P:Meet->Spots) {
        const auto& R=P.Car;
        const auto Rel=Point-R.S.Pos;
        if(Rel.Z>R.V.Height||Rel.Z<-Height||Rel.SizeSquared2D()>81.)continue;
        const auto Local=R.S.Rot.UnrotateVector(Rel);
        const double X=Radius+R.V.Length*.48-FMath::Abs(Local.X),Y=Radius+R.V.Width*.48-FMath::Abs(Local.Y);
        if(X<=0||Y<=0)continue;
        const auto Normal=X<Y?R.S.Rot.GetForwardVector()*(Local.X>0.?1.:-1.):R.S.Rot.GetRightVector()*(Local.Y>0.?1.:-1.);
        Point+=Normal*FMath::Min(X,Y);Velocity-=Normal*FMath::Min(0.,Velocity|Normal);
    }
}
void FSession::MeetHUD(AODHUD& H,UCanvas* Canvas) {
    if(!Meet||!Meet->Visible||FVector::DistSquared(PlayerPosition(),Meet->Centre())>93.*93.)return;
    using namespace Dash;
    FPage D(H,Canvas);
    const int I=MeetSlot();
    if(I<0){
        if(Me().S.Speed>17.f)return;
        const float Y=Me().Foot.Active?128.f:205.f;
        D.Box(45,Y,370,75,Panel);D.Box(45,Y,5,75,Mint);
        D.Text(Meet->Historic?TEXT("HERITAGE MEETING"):TEXT("PEARL PIER    /    CAR MEET"),63,Y+10,21,Mint);
        D.Text(Me().Foot.Active?TEXT("Walk up to a car to compare setups."):OnPad?TEXT("Hold LS to explore the line-up on foot"):TEXT("Press J to explore the line-up on foot"),63,Y+41,18,White,0,333);
        return;
    }
    const auto& P=Meet->Spots[I];const auto& V=P.Car.V;const auto& Card=Meet->Card(I);
    const float Y=117;
    D.Box(45,Y,431,213,Panel);D.Box(45,Y,5,213,Mint);
    D.Text(FString::Printf(TEXT("%s    /    %02d    /    %s"),Meet->Historic?TEXT("HERITAGE"):TEXT("PEARL PIER"),I+1,P.Mode==0?Card.Name:P.Mode==1?TEXT("Factory"):TEXT("My setup")),64,Y+11,19,Mint,0,388);
    D.Text(V.Name,63,Y+39,31,White,0,390);
    D.Text(FString::Printf(TEXT("%.0f kW    /    %+.0f kW    /    %.0f kg"),V.Power,V.Power-Fleet[P.Model].Power,V.Mass),64,Y+81,19,White);
    D.Text(!P.Mode?Card.Idea:P.Mode==1?TEXT("Factory specification"):TEXT("Your active garage configuration"),64,Y+111,18,Ash,0,390);
    D.Text(OnPad?TEXT("LB / RB    Compare setups"):TEXT("Q / E    Compare setups"),64,Y+149,18,White);
    D.Text(OnPad?TEXT("B    Test drive       X    Save & drive"):TEXT("Enter    Test drive       F    Save & drive"),64,Y+178,18,Lemon);
}
}
