#include "Foot.h"
#include "UObject/WeakObjectPtr.h"
#include "DashShared.h"

namespace OD
{
void FFoot::Draw(FSession& Game,AODHUD& HUD,UCanvas* Canvas)
{
    if (!Active || !Canvas || Game.Screen!=EScreen::Drive) return;
    using namespace Dash;
    FPage D(HUD,Canvas);
    auto& R=Game.Me();
    auto Key=[&](FKey K){return Game.Bound(K).GetDisplayName(true).ToString().ToUpper();};
    const bool Near=CanEnter(R);
    const FVector Delta=R.S.Pos-Pos;
    const float Range=float(Delta.Size());
    const FString Button=Pad?TEXT("HOLD LS"):Key(EKeys::J);
    const FString Prompt=Near?Button+TEXT("    ENTER"):FString::Printf(TEXT("%.0f m"),Range);
    const float X=D.W-334, Y=D.Ht-158;
    if(Game.Opt.Telemetry) {
    D.Box(X,Y,289,117,Panel);
    D.Box(X,Y,5,117,Near?Lemon:Mint);
    D.Text(R.V.Name.ToUpper(),X+19,Y+14,22,White,0,188);
    D.Text(Prompt,X+272,Y+15,18,Near?Lemon:Ash,1,Near?91:60);
    const TCHAR* Mode=Swimming?TEXT("SWIMMING"):!Grounded?TEXT("AIRBORNE"):Crouch>.5?
        TEXT("CROUCH"):Sprint?TEXT("SPRINT"):Stride>.69f?TEXT("RUNNING"):TEXT("ON FOOT");
    D.Text(Mode,X+19,Y+51,18,Mint);
    D.Text(FString::Printf(TEXT("%.1f m/s"),Vel.Size2D()),X+272,Y+51,18,White,1);
    D.Bar(X+19,Y+88,253,7,Stamina,Tired?Hot:Mint);
    } else if(Near||Tired) {
        D.Box(D.W-188,D.Ht-64,164,37,Dim(Ink,.6f));
        D.Text(Near?Prompt:FString(TEXT("REST")),D.W-106,D.Ht-56,20,Near?White:Hot,.5,145);
    }
    if (!Near && !Hands.Aim)
    {
        // The chevron follows the parked vehicle around the camera heading.
        const FVector Local=FRotator(0,Heading,0).UnrotateVector(Delta).GetSafeNormal2D();
        const FVector2D Direction(Local.Y,-Local.X), Across(-Direction.Y,Direction.X);
        const FVector2D Center(D.W*.5,D.Ht*.5);
        const FVector2D Tip=Center+Direction*235.;
        for (int Sign:{-1,1})
        {
            const FVector2D Tail=Tip-Direction*14.+Across*(Sign*8.);
            D.Line(Tail.X,Tail.Y,Tip.X,Tip.Y,Ink,7);
            D.Line(Tail.X,Tail.Y,Tip.X,Tip.Y,Lemon,3);
        }
    }
    if(!Game.Opt.Telemetry)return;
    FString Help=Pad?TEXT("LS   Move      X   Sprint      A   Jump      RS   Crouch"):
        Key(EKeys::LeftShift)+TEXT("   Sprint      ")+Key(EKeys::SpaceBar)+TEXT("   Jump      ")+
        Key(EKeys::LeftControl)+TEXT("   Crouch      ")+Key(EKeys::R)+TEXT("   Return");
    if (Hands.Slot>=0 && !Swimming)
    {
        Help=Pad?TEXT("LT   Aim      RT   Fire      X   Sprint      RS   Crouch"):
            TEXT("RMB   Aim      LMB   Fire      ")+Key(EKeys::LeftShift)+TEXT("   Sprint      ")+
            Key(EKeys::LeftControl)+TEXT("   Crouch");
    }
    D.Box(D.W*.5f-262,D.Ht-79,524,38,Dim(Ink,.82));
    D.Text(Help,D.W*.5f,D.Ht-70,17,White,.5f,499);
}
}
