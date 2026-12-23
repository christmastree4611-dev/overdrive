#include "DashShared.h"
namespace OD {
// Ray against the preview deck in metres. Every section can have a different
// roll and height, including sections directly above each other.
bool FSession::WorkshopPick(FVector Origin,FVector Direction,bool Moving) {
    const auto& Tiles=Study.Tiles;
    double Best=DBL_MAX;
    int Found=-1;
    double Along=0,Side=0;
    PickSection=-1;
    for(int I=0;I+1<Tiles.Num();++I) {
        const auto& A=Tiles[I];
        const auto& B=Tiles[I+1];
        if(!Draft.Parts.IsValidIndex(A.Piece)||A.Gap)continue;
        const FVector Span=B.P-A.P;
        const double L=Span.Size();
        if(L<.01)continue;
        const FVector X=Span/L;
        const FVector Z=(X^FQuat::Slerp(A.Q,B.Q,.5).GetRightVector()).GetSafeNormal();
        const FVector Y=Z^X;
        const double DZ=Direction|Z;
        if(FMath::Abs(DZ)<.022)continue;
        const double Dist=((A.P-Origin)|Z)/DZ;
        if(Dist<=0||Dist>=Best)continue;
        const FVector Local=Origin+Direction*Dist-A.P;
        const double U=Local|X,V=Local|Y;
        if(U<-.14||U>L+.14||FMath::Abs(V)>A.Half+(Moving?6.5:.25))continue;
        Best=Dist;Found=I;Along=FMath::Clamp(U/L,0.,1.);Side=V;
    }
    if(Found<0)return false;
    PickSection=Tiles[Found].Piece;
    if(!Moving)return true;
    int Start=Found,End=Found+1;
    while(Start>0&&Tiles[Start-1].Piece==PickSection)--Start;
    while(End<Tiles.Num()&&Tiles[End].Piece==PickSection)++End;
    const int N=End-Start;
    double Fraction=(Found-Start+Along)/N;
    if(Snap!=2) {
        const double Length=FMath::Max(5.f,Draft.Parts[PickSection].Length);
        Fraction=FMath::Clamp(FMath::GridSnap(Fraction*Length,1.)/Length,0.,1.);
        Side=FMath::GridSnap(Side,.5);
    }
    DragData.Along=Fraction;
    DragData.Side=FMath::Clamp(Side,-200.,200.);
    const int At=FMath::Min(FMath::FloorToInt(Fraction*N),N-1);
    auto Local=DragData;Local.Along=Fraction*N-At;
    DragPose=FTrack::ObjectPose(Local,Tiles[Start+At],Tiles[Start+At+1]);
    return true;
}
void FSession::WorkshopDrop() {
    DragObject=false;
    if(!Draft.Parts.IsValidIndex(PickSection))return;
    auto& From=Draft.Parts[Edit].Objects;
    auto& To=Draft.Parts[PickSection].Objects;
    const bool Add=DragCopy||!From.IsValidIndex(ObjectIndex);
    if((Add&&Draft.ObjectCount()>=256)||((Add||PickSection!=Edit)&&To.Num()>=32)) {
        Notify(TEXT("Object limit reached"));return;
    }
    Undo.Add(Draft);if(Undo.Num()>64)Undo.RemoveAt(0);Redo.Reset();
    if(!Add&&PickSection==Edit)From[ObjectIndex]=DragData;
    else {
        if(!Add)From.RemoveAt(ObjectIndex);
        ObjectIndex=To.Add(DragData);
    }
    Edit=PickSection;PickSection=-1;SelectAnchor=-1;Cursor=3;
    WorkshopPreview();Refresh();
}
bool FSession::WorkshopPointer() {
    if(WorkshopPage!=0&&WorkshopPage!=2)return false;
    const bool Click=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if(!DragObject&&!Click)return false;
    if(DragObject&&(PC->WasInputKeyJustPressed(EKeys::Escape)||PC->WasInputKeyJustPressed(EKeys::RightMouseButton))) {
        DragObject=false;PickSection=-1;return true;
    }
    float MouseX=0,MouseY=0;
    if(!PC->GetMousePosition(MouseX,MouseY)) {
        DragObject=false;PickSection=-1;return true;
    }
    if(!DragObject)for(const auto& B:Buttons)if(MouseX>=B.A.X&&MouseY>=B.A.Y&&MouseX<=B.B.X&&MouseY<=B.B.Y)return false;
    int32 W=0,H=0;PC->GetViewportSize(W,H);
    if(W<=0||H<=0)return false;
    const float Scale=FMath::Min(H/900.f,W/1440.f);
    if(!DragObject&&MouseX>W-597*Scale&&(MouseY<297*Scale||MouseY>H-223*Scale))return false;
    const double F=.5*W/FMath::Tan(FMath::DegreesToRadians(CamFov*.5));
    const FVector Ray=CamRot.RotateVector(FVector(F,MouseX-.5*W,.5*H-MouseY).GetSafeNormal());
    if(WorkshopPage==0) {
        if(!WorkshopPick(CamPos,Ray,false))return false;
        const bool Shift=PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift);
        if(!Shift)SelectAnchor=-1;
        else if(SelectAnchor<0)SelectAnchor=Edit;
        Edit=PickSection;Cursor=2;WorkshopPreview(false);Refresh();return true;
    }
    if(!DragObject) {
        const auto& Items=Draft.Parts[Edit].Objects;
        DragCopy=PC->IsInputKeyDown(EKeys::LeftControl)||PC->IsInputKeyDown(EKeys::RightControl);
        DragData=Items.IsValidIndex(ObjectIndex)?Items[ObjectIndex]:ObjectBuffer.IsSet()?*ObjectBuffer:FTrackProp();
    }
    bool Valid=WorkshopPick(CamPos,Ray,true);
    if(!DragObject&&!Valid)return false;
    if(PC->IsInputKeyDown(EKeys::LeftMouseButton))DragObject=true;
    else WorkshopDrop();
    return true;
}
void FSession::PlacementHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    const float Mid=D.W*.5f;
    const auto Tint=PickSection<0?Hot:Lemon;
    D.Box(Mid-194,46,388,51,Panel);
    const FString Text=PickSection<0?TEXT("Drop on a section"):FString::Printf(TEXT("%s    %d    /    %.1f%%    /    %+.1f m"),
        DragCopy?TEXT("COPY TO"):TEXT("PLACE ON"),PickSection+1,DragData.Along*100,DragData.Side);
    D.Text(Text,Mid,59,21,Tint,.5f);
    if(PickSection<0)return;
    const double F=D.W*.5/FMath::Tan(FMath::DegreesToRadians(CamFov*.5));
    auto Project=[&](FVector V) {
        const FVector Local=CamRot.UnrotateVector(DragPose.TransformPosition(V)-CamPos);
        const double Scale=F/FMath::Max(.1,Local.X);
        return FVector2D(Mid+Local.Y*Scale,D.Ht*.5-Local.Z*Scale);
    };
    const bool Pad=DragData.Kind>=EProp::Jet;
    const double X=Pad?4.2:1.35,Y=Pad?2.1:1.35;
    for(int J:{-1,1}) {
        auto A=Project({X*J,Y,.15}),B=Project({X*J,-Y,.15}),C=Project({-X*J,-Y,.15});
        D.Line(A.X,A.Y,B.X,B.Y,Tint,3);D.Line(B.X,B.Y,C.X,C.Y,Tint,3);
    }
    const auto A=Project({0,0,0}),B=Project({0,0,2.25});
    D.Line(A.X,A.Y,B.X,B.Y,Tint,3);D.Box(B.X-5,B.Y-5,10,10,Tint);
}
}
