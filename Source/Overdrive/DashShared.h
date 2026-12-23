#pragma once
#include "Session.h"
#include "Combat.h"
#include "OverdriveGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Styling/CoreStyle.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"
#include "GameFramework/PlayerController.h"
namespace OD {
namespace Dash {
static FLinearColor Ink(.008,.013,.028,1), Panel(.009,.016,.031,.94), White(.93,.97,.99), Ash(.55,.63,.71), Mint(.075,.97,.67), Lemon(.83,1,.08), Hot(1,.22,.08);
static FLinearColor Dim(FLinearColor C,float A){C.A=A;return C;}
static FString Time(float Seconds) {
    int Value=FMath::Max(0,FMath::RoundToInt(Seconds*1000));
    return FString::Printf(TEXT("%02d:%02d.%03d"),Value/60000,(Value/1000)%60,Value%1000);
}
static FString Num(int N){return FString::FromInt(N);}
struct FPage {
    AODHUD& H;
    UCanvas* C;
    float Scale,W,Ht;
    TSharedPtr<FSlateFontMeasure> Measure;
    FPage(AODHUD& Owner,UCanvas* Canvas):H(Owner),C(Canvas) {
        Scale=FMath::Min(Canvas->SizeY/900.f,Canvas->SizeX/1440.f);
        W=Canvas->SizeX/Scale;Ht=Canvas->SizeY/Scale;
        Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    }
    void Box(float X,float Y,float Width,float Height,FLinearColor Color) {
        if(Width>0 && Height>0) H.DrawRect(Color,X*Scale,Y*Scale,Width*Scale,Height*Scale);
    }
    void Line(float X,float Y,float X1,float Y1,FLinearColor Color,float Size=1) {
        H.DrawLine(X*Scale,Y*Scale,X1*Scale,Y1*Scale,Color,Size*Scale);
    }
    void Text(FString T,float X,float Y,float Height,FLinearColor Color=White,float Align=0,float Width=10000) {
        if(T.IsEmpty()) return;
        const FName Face=Height>43?TEXT("BoldItalic"):Height>=24?TEXT("Bold"):TEXT("Regular");
        float Pt=FMath::Max(9.f,FMath::RoundToFloat(Height*Scale*.64f));
        FSlateFontInfo Info(GEngine->GetLargeFont(),Pt,Face);
        FVector2D Bounds=Measure->Measure(T,Info);
        if(Bounds.X>Width*Scale) {
            Info.Size=FMath::Max(8.f,FMath::FloorToFloat(Pt*Width*Scale/Bounds.X));
            Bounds=Measure->Measure(T,Info);
        }
        const FVector2D Origin(FMath::RoundToFloat(X*Scale-Align*Bounds.X),FMath::RoundToFloat(Y*Scale+(Height*Scale-Bounds.Y)*.5));
        FCanvasTextItem Item(Origin,FText::FromString(T),Info,Color);
        C->DrawItem(Item);
    }
    void Bar(float X,float Y,float Width,float Height,float Value,FLinearColor Color) {
        Box(X,Y,Width,Height,Dim(White,.18));
        Box(X,Y,Width*FMath::Clamp(Value,0.f,1.f),Height,Color);
    }
    void Brand(float X,float Y,float S=1) {
        for(int K=0;K<3;++K) Line(X+K*15*S,Y+37*S,X+(18+15*K)*S,Y+3*S,K==0?Mint:Lemon,10*S);
        Text(TEXT("OVERDRIVE"),X+58*S,Y-8*S,54*S,White);
    }
    void Sketch(const FCourse& Route,float X,float Y,float Width,float Height,int Mark=-1) {
        if(Route.Gates.IsEmpty()) return;
        FVector2D Lo(FLT_MAX),Hi(-FLT_MAX);
        auto N=[&](FVector V){return FVector2D(V.X+.27*V.Y,V.Y*.68-V.Z*.96);};
        auto Add=[&](FVector P){auto V=N(P);Lo.X=FMath::Min(Lo.X,V.X);Lo.Y=FMath::Min(Lo.Y,V.Y);Hi.X=FMath::Max(Hi.X,V.X);Hi.Y=FMath::Max(Hi.Y,V.Y);};
        const auto& Preview=Route.Returns?Route.Returns->Line:Route.Gates;
        for(auto& G:Preview)Add(G.P);
        double Z=FMath::Min(Width/FMath::Max(1.,Hi.X-Lo.X),Height/FMath::Max(1.,Hi.Y-Lo.Y));
        auto P=[&](FVector V){return (N(V)-(Lo+Hi)*.5)*Z+FVector2D(X+Width*.5,Y+Height*.5);};
        auto RoadLine=[&](FVector A,FVector B,FLinearColor Color){auto U=P(A);auto V=P(B);Line(U.X,U.Y,V.X,V.Y,Color,3.8);};
        if(Route.Tiles.IsEmpty()) {
            for(int I=1;I<Preview.Num();++I)if(!Route.TransferAt(I-1))RoadLine(Preview[I-1].P,Preview[I].P,Mint);
        } else {
            int Stride=FMath::Max(1,Route.Tiles.Num()/1200);
            for(int I=Stride;I<Route.Tiles.Num();I+=Stride)if(!Route.Tiles[I].Gap)RoadLine(Route.Tiles[I-Stride].P,Route.Tiles[I].P,Route.Tiles[I].Pad?Lemon:Mint);
        }
        if(Route.Returns){auto End=P(Preview.Last().P);Box(End.X-6,End.Y-6,12,12,Lemon);}
        for(auto& G:Preview) if(!G.Change.IsEmpty()) {auto U=P(G.P); Box(U.X-4,U.Y-4,8,8,FLinearColor(.97,.23,.99));}
        auto U=P(Route.Gates[0].P);Box(U.X-6,U.Y-6,12,12,White);Box(U.X-3,U.Y-3,6,6,Ink);
    }
};
}
namespace Dash {
void TourPage(FPage& D,FSession& G,float X,float Y);
void TourResults(FPage& D,FSession& G,float L,float Top,float Right);
void EventBoard(FPage& D,FSession& G,const FCourse& C,float X,float Y);
void RaceGuide(FPage& D,FSession& G);
void Strategy(FPage& D,FSession& G,const FRacer& R);
void ArenaSketch(FPage& D,EMode Mode,float X,float Y);
void ArenaHud(FPage& D,FSession& G);
FString ArenaMetric(const FArena& A,const FRacer& R);
void Atlas(FPage& D,FSession& Game,float X,float Y,float Width);
void Guidance(FPage& D,FSession& Game);
}
}
