#include "IslandEditor.h"
#include "Session.h"
#include "Navigation.h"
#include "GameFramework/PlayerController.h"
#include "ProceduralMeshComponent.h"
#include "InputCoreTypes.h"

namespace OD {
void FIslandEditor::Camera(FSession& G) {
    const auto Q=FRotator(-Elevation,Azimuth,0).Quaternion();
    G.CamFov=65;G.CamRot=Q;
    G.CamPos=Pivot-Q.GetForwardVector()*Range-Q.GetRightVector()*(Range*.158);
    if(G.Dome)G.Dome->SetWorldLocation(G.CamPos*100.);
    G.Cut=true;
}
bool FIslandEditor::Available(const FSession& G,FVector2D P)const {
    int W=0,H=0;G.PC->GetViewportSize(W,H);
    if(W<1||H<1)return false;
    const double Scale=FMath::Min(W/1440.,H/900.);
    return P.X>366*Scale&&P.X<W&&P.Y>0&&P.Y<H-108*Scale&&!(P.X>W-335*Scale&&P.Y<165*Scale);
}
bool FIslandEditor::Pick(FSession& G,const FVector& Ray,FVector& Out) {
    if(Placement==EPlacement::Height||Placement==EPlacement::Sea||Placement==EPlacement::Submerged) {
        if(FMath::Abs(Ray.Z)<1.e-5)return false;
        const double Height=Placement==EPlacement::Sea?0.:PlaneZ;
        const double Depth=(Height-G.CamPos.Z)/Ray.Z;
        if(Depth<0||Depth>35000)return false;
        Out=G.CamPos+Ray*Depth;
        Material=Placement==EPlacement::Sea?TEXT("SEA LEVEL"):Placement==EPlacement::Submerged?TEXT("DEPTH"):TEXT("ALTITUDE");
        if(Placement!=EPlacement::Height&&G.Island.Terrain(Out.X,Out.Y)>Height-.08)return false;
    } else {
        FGround Hit=G.Island.PickSurface(G.CamPos,Ray,35000.f,true);
        if(!Hit.Hit)return false;
        Out=Hit.Point;
        Material=Hit.Surface==ESurface::Water?TEXT("WATER"):TEXT("SURFACE");
        if(Placement==EPlacement::Grid) {
            Out.X=FMath::GridSnap(Out.X,5.);Out.Y=FMath::GridSnap(Out.Y,5.);
            auto Ground=G.Island.PickSurface(Out+FVector(0,0,4.),FVector::DownVector,28.f,true);
            if(Ground.Hit)Out=Ground.Point;
            Material=TEXT("GRID");
        }
        if(Placement==EPlacement::Road) {
            // Snap in 3D, preserving height on stacked overpasses.
            const int Nearest=G.Nav->Closest(Out);
            if(Nearest>=0) {
                const auto& Node=G.Nav->Nodes[Nearest];
                double Cost=FMath::Square(FMath::Clamp(Range*.052,14.,52.));
                FVector Choice=Out;
                for(int Other:Node.Adjacent) {
                    FVector Candidate=FMath::ClosestPointOnSegment(Out,Node.P,G.Nav->Nodes[Other].P);
                    const auto Gap=Candidate-Out;
                    const double D=Gap.SizeSquared()+Gap.Z*Gap.Z*7.;
                    if(FMath::Abs(Gap.Z)<6.&&D<Cost){Choice=Candidate;Cost=D;Material=TEXT("ROAD");}
                }
                Out=Choice;
            }
        }
        if(Material!=TEXT("ROAD")&&Material!=TEXT("WATER"))Out.Z+=.05;
    }
    return !Out.ContainsNaN()&&Out.SizeSquared()<23000.*23000.&&Out.Z>=-65.;
}
bool FIslandEditor::Mouse(FSession& G) {
    auto* PC=G.PC;
    float X=0,Y=0;
    int W=0,H=0;PC->GetViewportSize(W,H);
    auto Tap=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
    const bool Shift=Held(EKeys::LeftShift)||Held(EKeys::RightShift);
    const bool Ctrl=Held(EKeys::LeftControl)||Held(EKeys::RightControl);
    if(W<=0||H<=0)return false;
    const float Scale=FMath::Min(W/1440.f,H/900.f);
    const bool MouseAvailable=PC->GetMousePosition(X,Y);
    if(!MouseAvailable||G.OnPad){X=W*.57f;Y=H*.5f;}
    FVector2D Here(X,Y);
    const bool Open=Available(G,Here)||G.OnPad;
    if(!Open&&!Dragging) {Valid=false;Hover=-1;NextPick=0;return false;}
    const double F=.5*W/FMath::Tan(FMath::DegreesToRadians(G.CamFov*.5));
    const bool Click=Tap(EKeys::LeftMouseButton)&&MouseAvailable;
    const bool LDown=Held(EKeys::LeftMouseButton)&&MouseAvailable;
    const auto Ray=G.CamRot.RotateVector(FVector(F,X-.5*W,.5*H-Y).GetSafeNormal());
    if(NextPick<=G.Total||!Pointer.Equals(Here,.1)||Click||Dragging) {
        Pointer=Here;
        NextPick=G.Total+.12f;
        Valid=Pick(G,Ray,Point);
        if(!Dragging) {
            Hover=-1;
            double Best=FMath::Square(22.*Scale);
            for(int I=0;I<G.Draft.Markers.Num();++I) {
                const auto Local=G.CamRot.UnrotateVector(G.Draft.Markers[I].P-G.CamPos);
                if(Local.X<=.2)continue;
                const FVector2D Screen(.5*W+Local.Y*F/Local.X,.5*H-Local.Z*F/Local.X);
                const double Error=((Handles.IsValidIndex(I)?Handles[I]:Screen)-Here).SizeSquared();
                if(Error<=Best){Hover=I;Best=Error;}
            }
        }
    }
    if(Dragging) {
        auto& Markers=G.Draft.Markers;
        if(Tap(EKeys::Escape)||Tap(EKeys::RightMouseButton)) {
            if(Moved&&!G.Undo.IsEmpty()){G.Draft=G.Undo.Pop();G.Edit=Anchor;}
            Dragging=false;Moved=false;G.SelectAnchor=-1;Refresh(G);return true;
        }
        const double Movement=(StartMouse-Here).Size();
        if(!Moved&&Movement>=4.*Scale&&(Valid||HeightDrag)) {
            SavePoint(G);Moved=true;
            if(DragCopy) {
                const int Start=G.SelectAnchor>=0?FMath::Min(G.SelectAnchor,G.Edit):G.Edit;
                const int End=G.SelectAnchor>=0?FMath::Max(G.SelectAnchor,G.Edit):G.Edit;
                const int Count=End-Start+1;
                if(Markers.Num()+Count>2048){G.Undo.Pop();Moved=Dragging=false;G.Notify(TEXT("Checkpoint limit reached"));return true;}
                TArray<FGate> Copies;Copies.Append(Markers.GetData()+Start,Count);
                Markers.Insert(Copies,End+1);G.Edit+=Count;if(G.SelectAnchor>=0)G.SelectAnchor+=Count;
            }
            Positions.Reset();for(const auto& Marker:Markers)Positions.Add(Marker.P);
        }
        if(Moved&&(Valid||HeightDrag)) {
            const auto ShiftBy=HeightDrag?FVector(0,0,(StartMouse.Y-Y)*Range*.0011/Scale):Point-PressPoint;
            const int Start=G.SelectAnchor>=0?FMath::Min(G.SelectAnchor,G.Edit):G.Edit;
            const int End=G.SelectAnchor>=0?FMath::Max(G.SelectAnchor,G.Edit):G.Edit;
            for(int I=Start;I<=End;++I) {
                auto P=Positions[I]+ShiftBy;
                if(!HeightDrag&&Start==End&&Placement!=EPlacement::Height)P=Point;
                P.Z=FMath::Clamp(P.Z,-65.,8000.);
                if(P.SizeSquared()<23000.*23000.)Markers[I].P=P;
            }
            if(HeightDrag)PlaneZ=Markers[G.Edit].P.Z;
            Refresh(G);
        }
        if(!LDown) {Dragging=Moved=false;Positions.Reset();NextPick=0;}
        return true;
    }
    if(Tap(EKeys::MiddleMouseButton)||Held(EKeys::MiddleMouseButton)) {
        float DX,DY;PC->GetInputMouseDelta(DX,DY);
        if(Shift) {
            const auto Q=FRotator(0,Azimuth,0).Quaternion();
            Pivot-=(Q.GetRightVector()*DX+Q.GetForwardVector()*DY)*Range*.00115/Scale;
        } else {
            Azimuth=FMath::UnwindDegrees(Azimuth+DX*.28f);
            Elevation=FMath::Clamp(Elevation+DY*.18f,7.f,89.6f);
        }
        NextPick=0;return true;
    }
    const int Scroll=int(Tap(EKeys::MouseScrollUp))-int(Tap(EKeys::MouseScrollDown));
    if(Scroll) {
        if(Ctrl)Action(G,MapRows::Radius,Scroll,false);
        else if(Shift)Action(G,MapRows::Altitude,Scroll,false);
        else {
            const float Before=Range;Range=FMath::Clamp(Range*(Scroll>0?.79f:1.27f),12.f,17400.f);
            if(Valid)Pivot+=((Point-Pivot)*(1.-Range/Before)).GetClampedToMaxSize(Before*.48);
        }
        NextPick=0;return true;
    }
    if(Click) {
        if(Hover>=0) {
            if(!Shift&&(G.SelectAnchor<0||Hover<FMath::Min(G.Edit,G.SelectAnchor)||Hover>FMath::Max(G.Edit,G.SelectAnchor)))G.SelectAnchor=-1;
            G.Edit=Hover;G.Cursor=MapRows::Point;Anchor=Hover;
            Radius=G.Draft.Markers[G.Edit].Radius;
            StartMouse=Here;PressPoint=Valid?Point:G.Draft.Markers[Hover].P;
            Dragging=LDown;DragCopy=Ctrl;HeightDrag=Shift;Moved=false;
            G.Refresh();return true;
        }
        if(Valid)Add(G,Point);else G.Notify(TEXT("Choose a visible surface or change placement"));
        return true;
    }
    return false;
}
bool FIslandEditor::Keys(FSession& G) {
    if(VehicleMenu)return VehicleKeys(G);
    auto* PC=G.PC;
    auto Tap=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
    auto Axis=[&](FKey K){const float V=PC->GetInputAnalogKeyState(K);return FMath::Abs(V)>.15f?V:0.f;};
    const bool Ctrl=Held(EKeys::LeftControl)||Held(EKeys::RightControl);
    const bool Shift=Held(EKeys::LeftShift)||Held(EKeys::RightShift);
    if(Dragging)return Mouse(G);
    if(Ctrl) {
        const FKey Keys0[]={EKeys::C,EKeys::V,EKeys::D,EKeys::Z,EKeys::Y,EKeys::S,EKeys::O};
        const int Ids[]={MapRows::Copy,MapRows::Paste,MapRows::Duplicate,MapRows::Undo,MapRows::Redo,Shift?MapRows::SaveAs:MapRows::Save,MapRows::Load};
        for(int I=0;I<7;++I)if(Tap(Keys0[I])){Action(G,Ids[I],1,true);return true;}
    }
    if(Tap(EKeys::F2)){G.StartNaming(false);return true;}
    if(Tap(EKeys::F5)){Test(G);return true;}
    if(Tap(EKeys::F6)){StartDrive(G,false);return true;}
    if(Tap(EKeys::M)){Toggle(G);return true;}
    if(Tap(EKeys::Home)||Tap(EKeys::F4)){Frame(G,Tap(EKeys::Home));return true;}
    if(Tap(EKeys::End)){Pivot=G.Me().S.Pos;Range=150.f;NextPick=0;return true;}
    if(Tap(EKeys::LeftBracket)||Tap(EKeys::RightBracket)){Guide(G,Tap(EKeys::RightBracket)?1:-1,Shift);return true;}
    if(Tap(EKeys::Delete)||Tap(EKeys::Gamepad_FaceButton_Top)){Action(G,MapRows::Delete,1,true);return true;}
    if(Tap(EKeys::Insert)||Tap(EKeys::Gamepad_FaceButton_Left)){Action(G,MapRows::Add,1,true);return true;}
    if(Tap(EKeys::F)){Action(G,MapRows::Roads,1,true);return true;}
    if(Tap(EKeys::V)&&!Ctrl){SelectCar(G,!G.Edit);return true;}
    if(Tap(EKeys::R)){Action(G,MapRows::Placement,1,true);return true;}
    if(Tap(EKeys::Escape)||Tap(EKeys::Gamepad_FaceButton_Right))return false;
    const double Scale=G.Delta*(Shift?1.91:.63);
    const float Horizontal=Axis(EKeys::Gamepad_LeftX)+(Ctrl?0:Held(EKeys::D)-Held(EKeys::A));
    const float Vertical=Axis(EKeys::Gamepad_LeftY)+(Ctrl?0:Held(EKeys::W)-Held(EKeys::S));
    const float Turn=Axis(EKeys::Gamepad_RightX)+Held(EKeys::E)-Held(EKeys::Q);
    const float Tilt=Axis(EKeys::Gamepad_RightY)+Held(EKeys::PageUp)-Held(EKeys::PageDown);
    const float Zoom=Axis(EKeys::Gamepad_RightTriggerAxis)-Axis(EKeys::Gamepad_LeftTriggerAxis)+Held(EKeys::Equals)-Held(EKeys::Hyphen);
    const int Fly=Held(EKeys::Z)-Held(EKeys::X);
    const bool Moving=!Ctrl&&(Horizontal||Vertical||Turn||Tilt||Zoom||Fly);
    if(Moving) {
        const auto Q=FRotator(0,Azimuth,0).Quaternion();
        Azimuth=FMath::UnwindDegrees(Azimuth+Turn*G.Delta*86.f);
        Elevation=FMath::Clamp(Elevation+Tilt*G.Delta*53.f,7.f,89.6f);
        Pivot+=(Q.GetForwardVector()*Vertical+Q.GetRightVector()*Horizontal+FVector::UpVector*Fly)*(Scale*Range);
        Pivot.X=FMath::Clamp(Pivot.X,-19500.,19500.);Pivot.Y=FMath::Clamp(Pivot.Y,-19500.,19500.);
        Pivot.Z=FMath::Clamp(Pivot.Z,-65.,8000.);
        Range=FMath::Clamp(Range*FMath::Exp(-Zoom*G.Delta*1.62f),12.f,17400.f);
        NextPick=0;
    }
    if(Mouse(G))return true;
    return Moving||Ctrl;
}
}
