#include "CombatPrivate.h"
#include "OverdriveGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "CanvasItem.h"
#include "Framework/Application/SlateApplication.h"
#include "Fonts/FontMeasure.h"

namespace OD
{
namespace Arsenal
{
namespace UI
{
static const FLinearColor Ink(.005f,.012f,.024f), Plate(.012f,.026f,.047f,.96f);
static const FLinearColor White(.93f,.97f,1.f), Gray(.52f,.62f,.73f), Mint(.067f,.97f,.66f);
static const FLinearColor Lemon(.84f,1,.087f), Hot(1,.18f,.07f);
static FLinearColor Fade(FLinearColor Color,float Alpha){ Color.A=Alpha; return Color; }
static FLinearColor Accent(int32 Group){ return FLinearColor::FromSRGBColor(Tints[Group]); }

struct FLayer
{
    AODHUD& H;
    UCanvas* Canvas;
    float Scale,W,B;
    FVector2D Middle;
    TSharedPtr<FSlateFontMeasure> Measure;
    TArray<FCanvasUVTri> Triangles;
    FLayer(AODHUD& HUD,UCanvas* In):H(HUD),Canvas(In)
    {
        Scale=FMath::Min(In->SizeX/1440.f,In->SizeY/900.f);
        W=In->SizeX/Scale;
        B=In->SizeY/Scale;
        Middle=FVector2D(W*.5,B*.5);
        Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    }
    void Box(float X,float Y,float Width,float Height,FLinearColor C)
    {
        if (Width>0 && Height>0) H.DrawRect(C,X*Scale,Y*Scale,Width*Scale,Height*Scale);
    }
    void Line(FVector2D A,FVector2D Z,FLinearColor Color,float Width=1)
    {
        H.DrawLine(A.X*Scale,A.Y*Scale,Z.X*Scale,Z.Y*Scale,Color,Width*Scale);
    }
    void Text(const FString& T,float X,float Y,float Height,FLinearColor Color,float Align=.5f,float Max=380)
    {
        const FName Style=Height>38?TEXT("BoldItalic"):Height>=19?TEXT("Bold"):TEXT("Regular");
        FSlateFontInfo Font(GEngine->GetLargeFont(),FMath::Max(8.f,FMath::RoundToFloat(Height*.64f*Scale)),Style);
        FVector2D Extent=Measure->Measure(T,Font);
        if (Extent.X>Max*Scale)
        {
            Font.Size=FMath::Max(8.f,FMath::FloorToFloat(Font.Size*Max*Scale/Extent.X));
            Extent=Measure->Measure(T,Font);
        }
        const FVector2D At(FMath::RoundToFloat(X*Scale-Extent.X*Align),FMath::RoundToFloat(Y*Scale-Extent.Y*.5f));
        FCanvasTextItem Word(At,FText::FromString(T),Font,Color);
        Canvas->DrawItem(Word);
    }
    void Bar(float X,float Y,float Width,float Ratio,FLinearColor Color)
    {
        Box(X,Y,Width,4,Fade(Gray,.25f));
        Box(X,Y,Width*FMath::Clamp(Ratio,0.f,1.f),4,Color);
    }
    void Triangle(FVector2D A,FVector2D C,FVector2D D,FLinearColor Tint)
    {
        FCanvasUVTri& T=Triangles.AddDefaulted_GetRef();
        T.V0_Pos=A*Scale; T.V1_Pos=C*Scale; T.V2_Pos=D*Scale;
        T.V0_Color=T.V1_Color=T.V2_Color=Tint;
        T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
    }
    static FVector2D Radial(double Angle){ return FVector2D(FMath::Sin(Angle),-FMath::Cos(Angle)); }
    void Arc(double Angle,double Width,double Inner,double Outer,FLinearColor Tint,int32 Pieces=16)
    {
        FVector2D A=Radial(Angle-.5*Width);
        for (int32 I=1;I<=Pieces;++I)
        {
            const FVector2D C=Radial(Angle+Width*(double(I)/Pieces-.5));
            Triangle(Middle+A*Inner,Middle+A*Outer,Middle+C*Outer,Tint);
            if (Inner>0) Triangle(Middle+A*Inner,Middle+C*Outer,Middle+C*Inner,Tint);
            A=C;
        }
    }
    void Commit()
    {
        Canvas->K2_DrawTriangle(nullptr,MoveTemp(Triangles));
    }
    void Glyph(int32 Id,FVector2D At,FLinearColor Color)
    {
        auto Stroke=[&](float X,float Y,float XX,float YY,float Size=3)
        {
            Line(At+FVector2D(X,Y),At+FVector2D(XX,YY),Color,Size);
        };
        switch (Id)
        {
            case 0:
                Stroke(-15,-6,17,-6,7); Stroke(-7,-4,-12,11,7); Stroke(2,-6,1,2); Stroke(1,2,-9,2); break;
            case 1:
                for (int32 K=-1;K<=1;++K) { Stroke(9*K-5,10,9*K+4,-7,5); Stroke(9*K+5,-9,9*K+7,-12,2); }
                break;
            case 2:
                Stroke(-18,5,-13,-6,6); Stroke(-13,-6,13,-6,6); Stroke(13,-6,18,5,6);
                for (int32 K=-1;K<=1;++K) Stroke(K*8,-2,K*8,9,4);
                break;
            case 3:
                for (int32 K=0;K<16;++K) Stroke(10*FMath::Cos(K*.3927f),10*FMath::Sin(K*.3927f),
                    10*FMath::Cos((K+1)*.3927f),10*FMath::Sin((K+1)*.3927f),2);
                Stroke(-19,0,-5,0); Stroke(19,0,5,0); Stroke(0,-15,0,-5); Stroke(0,5,0,15); break;
            case 4:
                Stroke(-10,6,9,-7,9); Stroke(7,-10,16,-12); Stroke(11,-4,16,-12);
                Stroke(-13,4,-20,3); Stroke(-9,9,-11,15); Stroke(-18,11,-22,14); break;
            case 5:
                Stroke(-15,-7,15,-7,4); Stroke(-17,6,17,6,5); Stroke(-13,-7,-15,5); Stroke(13,-7,15,5);
                Stroke(0,-7,0,-13,5); Stroke(0,-5,0,3); break;
            case 6:
                Stroke(-18,8,18,8,4); Stroke(-10,6,-10,-7,6); Stroke(10,6,10,-7,6);
                Stroke(-10,-7,-10,-14,3); Stroke(10,-7,10,-14,3); Stroke(-7,1,7,1,5); break;
            default:
                Stroke(-17,1,-8,1); Stroke(-8,1,-3,-12); Stroke(-3,-12,3,12);
                Stroke(3,12,9,-1); Stroke(9,-1,17,-1); break;
        }
    }
    void Wheel(const FCombatState& S,int32 Seat)
    {
        const FDriver& D=S.Drivers[Seat];
        const int32 Id=S.Focus*Variants+S.Selection[S.Focus];
        const auto& Wpn=Rack[Id];
        const auto& Supply=D.Ammo[Id];
        const float X=float(Middle.X),Y=float(Middle.Y);
        const FLinearColor Highlight=Accent(S.Focus);
        Box(0,0,W,B,Fade(Ink,.45f));
        Arc(0,UE_DOUBLE_TWO_PI,0,166,Ink,72);
        Arc(0,UE_DOUBLE_TWO_PI,161,163,Fade(Gray,.58f),72);
        const double Step=UE_DOUBLE_TWO_PI/Families;
        for (int32 I=0;I<Families;++I)
        {
            const bool IsOn=I==S.Focus;
            const double Outer=IsOn?308:294;
            Arc(I*Step,Step-.022,174,Outer,IsOn?Highlight:Plate);
            Arc(I*Step,Step-.022,Outer+1,Outer+6,Accent(I));
            if (IsOn) Arc(I*Step,.142,149,165,Highlight,6);
        }
        Commit();
        for (int32 I=0;I<Families;++I)
        {
            const bool IsOn=I==S.Focus;
            const FVector2D A=Middle+Radial(I*Step)*(IsOn?240:233);
            Glyph(I,A-FVector2D(0,23),IsOn?Ink:Accent(I));
            Text(D.Carrying && I==6?TEXT("PORTABLE"):FamiliesText[I],A.X,A.Y+7,17,IsOn?Ink:White);
            for (int32 K=0;K<Variants;++K)
                Box(A.X-25+K*13,A.Y+25,10,4,K==S.Selection[I]?(IsOn?Ink:Accent(I)):Fade(IsOn?Ink:Gray,.33f));
        }
        Text(FString::Printf(TEXT("%02d    /    %02d"),S.Selection[S.Focus]+1,Variants),X,Y-101,16,Highlight);
        Text(Wpn.Name,X,Y-61,39,White,.5f,257);
        const TCHAR* Role=Wpn.Role;
        if (D.Carrying)
        {
            if (Id==10) Role=TEXT("Melee  /  dash strike");
            if (Id==11) Role=TEXT("Melee  /  spinning hammer");
            if (Id==19) Role=TEXT("Shoulder cannon");
            if (Id==22) Role=TEXT("Proximity mine");
            if (Id==24) Role=TEXT("Twin machine pistols");
            if (Id==27) Role=TEXT("Lobbed gravity bomb");
        }
        Text(Role,X,Y-25,17,Gray,.5f,270);
        Text(Wpn.Capacity?FString::Printf(TEXT("%02d    /    %03d"),Supply.Loaded,Supply.Spare):TEXT("UNLIMITED"),X,Y+13,22,White);
        Text(TEXT("POWER"),X-106,Y+60,14,Gray,0);
        Text(TEXT("TEMPO"),X-106,Y+86,14,Gray,0);
        Bar(X-32,Y+58,135,Wpn.Power*Wpn.Count/76.f,Highlight);
        Bar(X-32,Y+84,135,.095f/Wpn.Interval,Highlight);
        Text(S.Controller?TEXT("RIGHT STICK   Aim wheel      LB / RB   Variant      RELEASE D-PAD UP   Equip"):
             TEXT("MOUSE   Select group      SCROLL   Variant      RELEASE ALT   Equip"),X,Y+349,19,White,.5f,819);
    }
    void Live(const FCombatState& S,const FSession& Game)
    {
        const auto& D=S.Drivers[Game.ControlSeat()];
        const auto& Wpn=Rack[D.Slot];
        const auto& Ammo=D.Ammo[D.Slot];
        const FLinearColor Color=Accent(D.Slot/Variants);
        const bool Foot=D.Carrying;
        const bool Swimming=Foot && Game.Racers[0].Foot.Swimming;
        const bool Pad=Foot?Game.Racers[0].Foot.UsingPad():Game.OnPad;
        const float X=W-(Foot?334:321),Y=Game.Race&&!Game.Arena?(Game.Opt.Telemetry?196.f:39.f):B-(Foot?288:356);
        Box(X,Y,Foot?289:276,119,Fade(Ink,.89f));
        Box(X,Y,5,119,Color);
        Text(Wpn.Name,X+18,Y+23,23,White,0,144);
        Text(Wpn.Capacity?FString::Printf(TEXT("%d / %d"),Ammo.Loaded,Ammo.Spare):TEXT("READY"),X+259,Y+23,21,Color,1,95);
        const float Ready=D.Reload>0?1.f-D.Reload/Wpn.Reload:1.f-D.FireWait/Wpn.Interval;
        Bar(X+18,Y+42,240,Ready,Color);
        Text(D.Overload>0?TEXT("OVERLOAD"):D.Jam>0?TEXT("JAMMED"):TEXT("SHIELD"),X+18,Y+64,15,White,0);
        Bar(X+106,Y+62,152,D.Shield*.01f,D.Shield<32?Hot:Mint);
        Text(Pad?Foot?TEXT("RIGHT   GUARD"):TEXT("RIGHT   FLARES"):Foot?TEXT("Z   GUARD"):TEXT("Z   FLARES"),X+18,Y+88,15,D.Counter>0?Gray:White,0,82);
        Bar(X+106,Y+86,152,1.f-D.Counter/CounterPeriod,D.Cover>0?Lemon:Mint);
        const FString Status=Swimming?TEXT("STOWED WHILE SWIMMING"):D.Reload>0?TEXT("RELOADING"):
            Wpn.Capacity && !Ammo.Loaded && !Ammo.Spare?TEXT("EMPTY    /    CHANGE WEAPON"):
            D.Slot==13 && !S.Aim?(Pad?(Foot?TEXT("LT   SCOPE      RT   FIRE"):TEXT("RB   SCOPE      D-PAD LEFT   FIRE")):TEXT("RMB   SCOPE      LMB   FIRE")):
            Pad?TEXT("UP   WHEEL      DOWN   RELOAD"):TEXT("ALT   WHEEL      U   RELOAD");
        Text(Status,X+18,Y+108,13,Gray,0);
        const float Mid=float(Middle.X);
        if (S.Gallery>0 || S.Report>0)
        {
            Box(Mid-163,42,326,57,Plate);
            const FString Time=S.Gallery>0?FString::Printf(TEXT("%.1f s"),S.Gallery):
                S.Cleared==S.Discs.Num()?TEXT("CLEAR"):TEXT("TIME");
            Text(FString::Printf(TEXT("POP RUN    %d / %d    %s"),S.Cleared,S.Discs.Num(),*Time),Mid,70,24,Lemon);
        }
        else if (!Game.Race && !Game.Online && !Swimming && !S.Aim && (!Pad || Foot) && (!Foot || Game.GallerySlot()<0))
        {
            Box(Mid-150,45,300,36,Plate);
            Text(Pad?TEXT("RB     Start target challenge"):TEXT("Y     Start target challenge"),Mid,63,17,White);
        }
        if (D.Warning>0 || D.Jam>0 || D.Overload>0)
        {
            const TCHAR* Warning=D.Jam>0?TEXT("EMP   /   WEAPONS OFFLINE"):D.Overload>0?
                TEXT("SHIELD BREAK"):D.Counter>0?TEXT("MISSILE INBOUND"):Pad?TEXT("MISSILE INBOUND    /    D-PAD RIGHT"):TEXT("MISSILE INBOUND    /    Z   FLARES");
            Box(Mid-203,170,406,36,Plate);
            Text(Warning,Mid,188,20,Hot);
        }
        if (S.Hurt>0) for (float Left:{0.f,W-6}) Box(Left,0,6,B,Fade(Hot,S.Hurt*3.2f));
        const FVector Rel=Game.CamRot.UnrotateVector(D.Aim-Game.CamPos);
        if (Swimming || Rel.X<.1 || D.Slot==22 || D.Slot==23 || (!Foot && D.Slot==27) || D.Slot==28 || D.Slot==29) return;
        const double Pixel=W*.5/FMath::Tan(FMath::DegreesToRadians(Game.CamFov*.5));
        const FVector2D Focus=Middle+FVector2D(Rel.Y,-Rel.Z)*(Pixel/Rel.X);
        if(D.Slot==13 && S.Aim)
        {
            for(int32 I=0;I<4;++I)
            {
                const auto V=Radial(I*UE_DOUBLE_HALF_PI);
                const auto U=FVector2D(-V.Y,V.X);
                Line(Focus+V*24.,Focus+V*157.,Ink,2.5f);
                Line(Focus+V*24.,Focus+V*157.,White,.9f);
                for(int32 J=1;J<=5;++J)
                {
                    auto P=Focus+V*(24.+22.*J);
                    auto Tick=U*(J%2?3.:6.);
                    Line(P-Tick,P+Tick,Ink,3.f);
                    Line(P-Tick,P+Tick,White,1.f);
                }
            }
            if(S.Drivers.IsValidIndex(D.Locked)) {
                const float Range=FVector::Dist(Centre(Game.Racers[Game.ControlSeat()]),Centre(Game.Racers[D.Locked]));
                Box(Focus.X+42,Focus.Y+18,89,29,Fade(Ink,.8f));
                Text(FString::Printf(TEXT("%.0f m"),Range),Focus.X+86,Focus.Y+32,19,White);
            }
        }
        const double Gap=7+D.Kick*9+(S.Aim?0:3);
        const FLinearColor Crosshair=D.Locked!=-1?Lemon:White;
        for (int32 I=0;I<4;++I)
        {
            const auto V=Radial(I*UE_DOUBLE_HALF_PI);
            Line(Focus+V*Gap,Focus+V*(Gap+8),Ink,4);
            Line(Focus+V*Gap,Focus+V*(Gap+8),Crosshair,2);
            if (S.Confirmation>0)
            {
                const auto K=Radial(I*UE_DOUBLE_HALF_PI+.7854);
                Line(Focus+K*7,Focus+K*16,Hot,3);
            }
        }
        Box(Focus.X-1.6,Focus.Y-1.6,3.2f,3.2f,Crosshair);
        if (S.Drivers.IsValidIndex(D.Locked))
        {
            const auto& Target=S.Drivers[D.Locked];
            Bar(Focus.X-35,Focus.Y-33,70,Target.Shield*.01f,Hot);
            if (Wpn.Style==EStyle::Homing) Text(TEXT("LOCK"),Focus.X,Focus.Y+32,15,Lemon);
        }
    }
};
}
}

void FCombat::Draw(FSession& Game,AODHUD& HUD,UCanvas* Canvas)
{
    if (!Canvas || !State || State->Drivers.IsEmpty() || Game.Screen!=EScreen::Drive ||
        Game.Count>0 || Canvas->SizeX<=0 || Canvas->SizeY<=0) return;
    const int32 Seat=Game.ControlSeat();
    if(!State->Drivers.IsValidIndex(Seat)||!Game.Relay.Racing(Seat))return;
    const auto& D=State->Drivers[Seat];
    if(!Showing()&&!Game.Opt.Weapons&&D.Jam<=0&&D.Overload<=0&&D.Warning<=0&&State->Hurt<=0)return;
    Arsenal::UI::FLayer Layer(HUD,Canvas);
    if (bWheel) Layer.Wheel(*State,Seat);
    else Layer.Live(*State,Game);
}
}
