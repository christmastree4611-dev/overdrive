#include "IslandEditor.h"
#include "DashShared.h"
#include "Navigation.h"

namespace OD {
void FIslandEditor::StartDrive(FSession& G,bool NewRoute) {
    if(G.Online||G.Race||G.Me().Foot.Active){G.Notify(TEXT("Start recording from a vehicle in solo free drive"));return;}
    if(!G.Draft.OnMap)Toggle(G);
    if(NewRoute||G.Draft.Markers.IsEmpty())Begin(G,true);
    if(G.Draft.Markers.Num()==1) {
        auto& M=G.Draft.Markers[0];
        M.P=G.Me().S.Pos;M.Q=G.Me().S.Rot;M.Radius=Suggested(G.Me().V);M.Change.Reset();
        G.Draft.Vehicle=G.Me().V.Id;M.FixedRotation=false;
    } else if(FVector::Dist(G.Draft.Markers.Last().P,G.Me().S.Pos)>250.) {
        G.Notify(TEXT("Drive near the last gate to continue, or start a new route"));return;
    }
    Auto=Recording=true;Tangent=G.Me().S.Rot.GetForwardVector();
    G.Edit=G.Draft.Markers.Num()-1;G.SelectAnchor=-1;
    LastPos=G.Me().S.Pos;Trail.Reset();Travel=0;
    G.Menu(EScreen::Drive);G.Notify(TEXT("RECORDING    /    F6 to edit the route"),2.1f);
}
bool FIslandEditor::CommitGate(FSession& G,bool Manual) {
    auto& Items=G.Draft.Markers;const auto& R=G.Me();const FVector Position=R.S.Pos;
    if(Items.IsEmpty()||Items.Num()>=2048)return false;
    auto& Last=Items.Last();
    const double Distance=FVector::Dist(Last.P,Position);
    if(Distance<3.||Position.SizeSquared()>23000.*23000.||Position.Z< -65.)return false;
    if(!Manual&&Distance<FMath::Max(10.f,Last.Radius*1.5f))return false;
    SavePoint(G);
    FGate M;M.P=Position;M.Q=R.S.Rot;M.Radius=Suggested(R.V);
    if(!R.V.Air()&&!R.V.Sea()&&Distance<M.Radius*1.9)M.Radius=FMath::Clamp(float(Distance)*.43f,4.f,M.Radius);
    if(R.V.Air()&&Distance<M.Radius*1.65)M.Radius=FMath::Clamp(float(Distance)*.47f,7.f,M.Radius);
    Items.Add(M);G.Edit=Items.Num()-1;Tangent=R.S.Vel.GetSafeNormal(.01,R.S.Rot.GetForwardVector());
    Trail.Reset();Travel=0;LastPos=Position;
    if(Manual)G.Tone(820,.085);
    return true;
}
void FIslandEditor::PreviewDrive(FSession& G) {
    if(!Recording||!G.Draft.OnMap||G.Draft.Markers.IsEmpty())return;
    const auto& R=G.Me();const auto& S=R.S;
    if(!Auto||S.Speed<1.3f){LastPos=S.Pos;return;}
    const FVector Segment=S.Pos-LastPos;
    const double Stride=Segment.Size();
    if(Stride>FMath::Max(42.,S.Speed*.32)){
        Auto=false;G.Notify(TEXT("Vehicle relocated    /    Press T to resume capture"));return;
    }
    if(Stride<1.5)return;
    Travel+=float(Stride);LastPos=S.Pos;Trail.Add(S.Pos);
    const bool Air=R.V.Air(),Water=R.V.Sea();
    const FVector Start=G.Draft.Markers.Last().P;
    const float Reach=Air?FMath::Clamp(R.V.TopSpeed*3.2f,100.f,880.f):Water?FMath::Clamp(R.V.TopSpeed*3.6f,67.f,242.f):FMath::Clamp(S.Speed*3.2f,62.f,228.f);
    const double Allowed=Air?Suggested(R.V)*.51:Water?10.:3.65;
    const auto Heading=S.Vel.GetSafeNormal();
    bool Corner=(Heading|Tangent)<.91;
    bool Capture=Corner||Travel>=Reach;
    if(!Capture)for(auto& P:Trail)if(FMath::PointDistToSegmentSquared(P,Start,S.Pos)>Allowed*Allowed){Capture=true;break;}
    if(Capture&&CommitGate(G,false)) {
        // Follow turn-in and the exit independently on a long corner.
        if(Corner)G.Draft.Markers.Last().Radius=FMath::Min(G.Draft.Markers.Last().Radius,Air?100.f:Water?31.f:14.f);
        if(G.Draft.Markers.Num()>=2048)EndDrive(G,false);
    }
    if(Trail.Num()>1100)Trail.RemoveAt(0,400,EAllowShrinking::No);
}
void FIslandEditor::EndDrive(FSession& G,bool Close) {
    if(!Recording)return;
    if(!Close||FVector::Dist(G.Me().S.Pos,G.Draft.Markers[0].P)>G.Draft.Markers[0].Radius*1.6f)CommitGate(G,true);
    Recording=false;Recenter=true;Trail.Reset();
    if(Close&&G.Draft.Markers.Num()>=3) {
        if(G.Draft.Markers.Num()>3&&FVector::Dist(G.Draft.Markers.Last().P,G.Draft.Markers[0].P)<G.Draft.Markers[0].Radius)
            G.Draft.Markers.Pop();
        G.Draft.Closed=true;
    }
    G.Edit=G.Draft.Markers.Num()-1;
    G.Menu(EScreen::Creator);
    G.Notify(FString::Printf(TEXT("%d checkpoints recorded"),G.Draft.Markers.Num()));
}
bool FIslandEditor::Drive(FSession& G) {
    auto Tap=[&](FKey K){return G.PC->WasInputKeyJustPressed(K);};
    if(!Recording){StartDrive(G,true);return true;}
    if(Tap(EKeys::F6)||Tap(EKeys::B)||Tap(EKeys::F7)||Tap(EKeys::Gamepad_LeftThumbstick)){
        EndDrive(G,Tap(EKeys::F7));return true;
    }
    if(Tap(EKeys::T)){Auto=!Auto;Tangent=G.Me().S.Rot.GetForwardVector();LastPos=G.Me().S.Pos;Trail.Reset();Travel=0;}
    if(Tap(EKeys::Insert)||Tap(EKeys::Enter)||Tap(EKeys::Gamepad_DPad_Left)){
        if(!CommitGate(G,true))G.Notify(TEXT("Move farther from the last checkpoint"));
        return true;
    }
    if(Tap(EKeys::Delete)||Tap(EKeys::BackSpace)) {
        if(G.Draft.Markers.Num()>1){SavePoint(G);G.Draft.Markers.Pop();G.Edit=G.Draft.Markers.Num()-1;Auto=false;G.Notify(TEXT("Gate removed    /    Press T for automatic capture"));}
        return true;
    }
    if(Tap(EKeys::Tab)||Tap(EKeys::M)||Tap(EKeys::G)||Tap(EKeys::K)||Tap(EKeys::J)||Tap(EKeys::Gamepad_DPad_Up)){
        G.Notify(TEXT("F6 to finish recording first"));return true;
    }
    return false;
}
bool FIslandEditor::ChangeVehicle(FSession& G,int Index) {
    if(!Recording||!G.Fleet.IsValidIndex(Index)||G.Draft.Markers.IsEmpty())return false;
    const auto& V=G.Fleet[Index];auto& R=G.Me();
    if(V.Id==R.V.Id)return true;
    const FState Before=R.S;
    if(V.Sea()&&G.Island.Terrain(Before.Pos.X,Before.Pos.Y)>-.4) {
        G.Notify(TEXT("Move over water for a marine transformation"));return true;
    }
    if(!CommitGate(G,true))SavePoint(G);
    if(G.Draft.Markers.Num()==1)G.Draft.Vehicle=V.Id;
    else G.Draft.Markers.Last().Change=V.Id;
    G.Selected=Index;G.Change(R,V.Id);
    auto& S=R.S;
    const auto Forward=Before.Vel.GetSafeNormal(.01,Before.Rot.GetForwardVector());
    S.Rot=Forward.GetSafeNormal2D(.0001,FVector::ForwardVector).ToOrientationQuat();
    if(V.Air()) {
        S.Pos.Z+=3.;
        if(V.Kind!=EKind::Heli)S.Vel=Forward*FMath::Clamp(Before.Vel.Size(),V.TopSpeed*.46,V.TopSpeed*.92);
    } else if(V.Sea()) {
        S.Pos.Z=FMath::Clamp(S.Pos.Z,V.Kind==EKind::Sub?-38.:.36,100.);
        S.Vel=S.Rot.GetForwardVector()*FMath::Clamp(Before.Vel.Size(),15.,V.TopSpeed*.8);
    }
    LastPos=S.Pos;Tangent=S.Rot.GetForwardVector();G.Cut=true;
    G.Notify(TEXT("TRANSFORM    /    ")+V.Name);
    return true;
}
void FIslandEditor::DriveHUD(FSession& G,AODHUD& H,UCanvas* C) {
    if(!Recording||G.Draft.Markers.IsEmpty())return;
    using namespace Dash;
    FPage D(H,C);
    const float X=D.W*.5f-258,Y=35;
    D.Box(X,Y,516,88,Panel);D.Box(X,Y,4,88,Hot);
    D.Text(FString::Printf(TEXT("REC    /    %s    /    %d GATES"),Auto?TEXT("AUTO"):TEXT("MANUAL"),G.Draft.Markers.Num()),X+19,Y+8,21,Mint);
    D.Text(FString::Printf(TEXT("%.0f m"),FVector::Dist(G.Me().S.Pos,G.Draft.Markers.Last().P)),X+496,Y+10,18,White,1);
    D.Text(TEXT("Enter  Drop gate      T  Auto      V  Transform      Del  Undo"),X+19,Y+37,17,White);
    D.Text(TEXT("F6  Finish and edit       F7  Close circuit and edit"),X+19,Y+60,17,Ash);
}
}
