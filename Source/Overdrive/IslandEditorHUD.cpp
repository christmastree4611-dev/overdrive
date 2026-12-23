#include "IslandEditor.h"
#include "DashShared.h"
namespace OD {
void FIslandEditor::Draw(FSession& G,AODHUD& H,UCanvas* C) {
    using namespace Dash;
    FPage D(H,C);
    const float W=D.W,B=D.Ht;
    const auto& Course=G.Study;
    const auto& Points=G.Draft.Markers;
    const float F=.5f*W/FMath::Tan(FMath::DegreesToRadians(G.CamFov*.5f));
    auto Project=[&](const FVector& P,FVector2D& V) {
        auto Local=G.CamRot.UnrotateVector(P-G.CamPos);
        if(Local.X<=.4)return false;
        V=FVector2D(W*.5+F*Local.Y/Local.X,B*.5-F*Local.Z/Local.X);
        return FMath::Abs(V.X)<W*12&&FMath::Abs(V.Y)<B*12;
    };
    auto Segment=[&](const FVector& A,const FVector& Z,FLinearColor Color,float Thick) {
        FVector2D U,V;
        if(Project(A,U)&&Project(Z,V)) {
            D.Line(U.X,U.Y,V.X,V.Y,Dim(Ink,.66),Thick+2.3f);
            D.Line(U.X,U.Y,V.X,V.Y,Color,Thick);
        }
    };
    auto Circle=[&](const FVector& P,const FVector& Y,const FVector& Z,double R,FLinearColor Tint,float Width) {
        FVector A=P+Y*R;
        for(int J=1;J<=36;++J) {
            const double Phase=J*(UE_DOUBLE_TWO_PI/36.);
            const auto Next=P+(Y*FMath::Cos(Phase)+Z*FMath::Sin(Phase))*R;
            Segment(A,Next,Tint,Width);A=Next;
        }
    };
    const int First=G.SelectAnchor>=0?FMath::Min(G.SelectAnchor,G.Edit):G.Edit;
    const int Last=G.SelectAnchor>=0?FMath::Max(G.SelectAnchor,G.Edit):G.Edit;
    for(int I=1;I<Course.Gates.Num();++I) {
        const FVector A=Course.Gates[I-1].P,Z=Course.Gates[I].P;
        const auto Tint=I-1==G.Edit?Lemon:Mint;
        Segment(A,Z,Tint,2.6f);
        if(I<180||I==G.Edit) {
            const FVector Tip=FMath::Lerp(A,Z,.56);
            const auto X=(Z-A).GetSafeNormal();
            const auto Y=(X^G.CamRot.GetForwardVector()).GetSafeNormal();
            const double L=FMath::Min(FVector::Dist(A,Z)*.14,FVector::Dist(Tip,G.CamPos)*.014);
            Segment(Tip,Tip-X*L+Y*(L*.51),Tint,2.6f);
            Segment(Tip,Tip-X*L-Y*(L*.51),Tint,2.6f);
        }
    }
    if(Valid&&!Dragging&&Hover<0&&Points.IsValidIndex(G.Edit)) {
        Segment(Points[G.Edit].P,Point,Dim(White,.56),1.4f);
        Circle(Point,FVector::ForwardVector,FVector::RightVector,Radius,Dim(White,.75),1.5f);
        FVector2D Mouse;
        if(Project(Point,Mouse)) {
            D.Box(Mouse.X-6,Mouse.Y-1,12,2,Lemon);D.Box(Mouse.X-1,Mouse.Y-6,2,12,Lemon);
            const float PX=FMath::Clamp(float(Mouse.X)+19,368.f,W-202);
            const float PY=FMath::Clamp(float(Mouse.Y)+15,53.f,B-147);
            D.Box(PX,PY,182,34,Panel);
            D.Text(Material+FString::Printf(TEXT("    %.1f m"),Point.Z),PX+91,PY+8,16,Mint,.5,163);
        }
    }
    Handles.Init(FVector2D(-9999,-9999),Points.Num());
    for(int I=0;I<Points.Num();++I) {
        const auto& Gate=Course.Gates[I];
        const bool Selected=I>=First&&I<=Last;
        const auto Color=Selected?Lemon:I==Hover?White:!Gate.Change.IsEmpty()?FLinearColor(1.f,.22f,.85f):
                         Gate.HasBank()?FLinearColor(.35f,.67f,1.f):I==0?White:Mint;
        FVector2D P;
        if(!Project(Gate.P,P))continue;
        if(Selected||I==Hover) {
            Circle(Gate.P,Gate.Y(),Gate.Z(),Gate.Radius,Color,2.2f);
            const FVector Axis=Gate.X()*Gate.Radius;
            Segment(Gate.P,Gate.P+Axis*.86,White,2.4f);
            Segment(Gate.P+Axis*.86,Gate.P+Axis*.6+Gate.Y()*Gate.Radius*.14,White,2.);
            Segment(Gate.P+Axis*.86,Gate.P+Axis*.6-Gate.Y()*Gate.Radius*.14,White,2.);
            if(Gate.HasBank()) {
                const FVector Wing=Gate.Y().RotateAngleAxis(-Gate.BankTarget,Gate.X())*Gate.Radius;
                Segment(Gate.P-Wing,Gate.P+Wing,Lemon,2.5f);
            }
            const double Floor=G.Island.HeightAt(Gate.P.X,Gate.P.Y);
            if(FMath::Abs(Floor-Gate.P.Z)>3.)Segment(Gate.P,FVector(Gate.P.X,Gate.P.Y,Floor),Ash,1.);
        }
        if(P.X<340||P.X>W+25||P.Y<0||P.Y>B+25)continue;
        const bool Label=I==Hover||Selected||!I||I==Points.Num()-1||!Gate.Change.IsEmpty()||
            Points.Num()<22||FVector::Dist(Points[I].P,Points[I-1].P)*F/Range>41.;
        if(!Label){D.Box(P.X-3,P.Y-3,6,6,Color);Handles[I]=P*D.Scale;continue;}
        // Offset badges on out-and-back roads while leaving their true gate
        // positions intact. Both passes remain separately clickable.
        const auto Base=P;
        if(Points.Num()<180)for(int Pass=0;Pass<8;++Pass) {
            bool Taken=false;
            for(int J=0;J<I;++J)if((P-Handles[J]/D.Scale).SizeSquared()<42.*42.){Taken=true;break;}
            if(!Taken)break;
            P=Base+FVector2D(47.*(Pass%2?-1:1)*(1+Pass/2),0);
        }
        if(!P.Equals(Base,.5))D.Line(Base.X,Base.Y,P.X,P.Y,Color,2.);
        Handles[I]=P*D.Scale;
        const float Size=Selected?35:29;
        const float BoxW=I>=999?49:Size;
        D.Box(P.X-BoxW*.5-2,P.Y-Size*.5-2,BoxW+4,Size+4,Ink);
        D.Box(P.X-BoxW*.5,P.Y-Size*.5,BoxW,Size,Color);
        D.Text(Num(I+1),P.X,P.Y-10,20,Ink,.5,BoxW-3);
        FString Caption;
        if(!I)Caption=G.Draft.Closed?TEXT("LAP"):TEXT("START");
        else if(Gate.Touchdown)Caption=TEXT("TOUCHDOWN");
        else if(I==Points.Num()-1&&!G.Draft.Closed)Caption=TEXT("FINISH");
        else if(!Gate.Change.IsEmpty())Caption=Gate.Change==TEXT("?")?FString(TEXT("RANDOM")):G.Fleet[G.Id(Gate.Change)].Name;
        if(!Caption.IsEmpty()&&P.Equals(Base,.5)&&(Selected||I==Hover||Points.Num()<=18||!I)) {
            D.Box(P.X-66,P.Y+20,132,26,Panel);D.Text(Caption,P.X,P.Y+24,16,Color,.5,123);
        }
    }
    if(G.OnPad){D.Box(W*.57f-9,B*.5f-1,18,2,Lemon);D.Box(W*.57f-1,B*.5f-9,2,18,Lemon);}
    const float X=29,Y=29;
    D.Box(X,Y,324,753,Panel);D.Box(X,Y,5,95,Mint);
    D.Text(TEXT("ISLAND EDITOR"),X+19,Y+12,17,Mint);
    D.Text(G.Draft.Title,X+19,Y+35,26,White,0,284);
    D.Text(FString::Printf(TEXT("%.2f km   /   %d gates   /   %s"),Course.Length*.001,Points.Num(),G.Draft.Closed?TEXT("Circuit"):TEXT("Sprint")),X+19,Y+67,17,Ash);
    const int Start=FMath::Clamp(G.Cursor-6,0,FMath::Max(0,G.Rows.Num()-13));
    for(int I=Start;I<FMath::Min(Start+13,G.Rows.Num());++I) {
        const bool Focus=G.Cursor==I;
        const float RowY=Y+107+(I-Start)*44;
        D.Box(X+10,RowY,304,41,Focus?Lemon:Dim(White,I%2?.052:.025));
        D.Text(G.Rows[I],X+21,RowY+10,20,Focus?Ink:White,0,G.Values[I].IsEmpty()?274:153);
        D.Text(G.Values[I],X+302,RowY+11,18,Focus?Ink:Ash,1,125);
        G.Buttons.Add({FVector2D(X+10,RowY)*D.Scale,FVector2D(X+314,RowY+41)*D.Scale,I});
    }
    D.Bar(X+19,Y+693,236,3,float(G.Cursor+1)/G.Rows.Num(),Mint);
    D.Text(Num(G.Cursor+1)+TEXT(" / ")+Num(G.Rows.Num()),X+302,Y+683,16,Ash,1);
    D.Text(TEXT("Arrows   Adjust     Enter   Select     Esc   Exit"),X+19,Y+714,16,White,0,290);
    D.Box(W-329,29,300,117,Panel);
    D.Text(FString::Printf(TEXT("GATE %d   /   %s"),G.Edit+1,*G.Values[MapRows::Placement].ToUpper()),W-310,41,17,Mint,0,266);
    const auto& At=Points[G.Edit].P;
    D.Text(FString::Printf(TEXT("X  %.1f     Y  %.1f     Z  %.1f"),At.X,At.Y,At.Z),W-310,66,16,White,0,265);
    D.Text(G.Edit>0?FString::Printf(TEXT("From previous   %.1f m"),FVector::Dist(At,Points[G.Edit-1].P)):G.Fleet[G.Id(G.Draft.Vehicle)].Name,W-310,91,18,Ash,0,265);
    D.Text(FString::Printf(TEXT("View    %.0f m      /      %d selected"),Range,Last-First+1),W-310,116,16,Ash);
    D.Box(29,B-96,W-58,70,Panel);
    if(G.OnPad) {
        D.Text(TEXT("Left stick  Move    Right stick  Orbit    Triggers  Zoom    X  Insert    Y  Delete"),49,B-87,18,White);
        D.Text(TEXT("D-pad  Adjust rows      A  Apply      B  Exit"),49,B-58,17,Mint);
    } else {
        D.Text(TEXT("Click  Place or drag     Shift + drag  Height     WASD  Pan     Middle drag  Orbit     Wheel  Zoom     Home  Frame route"),49,B-87,18,White,0,W-100);
        D.Text(TEXT("[ ]  Gate      Shift + [ ]  Select range      V  Vehicle      F  Follow roads      F5  Test      F6  Record      Ctrl + S  Save      M  Modular"),49,B-58,17,Mint,0,W-100);
    }
    const FString Note=G.Toast>0?G.Message:Reason.IsEmpty()?G.Warning:Reason;
    if(!Note.IsEmpty()) {
        const float L=FMath::Max(375.f,W*.5f-215);
        D.Box(L,B-157,573,45,Panel);
        D.Text(Note,L+286,B-146,20,G.Toast>0||Points.Num()==1?Mint:Lemon,.5,540);
    }
    if(VehicleMenu)DrawCars(G,H,C);
}
}
