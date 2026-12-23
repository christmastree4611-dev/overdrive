#include "DashShared.h"
#include "Navigation.h"
#include "Engine/Texture2D.h"
namespace OD::Dash {
void Atlas(FPage& D,FSession& Game,float X,float Y,float Width) {
    if(!Game.Nav)return;
    auto& N=*Game.Nav;
    if(!N.Spots.IsValidIndex(Game.Cursor))return;
    const auto& Focus=N.Spots[Game.Cursor];
    const float Aspect=float(N.WorldY/N.WorldX);
    const float Height=FMath::Min(Width*Aspect,576.f);
    Width=Height/Aspect;
    D.Box(X-3,Y-59,Width+6,Height+154,Panel);
    D.Text(Focus.Name,X+16,Y-48,30,White,0,Width-220);
    D.Text(Focus.Event>=0?TEXT("ENTER   Race setup"):TEXT("ENTER   Fast travel"),X+Width-17,Y-40,18,Mint,1);
    const double Zoom=N.Magnification();
    const double Scale=Width/N.WorldX*Zoom;
    N.AimView(Game.Cursor);
    auto& Center=N.Center;
    const FVector2D World(N.WorldX,N.WorldY),PanelSize(Width,Height);
    const FVector2D Limit=World*.5-PanelSize*(.5/Scale);
    Center.X=FMath::Clamp(Center.X,N.MidX-FMath::Max(0.,Limit.X),N.MidX+FMath::Max(0.,Limit.X));
    Center.Y=FMath::Clamp(Center.Y,-FMath::Max(0.,Limit.Y),FMath::Max(0.,Limit.Y));
    N.Origin=Center-PanelSize*(.5/Scale);
    N.Scale=Scale*D.Scale;
    N.ScreenPos=FVector2D(X,Y)*D.Scale;
    N.Size=PanelSize*D.Scale;
    auto Project=[&](FVector W){return FVector2D(X,Y)+(FVector2D(W.X,W.Y)-N.Origin)*Scale;};
    auto Inside=[&](FVector2D P,float Margin=2){return P.X>X+Margin&&P.X<X+Width-Margin&&P.Y>Y+Margin&&P.Y<Y+Height-Margin;};
    if(N.Contours.IsValid()) D.H.DrawTexture(N.Contours.Get(),N.ScreenPos.X,N.ScreenPos.Y,N.Size.X,N.Size.Y,
        .5+(N.Origin.X-N.MidX)/N.WorldX,.5+N.Origin.Y/N.WorldY,1./Zoom,1./Zoom,FLinearColor::White,BLEND_Opaque);
    else D.Box(X,Y,Width,Height,Ink);
    auto Line=[&](FVector2D A,FVector2D B,FLinearColor Color,float Thickness) {
        auto Delta=B-A;
        double Low=0,High=1;
        for(int I=0;I<2;++I) {
            const double Lo=(I?Y:X)+2,Hi=(I?Y+Height:X+Width)-2;
            if(FMath::Abs(Delta[I])<.0001) {if(A[I]<Lo||A[I]>Hi)return;}
            else {
                double L=(Lo-A[I])/Delta[I],R=(Hi-A[I])/Delta[I];
                if(L>R)Swap(L,R);
                Low=FMath::Max(Low,L);High=FMath::Min(High,R);
            }
        }
        if(High<=Low)return;
        B=A+Delta*High;A+=Delta*Low;
        D.Line(A.X,A.Y,B.X,B.Y,Color,Thickness);
    };
    for(int I=1;I<8;++I) {
        float X0=X+Width*I/8.f,Y0=Y+Height*I/8.f;
        D.Box(X0,Y,1,Height,Dim(Ash,.13));
        D.Box(X,Y0,Width,1,Dim(Ash,.13));
    }
    for(int K=0;K<Game.Island.Roads.Num();++K) {
        const auto& Road=Game.Island.Roads[K];if(Road.Num()<2)continue;
        FVector2D A=Project(Road[0]);
        const FLinearColor Color=K>=47||K==30||K==31?FLinearColor(.94,.56,.3,.74):K==16?Dim(White,.95):Dim(Ash,.87);
        float Thickness=FMath::Clamp(float(Scale*Game.Island.RoadWidths[K]*.77),1.f,5.5f);
        for(int J=1;J<Road.Num();++J) {
            FVector2D B=Project(Road[J]);
            if(J+1<Road.Num()&&FVector2D::DistSquared(A,B)<3.2)continue;
            Line(A,B,Color,Thickness);A=B;
        }
    }
    if(Focus.Event>=0) {
        const auto& Gates=Game.Library.Events[Focus.Event].Gates;
        for(int I=1;I<Gates.Num();++I)Line(Project(Gates[I-1].P),Project(Gates[I].P),Lemon,3);
    }
    if(N.Active)for(int I=1;I<N.Line.Num();++I)Line(Project(N.Line[I-1]),Project(N.Line[I]),Mint,4);
    auto Diamond=[&](FVector2D P,float R,FLinearColor C) {
        if(!Inside(P,R+1))return;
        for(float SX:{-1.f,1.f})for(float SY:{-1.f,1.f})D.Line(P.X+SX*R,P.Y,P.X,P.Y+SY*R,C,2.5f);
    };
    for(const auto& Spot:N.Spots) {
        const auto P=Project(Spot.P);
        if(!Inside(P,5))continue;
        D.Box(P.X-4,P.Y-4,8,8,Ink);
        D.Box(P.X-2.5,P.Y-2.5,5,5,Spot.Event<0?Mint:White);
    }
    const FVector2D Cursor=Project(Focus.P);
    Diamond(Cursor,11,Lemon);
    if(Inside(Cursor,16))D.Box(Cursor.X-3,Cursor.Y-3,6,6,Lemon);
    if(N.Active)Diamond(Project(N.Target),15,Mint);
    const FState& Driver=Game.Me().S;
    const FVector2D Here=Project(Game.PlayerPosition());
    if(Inside(Here,13)) {
        const auto& Foot=Game.Me().Foot;
        FVector V=Foot.Active?FRotator(0,Foot.Heading,0).Vector():Driver.Rot.GetForwardVector();
        FVector2D Forward=FVector2D(V.X,V.Y).GetSafeNormal(),Right(-Forward.Y,Forward.X);
        auto P=Here+Forward*11;
        for(float Sign:{-1.f,1.f}){
            auto Q=Here-Forward*8+Right*(7*Sign);
            D.Line(P.X,P.Y,Q.X,Q.Y,Ink,7);D.Line(P.X,P.Y,Q.X,Q.Y,White,3);
        }
    }
    D.Text(TEXT("N"),X+Width-26,Y+14,19,White,.5);
    D.Line(X+Width-26,Y+38,X+Width-26,Y+56,White,2);
    const float M=N.Zoom==0?1000:N.Zoom==1?500:N.Zoom==2?200:100;
    D.Line(X+18,Y+Height-21,X+18+M*Scale,Y+Height-21,White,3);
    D.Text(Num(M)+TEXT(" m"),X+24+M*Scale,Y+Height-31,17,Ash);
    if(N.Reticle) {
        const float U=X+Width*.5f,V=Y+Height*.5f;
        for(const float S:{-1.f,1.f}){
            D.Line(U+S*5,V,U+S*16,V,Mint,2);D.Line(U,V+S*5,U,V+S*16,Mint,2);
        }
    }
    if((N.PointerIn||N.Reticle)&&!N.Drag) {
        const bool Marker=N.Spots.IsValidIndex(N.Pointed);
        const auto Target=Marker?N.Spots[N.Pointed].P:FVector(N.Aim,0);
        const FString Label=Marker?N.Spots[N.Pointed].Name:FString(Game.Island.DistrictName(N.Aim.X,N.Aim.Y));
        const auto P=Project(Target);
        const float A=FMath::Clamp(float(P.X)+13.f,X+6,X+Width-287);
        const float B=FMath::Clamp(float(P.Y)-49.f,Y+6,Y+Height-48);
        if(Marker)Diamond(P,8,White);
        D.Box(A,B,280,38,Dim(Ink,.95));
        D.Text(Label,A+12,B+8,19,Marker?Mint:White,0,181);
        D.Text(FString::Printf(TEXT("%.1f km"),FVector::Dist2D(Target,Game.PlayerPosition())*.001),A+268,B+9,17,Ash,1,73);
    }
    D.Text(Game.OnPad?TEXT("X   Route     Y   Zoom     RS   Pan     RT   Pin     LT   Travel     RS press   Clear"):
        TEXT("F   Route    Wheel   Zoom    Middle drag   Pan    Click   Pin    Shift+click   Travel    Del   Clear"),X+18,Y+Height+19,18,White,0,Width-40);
    D.Text(Game.Toast>0?Game.Message:N.Active?N.Name+FString::Printf(TEXT("     %.2f km      %s"),N.Distance*.001,N.OnRoad?TEXT("By road"):TEXT("Direct")):TEXT("Select a destination or choose an event category."),X+18,Y+Height+53,19,N.Active?Mint:Ash,0,Width-40);
}
void Guidance(FPage& D,FSession& Game) {
    if(!Game.Nav||Game.Race)return;
    auto& N=*Game.Nav;
    if(N.Active) {
        const auto& S=Game.Me().S;
        const FVector From=Game.PlayerPosition();
        FVector Aim=N.Target;
        for(int I=1;I<N.Line.Num();++I) {
            if(FVector::DistSquared(N.Line[I],From)>FMath::Square(40.+S.Speed*.5)) {Aim=N.Line[I];break;}
        }
        FVector Vec=Game.CamRot.UnrotateVector(Aim-From);
        const double Dir=FMath::Atan2(Vec.Y,Vec.X);
        FVector2D Ahead(FMath::Sin(Dir),-FMath::Cos(Dir)),Right(-Ahead.Y,Ahead.X);
        FVector2D Origin(D.W*.5-134,71);
        D.Box(D.W*.5-165,39,330,64,Panel);
        for(float Sign:{-1.f,1.f}) {
            FVector2D P=Origin+Ahead*13,Q=Origin-Ahead*9+Right*(12*Sign);
            D.Line(P.X,P.Y,Q.X,Q.Y,Mint,4);
        }
        D.Text(N.Name,D.W*.5-96,46,21,White,0,247);
        D.Text(FString::Printf(TEXT("%.2f km    /    %s"),N.Distance*.001,N.OnRoad?TEXT("Route"):TEXT("Direct")),D.W*.5-96,75,16,Mint);
    }
    if(Game.Library.Events.IsValidIndex(N.Nearby)&&Game.Me().S.Speed<19.&&Game.GallerySlot()<0) {
        const auto& C=Game.Library.Events[N.Nearby];
        D.Box(45,114,316,67,Panel);D.Box(45,114,5,67,Mint);
        D.Text(C.Title,62,124,22,White,0,280);
        D.Text(TEXT("ENTER    /    Race setup"),62,153,16,Mint);
    }
}
}
