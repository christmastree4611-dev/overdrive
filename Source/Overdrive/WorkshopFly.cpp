#include "DashShared.h"

namespace OD {
void FSession::SectionRun() {
    if(Online||Draft.OnMap||Study.Tiles.Num()<2||Study.Gates.Num()<2||!Draft.Parts.IsValidIndex(Edit))return;
    const int Low=SelectAnchor<0?Edit:FMath::Min(Edit,SelectAnchor);
    const int High=SelectAnchor<0?Edit:FMath::Max(Edit,SelectAnchor);
    int Start=INDEX_NONE,End=INDEX_NONE;
    for(int I=0;I<Study.Tiles.Num();++I) {
        const int Source=Study.Tiles[I].Piece;
        if(Source<Low||Source>High)continue;
        if(Start<0)Start=I;
        End=I;
    }
    if(Start<0||End<0){Notify(TEXT("Selected section is outside the course"));return;}
    // Find an approach and runoff by measured path distance, including
    // curves. Use gate tile indices to disambiguate stacked roads.
    double Approach=0,Runoff=0;
    while(Start>0&&Approach<110.) {
        Approach+=FVector::Dist(Study.Tiles[Start].P,Study.Tiles[Start-1].P);
        --Start;
    }
    while(End+1<Study.Tiles.Num()&&Runoff<58.) {
        Runoff+=FVector::Dist(Study.Tiles[End].P,Study.Tiles[End+1].P);
        ++End;
    }
    const auto& Line=Study.Gates;
    int First=0,Last=Line.Num()-1;
    for(int I=0;I<Line.Num()-1;++I) {
        const int T=Line[I].Tile;
        if(T<0||T>Start||!Study.Tiles.IsValidIndex(T))continue;
        const auto& A=Study.Tiles[T];
        if(!A.Gap&&!A.Moving&&A.JumpRange<=0&&A.Q.GetUpVector().Z>.75)First=I;
    }
    for(int I=First+1;I<Line.Num();++I)if(Line[I].Tile>=End){Last=I;break;}
    FCourse Short;
    Short.Title=Low==High?FString::Printf(TEXT("Test section %d"),Low+1):FString::Printf(TEXT("Test sections %d to %d"),Low+1,High+1);
    Short.Tag=TEXT("practice");Short.Vehicle=Draft.Vehicle;
    for(int I=0;I<=First;++I)if(!Line[I].Change.IsEmpty()&&Line[I].Change!=TEXT("?"))Short.Vehicle=Line[I].Change;
    Short.Mode=EMode::Trial;Short.Group=EEvent::Custom;
    // Keep the rest of the geometry live so an earlier crossover, an
    // obstacle on another section or the landing catch tray still collides.
    Short.Tiles=Study.Tiles;
    Short.Gates.Append(Line.GetData()+First,Last-First+1);
    Short.Gates[0].Change.Reset();Short.Gates[0].Fast=First>0;
    Short.Finish();
    Selected=Id(Short.Vehicle);
    if(Bench)UE_LOG(LogTemp,Display,TEXT("OD_PRACTICE parts=%d-%d tiles=%d-%d gates=%d-%d vehicle=%s length=%.1f full=%.1f"),
        Low,High,Start,End,First,Last,*Short.Vehicle,Short.Length,Study.Length);
    LoadRoute(MoveTemp(Short),true);
    Notify(TEXT("TEST    /    F5 to edit    T to try again"),2.5f);
}
void FSession::FocusRoad() {
    FBox Bounds(ForceInit);
    for(const auto& T:Study.Tiles)Bounds+=T.P;
    if(!Bounds.IsValid)return;
    PreviewPivot=Bounds.GetCenter();
    PreviewRadius=FMath::Clamp(Bounds.GetExtent().Size()*1.4,38.,11000.);
    PreviewZoom=.85f;PreviewHeight=1.04f;
}
void FSession::EnterSurvey() {
    if(Study.Tiles.IsEmpty())return;
    Survey=true;
    // Open just behind the chosen socket, looking down the driving line.
    for(const auto& T:Study.Tiles)if(T.Piece==Edit) {
        const FVector Ahead=T.Q.GetForwardVector();
        SurveyEye=T.P-Ahead*22.+T.Q.GetUpVector()*16.;
        SurveyAngles=(T.P+Ahead*25.-SurveyEye).Rotation();
        SurveyAngles.Roll=0;
        break;
    }
    Buttons.Reset();
}
bool FSession::SurveyKeys() {
    const auto Tap=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    const auto Down=[&](FKey K){return PC->IsInputKeyDown(K);};
    const auto Axis=[&](FKey K){
        const float A=PC->GetInputAnalogKeyState(K);
        return FMath::Abs(A)<.15f?0.f:FMath::Sign(A)*FMath::Square((FMath::Abs(A)-.15f)/.85f);
    };
    const bool Shift=Down(EKeys::LeftShift)||Down(EKeys::RightShift)||Down(EKeys::Gamepad_LeftShoulder);
    if(Tap(EKeys::F)||Tap(EKeys::Escape)||Tap(EKeys::RightMouseButton)||Tap(EKeys::Gamepad_FaceButton_Right)||Tap(EKeys::Gamepad_Special_Left)) {
        Survey=false;Cursor=2;PreviewZoom=1;Refresh();WorkshopPreview(false);return true;
    }
    if(Tap(EKeys::F5)||Tap(EKeys::Gamepad_FaceButton_Top)){SectionRun();return true;}
    if(Tap(EKeys::Home)||Tap(EKeys::Gamepad_FaceButton_Left)){EnterSurvey();return true;}
    if(Tap(EKeys::LeftBracket)||Tap(EKeys::RightBracket)) {
        if(!Shift)SelectAnchor=-1;
        else if(SelectAnchor<0)SelectAnchor=Edit;
        Edit=FMath::Clamp(Edit+(Tap(EKeys::RightBracket)?1:-1),0,Draft.Parts.Num()-1);
        WorkshopPreview(false);EnterSurvey();return true;
    }
    if(Tap(EKeys::MouseScrollUp))SurveySpeed=FMath::Min(SurveySpeed*1.4f,470.f);
    if(Tap(EKeys::MouseScrollDown))SurveySpeed=FMath::Max(SurveySpeed/1.4f,2.5f);
    float DX=0,DY=0;
    if(Down(EKeys::MiddleMouseButton))PC->GetInputMouseDelta(DX,DY);
    SurveyAngles.Yaw=FMath::UnwindDegrees(SurveyAngles.Yaw+DX*.19+Delta*113.*(Axis(EKeys::Gamepad_RightX)+Down(EKeys::Right)-Down(EKeys::Left)));
    SurveyAngles.Pitch=FMath::Clamp(SurveyAngles.Pitch+DY*.19+Delta*93.*(Axis(EKeys::Gamepad_RightY)+Down(EKeys::Up)-Down(EKeys::Down)),-89.,89.);
    const FQuat View=SurveyAngles.Quaternion();
    const float Along=Down(EKeys::W)-Down(EKeys::S)+Axis(EKeys::Gamepad_LeftY);
    const float Across=Down(EKeys::D)-Down(EKeys::A)+Axis(EKeys::Gamepad_LeftX);
    const float Height=Down(EKeys::E)-Down(EKeys::Q)+Axis(EKeys::Gamepad_RightTriggerAxis)-Axis(EKeys::Gamepad_LeftTriggerAxis);
    const auto Move=View.GetForwardVector()*Along+View.GetRightVector()*Across+FVector::UpVector*Height;
    SurveyEye+=Move.GetClampedToMaxSize(1.)*(SurveySpeed*FMath::Min(.07f,Delta)*(Shift?3.4f:1.f));
    SurveyEye=SurveyEye.GetClampedToMaxSize(23500.);
    SurveyEye.Z=FMath::Clamp(SurveyEye.Z,-120.,9500.);
    const bool Click=Tap(EKeys::LeftMouseButton);
    if(Click||Tap(EKeys::Gamepad_FaceButton_Bottom)||Tap(EKeys::Enter)) {
        FVector Ray=View.GetForwardVector();
        if(Click) {
            int W=0,B=0;float X=0,Y=0;PC->GetViewportSize(W,B);
            if(W>0&&B>0&&PC->GetMousePosition(X,Y)){
                const double F=.5*W/FMath::Tan(FMath::DegreesToRadians(CamFov*.5));
                Ray=CamRot.RotateVector(FVector(F,X-.5*W,.5*B-Y).GetSafeNormal());
            }
        }
        if(WorkshopPick(SurveyEye,Ray,false)) {
            if(!Shift)SelectAnchor=-1;
            else if(SelectAnchor<0)SelectAnchor=Edit;
            Edit=PickSection;WorkshopPreview(false);Tone(810,.07f);
        }
    }
    return true;
}
void FSession::SurveyHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    const float X=D.W*.5f,Y=D.Ht*.5f;
    D.Box(X-8,Y-1,16,2,White);D.Box(X-1,Y-8,2,16,White);
    D.Box(45,44,374,88,Panel);D.Box(45,44,5,88,Mint);
    D.Text(FString::Printf(TEXT("%02d    /    %s"),Edit+1,*Draft.Parts[Edit].Type),64,55,24,White,0,333);
    D.Text(FString::Printf(TEXT("FREE CAMERA     %.0f m/s     %.0f m ALT"),SurveySpeed,SurveyEye.Z),64,94,17,Mint);
    D.Box(X-490,D.Ht-117,980,78,Panel);
    D.Text(OnPad?TEXT("Left stick  Move     Right stick  Look     LT / RT  Height     LB  Fast     X  Focus"):
        TEXT("WASD  Move     Q / E  Height     Middle drag or arrows  Look     Wheel  Speed     Shift  Fast     Home  Focus"),X,D.Ht-105,18,White,.5,940);
    D.Text(OnPad?TEXT("A  Select    LB + A  Extend selection    Y  Test selection    B  Edit"):
        TEXT("Click or Enter  Select     Shift  Extend selection     [ ]  Section     F5  Test selection     F  Edit"),X,D.Ht-74,18,Mint,.5,940);
}
}
