#pragma once
#include "DashShared.h"
namespace OD::Dash {
inline FString AbilityLabel(const FSpec& V,const FState& S,bool Brief=false) {
    const auto& A=V.Ability;
    if(A==TEXT("wheelbase"))return S.Engaged?TEXT("Extend wheelbase"):TEXT("Shorten wheelbase");
    if(A==TEXT("wings"))return S.Engaged?TEXT("Fold wings"):TEXT("Deploy wings");
    if(A==TEXT("vtol")||A==TEXT("gyrojet"))return S.Engaged?TEXT("Fly forward"):TEXT("Hover mode");
    if(A==TEXT("trident"))return S.Engaged?TEXT("Land or float"):TEXT("Flight mode");
    if(V.Body==TEXT("dustbiplane")||V.Body==TEXT("crop"))return S.Engaged?TEXT("Stop spray"):TEXT("Start spray");
    if(A==TEXT("combine"))return S.Engaged?TEXT("Raise header"):TEXT("Start cutting");
    if(A==TEXT("hinge"))return S.Engaged?TEXT("Unlock joint"):TEXT("Lock steering");
    if(A==TEXT("tipper"))return S.Engaged?TEXT("Lower bed"):S.Speed<5?TEXT("Tip load"):TEXT("Slow to tip");
    if(A==TEXT("aerobatic")||A==TEXT("aeroheli"))return S.Engaged?TEXT("Smoke off"):TEXT("Smoke on");
    if(A==TEXT("chute"))return S.Engaged?TEXT("Pack chute"):TEXT("Deploy chute");
    if(A==TEXT("dozer"))return S.Engaged?TEXT("Lower lift"):TEXT("Raise lift");
    if(A==TEXT("sprayer"))return S.Engaged?TEXT("Fold arms"):TEXT("Unfold arms");
    if(A==TEXT("tow"))return S.Engaged?TEXT("Release winch"):TEXT("Winch rear car");
    if(A==TEXT("fan"))return TEXT("Fan grip");
    if(A==TEXT("wingsuit"))return TEXT("Jet thrust");
    if(A==TEXT("quadboat"))return TEXT("Wave jump");
    if(A==TEXT("hydrocar"))return {};
    if(V.Kind==EKind::Amphibian)return S.Engaged?TEXT("Surface"):TEXT("Dive in water");
    if(A==TEXT("jump")||A==TEXT("bike")) {
        if(!Brief&&S.AbilityTime>0)return FString::Printf(TEXT("Jump   %.1f s"),S.AbilityTime);
        return V.Kind==EKind::Bike?TEXT("Bunny hop"):TEXT("Hydraulic jump");
    }
    if(A==TEXT("grapple"))return TEXT("Hold to grapple");
    if(A==TEXT("magnet"))return TEXT("Hold to grip track");
    if(A==TEXT("rocket"))return TEXT("Hold for rocket");
    if(A==TEXT("drift")||V.Body==TEXT("drifttruck"))return TEXT("Hold to slide");
    return {};
}
inline FString SpecialKey(const FSession& G){
    const FKey K=G.Bound(G.OnPad?EKeys::Gamepad_FaceButton_Right:EKeys::F);
    return K==EKeys::Gamepad_FaceButton_Right?FString(TEXT("B")):K.GetDisplayName().ToString().ToUpper();
}
inline void FlightPanel(FPage& D,const FRacer& R,float X,float Y){
    const auto& S=R.S;const auto& V=R.V;
    const bool Dive=V.Kind==EKind::Sub||(V.Kind==EKind::Amphibian&&S.InWater);
    const bool Fly=V.Air()||V.Kind==EKind::Hover||((V.Ability==TEXT("trident")||V.Ability==TEXT("wings"))&&S.Engaged);
    const FString Depth=FString::Printf(TEXT("DEPTH  %.1f m"),FMath::Max(0.,-S.Pos.Z));
    if(!(Dive||Fly))return;
    const auto Up=S.Vel.Z;
    const bool Wheels=V.Kind==EKind::Jet||V.Kind==EKind::Plane;
    const FString State=S.Stalled?TEXT("STALL"):S.InWater&&!Dive?TEXT("AFLOAT"):S.Trim>.54f&&Wheels?TEXT("BRAKE"):
        Wheels&&S.GearDown>.5?TEXT("GEAR"):FString::Printf(TEXT("%+.0f m/s"),Up);
    D.Box(X,Y-40,276,36,Panel);
    D.Text(Dive?Depth:FString::Printf(TEXT("ALT   %.0f m"),S.Pos.Z),X+15,Y-32,20,White,0,137);
    D.Text(State,X+258,Y-32,19,S.Stalled?Hot:Mint,1,97);
}
inline void SpecialPanel(FPage& D,const FSession& G,const FRacer& R,float X,float Y) {
    const auto& V=R.V;const auto& S=R.S;
    const auto Name=AbilityLabel(V,S);
    const bool Fly=V.Air()||V.Kind==EKind::Hover||((V.Ability==TEXT("trident")||V.Ability==TEXT("wings"))&&S.Engaged);
    const bool Dive=V.Kind==EKind::Sub||(V.Kind==EKind::Amphibian&&S.InWater);
    const bool Proa=V.Ability==TEXT("proa");
    if(Proa||V.Ability==TEXT("sail")||V.Ability==TEXT("icesail")) {
        const auto Key=G.Bound(G.OnPad?EKeys::Gamepad_FaceButton_Bottom:EKeys::SpaceBar);
        const FString Hold=Key==EKeys::Gamepad_FaceButton_Bottom?FString(TEXT("A")):Key.GetDisplayName().ToString().ToUpper();
        const float High=Y-(S.Manual?114:76)-(S.Wake>.075f?39.f:0.f);
        if(Proa) {
            const float Target=FMath::Abs(S.Trim)<3?0.f:FMath::Sign(S.Trim);
            const bool Balanced=(S.Lean*Target)>21;
            const FString Side=Target==0?TEXT("CENTRE"):Target<0?G.OnPad?TEXT("LB   LEAN LEFT"):TEXT("LEAN LEFT"):G.OnPad?TEXT("RB   LEAN RIGHT"):TEXT("LEAN RIGHT");
            D.Box(X,High-49,276,46,Dim(Ink,.89f));
            D.Text(Side,X+14,High-40,17,Balanced?Mint:Lemon,0,132);
            D.Text(FString::Printf(TEXT("FOIL  %.0f cm"),80*S.Transition),X+259,High-40,17,White,1,103);
            D.Box(X+14,High-15,245,4,Dim(White,.24));
            D.Box(X+119+Target*103,High-15,35,4,Mint);
            D.Box(X+134+FMath::Clamp(S.Lean/35.f,-1.f,1.f)*117,High-18,5,10,Lemon);
        }
        D.Box(X,High,276,70,Dim(Ink,.89f));D.Box(X,High,4,70,Mint);
        D.Text(FString::Printf(TEXT("SAIL %d%%"),FMath::RoundToInt(S.Deployed*100)),X+14,High+8,19,Mint);
        D.Text(FString::Printf(TEXT("TRIM   %+.0f deg"),S.Trim),X+259,High+8,18,White,1,139);
        D.Bar(X+14,High+31,245,3,S.Deployed,Mint);
        D.Text(Hold+TEXT("    Spill wind"),X+14,High+42,17,Ash,0,245);
        return;
    }
    if(Name.IsEmpty()&&!(V.Kind==EKind::Sub||V.Kind==EKind::Heli||V.Kind==EKind::Hover))return;
    const float Top=Y-41-((S.Manual||Fly||Dive)?40:0);
    const bool Active=S.Engaged||(R.Input.Special&&S.AbilityTime<=0);
    D.Box(X,Top,276,36,Dim(Ink,.88f));D.Box(X,Top,4,36,Active?Mint:Lemon);
    const FString Key=Name.IsEmpty()?G.OnPad?TEXT("LB / RB"):TEXT("Q / E"):SpecialKey(G);
    D.Text(Key,X+14,Top+8,19,Active?Mint:Lemon,0,64);
    D.Text(Name.IsEmpty()?TEXT("Lower / raise"):Name,X+259,Top+8,18,White,1,181);
}
}
