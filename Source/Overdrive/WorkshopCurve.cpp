#include "DashShared.h"
namespace OD {
namespace WorkshopPath {
static void SaveEdit(FSession& Game) {
    Game.Undo.Add(Game.Draft);
    if(Game.Undo.Num()>64)Game.Undo.RemoveAt(0);
    Game.Redo.Reset();
}
static FVector2D Project(const FSession& Game,const FVector& V,float W,float H) {
    const FVector Ray=Game.CamRot.UnrotateVector(Game.PathOrigin.TransformPosition(V)-Game.CamPos);
    if(Ray.X<=0)return FVector2D(-1000.,-1000.);
    const double F=.5*W/FMath::Tan(FMath::DegreesToRadians(Game.CamFov*.5))/Ray.X;
    return FVector2D(.5*W+Ray.Y*F,.5*H-Ray.Z*F);
}
}
bool FSession::PathOriginAt(int Part,FTransform& Start) {
    for(const auto& T:Study.Tiles)if(T.Piece==Part) {
        Start=FTransform(T.Q,T.P);return true;
    }
    return false;
}
void FSession::OpenCurve() {
    if(Draft.Parts[Edit].Type!=TEXT("Bezier")) {
        if(Draft.Parts.Num()>=200){Notify(TEXT("Track is full"));return;}
        WorkshopPath::SaveEdit(*this);
        FPiece Part;
        Part.Type=TEXT("Bezier");Part.Length=Part.Path.Length();Part.Width=Draft.Parts[Edit].Width;
        Draft.Parts.Insert(Part,++Edit);
    }
    WorkshopPage=3;PathPoint=1;PathDrag=false;Cursor=0;SelectAnchor=-1;
    WorkshopPreview();Refresh();
}
void FSession::CloseCircuit() {
    if(Study.Gates.Num()<2||Study.Closed)return;
    FTransform End,First;
    if(!PathOriginAt(-1,End)||!PathOriginAt(0,First)||Draft.Parts.Num()>=200) {
        Notify(TEXT("Finish socket unavailable"));return;
    }
    const FVector Target=End.InverseTransformPosition(First.GetLocation());
    const FVector Forward=End.GetRotation().UnrotateVector(First.GetRotation().GetForwardVector());
    const FVector Up=End.GetRotation().UnrotateVector(First.GetRotation().GetUpVector());
    const double Chord=Target.Size();
    if(Chord>2600.){Notify(TEXT("Bring the finish within 2.6 km of the grid"));return;}
    if(Chord<20.||FMath::Abs(Forward.Z)>.86||(Forward.ToOrientationQuat().GetUpVector()|Up)<.976){
        Notify(TEXT("Leave a level approach and at least 20 m for the join"));return;
    }
    FPiece Join;
    Join.Type=TEXT("Bezier");Join.Width=Draft.Parts[0].Width;
    const double Handle=FMath::Clamp(Chord*.55,45.,830.);
    Join.Path.Point[0]=FVector(Handle,0,0);
    Join.Path.Point[1]=Target-Forward*Handle;
    Join.Path.Point[2]=Target;
    Join.Length=Join.Path.Length();
    auto Dir=Join.Path.Direction(0).GetSafeNormal();
    bool Sharp=!Join.Path.Valid();
    for(int I=1;I<=80&&!Sharp;++I) {
        const FVector Next=Join.Path.Direction(I/80.).GetSafeNormal();
        const double Bend=FMath::Acos(FMath::Clamp((Dir|Next),-1.,1.));
        const double Run=FVector::Dist(Join.Path.At((I-1)/80.),Join.Path.At(I/80.));
        Sharp=Bend*FMath::Max(Join.Width*1.35f,27.f)>Run;
        Dir=Next;
    }
    if(Sharp){Notify(TEXT("Aim the last section toward the grid or add a bend"));return;}
    WorkshopPath::SaveEdit(*this);
    Edit=Draft.Parts.Add(Join);SelectAnchor=-1;WorkshopPage=0;Cursor=33;
    WorkshopPreview();Refresh();
    Notify(Study.Closed?TEXT("CIRCUIT JOINED    /    Choose your laps"):TEXT("Adjust the exit handle to finish the join"));
}
void FSession::CurveRows() {
    const auto& P=Draft.Parts[Edit];
    const auto& Pt=P.Path.Point[PathPoint];
    auto Add=[&](FString K,FString V={}){Rows.Add(K);Values.Add(V);};
    auto Unit=[](double Value){return FString::Printf(TEXT("%.1f m"),Value);};
    Add(TEXT("Handle"),PathPoint==0?TEXT("Entry"):PathPoint==1?TEXT("Approach"):TEXT("Exit"));
    Add(TEXT("Forward"),Unit(Pt.X));
    Add(TEXT("Right"),PathPoint==0?TEXT("Aligned"):Unit(Pt.Y));
    Add(TEXT("Height"),PathPoint==0?TEXT("Aligned"):Unit(Pt.Z));
    Add(TEXT("Bank"),FString::Printf(TEXT("%.0f deg"),P.Bank));
    Add(TEXT("Width"),Unit(P.Width));
    Add(TEXT("Precision"),Snap==2?TEXT("Fine"):TEXT("Grid"));
    Add(TEXT("Level exit"));Add(TEXT("Reverse bend"));Add(TEXT("Append curve"));
    Add(TEXT("Undo"),FString::FromInt(Undo.Num()));Add(TEXT("Redo"),FString::FromInt(Redo.Num()));
    Add(TEXT("Back to section"));
}
void FSession::CurveAction(int C,int D,bool Accept) {
    if(!Draft.Parts.IsValidIndex(Edit)||Draft.Parts[Edit].Type!=TEXT("Bezier")){WorkshopPage=0;Refresh();return;}
    if(C==0){PathPoint=(PathPoint+3+D)%3;Refresh();return;}
    if(C==6){Snap=Snap==2?1:2;Refresh();return;}
    if(C>=7&&!Accept)return;
    if(C==12){WorkshopPage=0;Cursor=32;Refresh();return;}
    if(C==10||C==11) {
        WorkshopPage=0;WorkshopAction(C==10?14:15,1,true);
        if(Draft.Parts[Edit].Type==TEXT("Bezier")){WorkshopPage=3;WorkshopPreview(false);}
        Refresh();return;
    }
    if((C==2||C==3)&&PathPoint==0){Notify(TEXT("The first handle follows the entry socket"));return;}
    if(C==9) {
        if(Draft.Parts.Num()>=200){Notify(TEXT("Track is full"));return;}
        WorkshopPath::SaveEdit(*this);
        auto Part=Draft.Parts[Edit];Part.Objects.Reset();Part.Change.Reset();Part.Shift=FVector::ZeroVector;Part.Yaw=Part.Tilt=0;
        for(auto& Pt:Part.Path.Point)Pt.Y=-Pt.Y;
        Part.Bank=-Part.Bank;Draft.Parts.Insert(Part,++Edit);Cursor=0;
    } else {
        auto Part=Draft.Parts[Edit];
        if(C>=1&&C<=3){
            auto& V=Part.Path.Point[PathPoint][C-1];
            V=FMath::Clamp(V+D*(Snap==2?.5:5.),PathPoint==0?3.:-2600.,2600.);
        }
        if(C==4)Part.Bank=FMath::Clamp(Part.Bank+D*(Snap==2?1.f:5.f),-88.f,88.f);
        if(C==5)Part.Width=FMath::Clamp(Part.Width+D*(Snap==2?.5f:2.f),6.f,48.f);
        if(C==7)Part.Path.Point[1].Z=Part.Path.Point[2].Z;
        if(C==8){for(auto& Pt:Part.Path.Point)Pt.Y=-Pt.Y;Part.Bank=-Part.Bank;}
        if(!Part.Path.Valid()){Notify(TEXT("Separate the handles or shorten the curve"));return;}
        Part.Length=Part.Path.Length();
        WorkshopPath::SaveEdit(*this);Draft.Parts[Edit]=Part;
    }
    WorkshopPreview();Refresh();
}
bool FSession::CurvePointer() {
    const bool Click=PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if(!PathDrag&&!Click)return false;
    if(PathDrag&&(PC->WasInputKeyJustPressed(EKeys::Escape)||PC->WasInputKeyJustPressed(EKeys::RightMouseButton))) {
        PathDrag=false;return true;
    }
    float X=0,Y=0;
    int W=0,H=0;PC->GetViewportSize(W,H);
    if(!PC->GetMousePosition(X,Y)||W<=0||H<=0){PathDrag=false;return true;}
    auto& Part=Draft.Parts[Edit];
    if(!PathDrag) {
        for(auto& B:Buttons)if(X>=B.A.X&&X<=B.B.X&&Y>=B.A.Y&&Y<=B.B.Y)return false;
        double Best=FMath::Max(14.,H*.024);
        int Nearest=-1;
        for(int I=0;I<3;++I){
            const double D=(FVector2D(X,Y)-WorkshopPath::Project(*this,Part.Path.Point[I],W,H)).Size();
            if(D<Best){Nearest=I;Best=D;}
        }
        if(Nearest<0)return false;
        PathPoint=Nearest;PathGhost=Part.Path;PathDrag=true;
        PathHeight=PathPoint!=0&&(PC->IsInputKeyDown(EKeys::LeftShift)||PC->IsInputKeyDown(EKeys::RightShift));
        Cursor=0;Refresh();
    }
    const double F=.5*W/FMath::Tan(FMath::DegreesToRadians(CamFov*.5));
    const auto Ray=PathOrigin.InverseTransformVectorNoScale(CamRot.RotateVector(FVector(F,X-.5*W,.5*H-Y).GetSafeNormal()));
    const FVector O=PathOrigin.InverseTransformPosition(CamPos);
    const FVector Anchor=Part.Path.Point[PathPoint];
    const FVector Normal=PathHeight?(O-Anchor).GetSafeNormal2D():FVector::UpVector;
    const double Div=Normal|Ray;
    if(FMath::Abs(Div)>.008) {
        FVector Value=O+Ray*(((Anchor-O)|Normal)/Div);
        if(Click)PathGrab=Value-Anchor;
        Value-=PathGrab;
        if(PathHeight){Value.X=Anchor.X;Value.Y=Anchor.Y;}
        else Value.Z=Anchor.Z;
        if(PathPoint==0) {Value.Y=0;Value.Z=0;Value.X=FMath::Max(3.,Value.X);}
        if(!Click) {
            const double Grid=Snap==2?.25:5.;
            if(PathHeight)Value.Z=FMath::GridSnap(Value.Z,Grid);
            else {Value.X=FMath::GridSnap(Value.X,Grid);Value.Y=FMath::GridSnap(Value.Y,Grid);}
            PathGhost.Point[PathPoint]=Value.GetClampedToMaxSize(3000.);
        }
    }
    if(!PC->IsInputKeyDown(EKeys::LeftMouseButton)) {
        PathDrag=false;
        if(!PathGhost.Valid()){Notify(TEXT("The curve folds back or exceeds 3 km"));return true;}
        if(!Part.Path.Point[PathPoint].Equals(PathGhost.Point[PathPoint],.05)) {
            WorkshopPath::SaveEdit(*this);Part.Path=PathGhost;Part.Length=Part.Path.Length();
            WorkshopPreview();Refresh();
        }
    }
    return true;
}
void FSession::CurveHUD(AODHUD& H,UCanvas* Canvas) {
    using namespace Dash;
    FPage D(H,Canvas);
    const auto& Shape=PathDrag?PathGhost:Draft.Parts[Edit].Path;
    auto Project=[&](FVector V){return WorkshopPath::Project(*this,V,D.W,D.Ht);};
    auto Edge=[&](FVector A,FVector B,FLinearColor C,float Size) {
        const auto P=Project(A),Q=Project(B);
        if(P.X>0&&Q.X>0&&P.Y>0&&Q.Y>0)D.Line(P.X,P.Y,Q.X,Q.Y,C,Size);
    };
    const auto Color=Shape.Valid()?Lemon:Hot;
    for(int I=0;I<60;++I)Edge(Shape.At(I/60.)+FVector::UpVector,Shape.At((I+1)/60.)+FVector::UpVector,Color,3);
    Edge(FVector::ZeroVector,Shape.Point[0],Mint,2);
    Edge(Shape.Point[1],Shape.Point[2],Mint,2);
    static const TCHAR* Labels[]={TEXT("ENTRY"),TEXT("APPROACH"),TEXT("EXIT")};
    for(int I=0;I<3;++I) {
        const auto V=Project(Shape.Point[I]);
        if(V.X<10||V.X>D.W-10||V.Y<40||V.Y>D.Ht-10)continue;
        const auto Tint=I==PathPoint?Lemon:Mint;
        D.Box(V.X-11,V.Y-11,22,22,Ink);D.Box(V.X-8,V.Y-8,16,16,Tint);
        D.Box(V.X-56,V.Y-40,112,24,Panel);D.Text(Labels[I],V.X,V.Y-38,16,Tint,.5);
    }
    if(PathDrag) {
        const auto V=Shape.Point[PathPoint];
        D.Box(D.W*.5-165,40,330,39,Panel);
        D.Text(FString::Printf(TEXT("X %.1f     Y %.1f     Z %.1f"),V.X,V.Y,V.Z),D.W*.5,48,19,Color,.5);
    }
}
}
