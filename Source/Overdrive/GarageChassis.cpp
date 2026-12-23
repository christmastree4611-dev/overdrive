#include "DashShared.h"
namespace OD {
namespace {
const TCHAR* const Items[]={
    TEXT("Front camber"),TEXT("Rear camber"),TEXT("Front toe"),TEXT("Rear toe"),
    TEXT("AWD front share"),TEXT("Front brake bias"),TEXT("Front springs"),TEXT("Rear springs"),
    TEXT("Front dampers"),TEXT("Rear dampers"),TEXT("Front downforce"),TEXT("Rear downforce")
};
const TCHAR* const Hints[][2]={
    {TEXT("Negative camber tilts the wheel tops in."),TEXT("Too much can cost straight-line grip.")},
    {TEXT("Negative camber supports the outer tyre"),TEXT("while the body leans through a corner.")},
    {TEXT("Toe-out sharpens initial steering."),TEXT("Positive toe-in favours a steady line.")},
    {TEXT("Rear toe-in helps settle the tail."),TEXT("Toe-out lets it rotate more easily.")},
    {TEXT("Send more drive to the front wheels"),TEXT("for a stronger pull out of slow corners.")},
    {TEXT("Move braking forward for stability."),TEXT("Move it back for more rotation.")},
    {TEXT("Stiff springs reduce front travel."),TEXT("Softer springs follow uneven ground.")},
    {TEXT("A firmer rear axle turns more eagerly."),TEXT("Soften it for a bumpy exit.")},
    {TEXT("Front damping slows dive and rebound."),TEXT("Use less over closely spaced bumps.")},
    {TEXT("Rear damping controls the second bounce."),TEXT("Too much can unsettle a rough landing.")},
    {TEXT("Front aero adds bite in fast corners."),TEXT("More downforce also adds drag.")},
    {TEXT("Rear aero plants the tail at speed."),TEXT("Use less on long straights.")}
};
FString Display(int I,int N) {
    const float V=FTuning::Setting(I,N);
    if(I<4)return FString::Printf(TEXT("%+.2f deg"),V);
    if(!N&&I<6)return I==4?FString(TEXT("Adaptive")):FString(TEXT("Factory"));
    return FString::Printf(TEXT("%.1f %%"),V*100.f);
}
}
bool FTuning::Chassis(const FSpec& V) {
    return (V.Kind==EKind::Car||V.Kind==EKind::Amphibian)&&RideOffset(V,3)>0;
}
FIntPoint FTuning::Limits(int32 Field) {
    if(Field==0||Field==35)return {0,11};
    if(Field==34)return {0,4};
    if(Field==36)return {0,99};
    if(Field==8)return {0,3};
    if(Field==7||Field==9||Field==12)return {-4,4};
    if(Field<22)return {0,4};
    const int I=Field-22;
    if(I<2)return {-16,4};
    if(I<4)return {-8,8};
    if(I==4)return {-7,8};
    if(I==5)return {-8,9};
    return I<10?FIntPoint(-6,6):FIntPoint(-8,8);
}
float FTuning::Setting(int32 I,int32 Value) {
    if(I<2)return Value*.25f;
    if(I<4)return Value*.05f;
    if(I<=5) {
        if(!Value)return 0.f;
        const int Step=Value>0?Value-1:Value;
        return I==4?.5f+Step*.05f:.6f+Step*.025f;
    }
    return 1.f+Value*.05f;
}
FTuning FTuning::Cosmetic()const {
    FTuning T=FromStyle(StyleCode());
    // Brake kits, tyres and ride height change the contact model.
    T.Brakes=T.Tyres=T.Ride=0;
    return T;
}
FPilotLook FTuning::Clothing()const {
    static const FPilotLook Uniform[]={
        {},{FColor(223,50,15),FColor(245,167,41)},{FColor(11,208,168),FColor(30,95,129)},
        {FColor(255,195,20),FColor(38,51,62)},{FColor(219,38,98),FColor(136,184,243)},
        {FColor(24,88,224),FColor(222,125,50)},{FColor(112,52,203),FColor(70,214,199)},
        {FColor(20,27,35),FColor(108,123,145)},{FColor(223,237,239),FColor(47,112,192)},
        {FColor(69,80,96),FColor(242,57,22)},{FColor(167,237,41),FColor(42,55,66)},
        {FColor(117,34,28),FColor(174,127,73)}
    };
    return Uniform[FMath::Clamp(Outfit,0,11)];
}
void FTuning::Dress(FRacer& R) const {
    R.Art.Pilot=Clothing();
    R.Art.Build(R.Actor,R.V,R.V.Paint,Kit,Livery,Rims,Finish,Tint,Lights,Glow,Addons,Tyres,Brakes,Ride,Exhaust,Wing,Bumper,RaceNo);
}
// Each low nibble matches the original replay appearance bytes. Previous
// recordings have zero in the new high nibbles and use factory parts.
uint64 FTuning::StyleCode() const {
    const int V[16]={Kit,Tyres,Livery,Brakes,Rims,Ride,Finish,Exhaust,Tint,Wing,Lights,Paint,Glow,Bumper,Addons,Outfit};
    uint64 Packed=0;
    for(int I=0;I<16;++I)Packed|=uint64(V[I]&15)<<(4*I);
    // Values 0..4 never use bit 3. Seven spare bits store the optional
    // race number without changing existing replay sizes or colours.
    for(int I=0;I<7;++I)if(RaceNo&(1<<I))Packed|=uint64(8)<<(I*4);
    return Packed;
}
FTuning FTuning::FromStyle(uint64 Code) {
    FTuning T;
    int* V[]={&T.Kit,&T.Tyres,&T.Livery,&T.Brakes,&T.Rims,&T.Ride,&T.Finish,&T.Exhaust,&T.Tint,&T.Wing,&T.Lights,&T.Paint,&T.Glow,&T.Bumper,&T.Addons,&T.Outfit};
    int Numeral=0;
    for(int I=0;I<7;++I)if(Code&(uint64(8)<<(I*4)))Numeral+=1<<I;
    T.RaceNo=FMath::Min(99,Numeral);
    Code&=~uint64(0x8888888);
    for(int I=0;I<16;++I)if(V[I])*V[I]=FMath::Min((I==11||I==15)?11:4,int(Code>>(4*I))&15);
    return T;
}
void FSession::ChassisRows() {
    auto& T=Tunes.FindOrAdd(Fleet[Selected].Id);
    const bool All=T.Apply(Fleet[Selected]).Drive==EDrive::All;
    Rows.Add(TEXT("Back to garage"));Values.Add(FString::Printf(TEXT("Slot %d"),1+TuneIndex.FindRef(Fleet[Selected].Id)));
    for(int I=0;I<12;++I) {
        Rows.Add(Items[I]);
        Values.Add(I==3&&Fleet[Selected].Id==TEXT("recurve")?FString(TEXT("Single wheel")):I==4&&!All?FString(TEXT("Requires AWD")):Display(I,T.Fine[I]));
    }
    Rows.Add(TEXT("Reset chassis"));Values.Add(TEXT("This slot"));
}
void FSession::CloseChassis(){FineTune=false;Cursor=2;Hover=-1;Refresh();}
void FSession::ChassisAction(int32 I,int32 By,bool Confirm) {
    if(!I){if(Confirm)CloseChassis();return;}
    auto& T=Tunes.FindOrAdd(Fleet[Selected].Id);
    const int Field=I-1;
    if(Field==3&&Me().V.Id==TEXT("recurve")){Notify(TEXT("Rear toe requires two wheels"));return;}
    if(Field==4&&Me().V.Drive!=EDrive::All){Notify(TEXT("Choose AWD under Drivetrain"));return;}
    if(Field>=12) {
        if(!Confirm)return;
        for(int& N:T.Fine)N=0;
    } else {
        const auto Limit=FTuning::Limits(Field+22);
        auto& Value=T.Fine[Field];
        Value=Confirm?0:FMath::Clamp(Value+By,Limit.X,Limit.Y);
    }
    Vehicle(Me(),Selected,true);Refresh();
}
void FSession::ChassisHUD(AODHUD& H,UCanvas* Canvas,float Top,float X) {
    using namespace Dash;
    const FSpec& V=Me().V;
    if(SuitPreview.Active&&Values.IsValidIndex(Cursor)) {
        FPage PanelPage(H,Canvas);
        const auto Outfit=Me().Art.DriverLook();
        PanelPage.Box(X,Top,419,121,Panel);PanelPage.Box(X,Top,419,4,Lemon);
        PanelPage.Text(Values[Cursor].ToUpper(),X+18,Top+15,25,White,0,358);
        PanelPage.Box(X+19,Top+56,24,20,FLinearColor::FromSRGBColor(Outfit.Suit));
        PanelPage.Text(TEXT("Suit"),X+57,Top+55,18,Ash);
        PanelPage.Box(X+156,Top+56,24,20,FLinearColor::FromSRGBColor(Outfit.Visor));
        PanelPage.Text(TEXT("Visor"),X+194,Top+55,18,Ash);
        PanelPage.Text(OnPad?TEXT("Right stick   Orbit"):TEXT("Q / E   Orbit"),X+19,Top+88,16,Mint);
        return;
    }
    if(!FTuning::Chassis(V))return;
    const FTuning& T=Me().Appearance;
    const int Field=Cursor-1;
    const bool Detail=FineTune&&Field>=0&&Field<12;
    FPage D(H,Canvas);
    D.Box(X,Top,419,Detail?191:116,Panel);D.Box(X,Top,419,4,Lemon);
    D.Text(Detail?FString(Items[Field]).ToUpper():TEXT("CHASSIS"),X+20,Top+15,23,Lemon,0,225);
    const auto Drive=V.Drive==EDrive::All?TEXT("AWD"):V.Drive==EDrive::Rear?TEXT("RWD"):TEXT("FWD");
    D.Text(Detail?Values[Cursor]:FString(Drive),X+398,Top+16,21,White,1,154);
    if(Detail){
        const auto Limit=FTuning::Limits(Field+22);
        const float Span=Limit.Y-Limit.X;
        D.Box(X+20,Top+59,378,4,Dim(White,.25f));
        D.Box(X+18-378*Limit.X/Span,Top+54,3,14,White);
        D.Box(X+16+378*(T.Fine[Field]-Limit.X)/Span,Top+51,8,20,Lemon);
        D.Text(Hints[Field][0],X+20,Top+85,20,White,0,380);
        D.Text(Hints[Field][1],X+20,Top+113,19,Ash,0,380);
        D.Text(OnPad?TEXT("D-pad  Adjust      A  Reset value      B  Back"):TEXT("A / D  Adjust      Enter  Reset value      Esc  Back"),X+20,Top+152,17,Mint,0,382);
    } else {
        D.Text(FString::Printf(TEXT("%+.0f mm ride     /     %.2f grip     /     %.2f aero"),1000.f*RideOffset(V,T.Ride),V.Grip,V.Aero),X+20,Top+49,19,White,0,380);
        D.Text(FString::Printf(TEXT("%.0f Nm    /    %.1f kW per tonne     /    %d gears"),V.Torque,1000.f*V.Power/V.Mass,V.Gears),X+20,Top+80,18,Ash,0,380);
    }
}
}
