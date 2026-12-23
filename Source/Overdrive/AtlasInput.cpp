#include "Navigation.h"
#include "Session.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
namespace OD {
void FNavigation::AimView(int Row) {
    if(!Spots.IsValidIndex(Row)||(FocusRow==Row&&FocusCategory==Category))return;
    Center=FVector2D(Spots[Row].P);
    FocusRow=Row;FocusCategory=Category;Pointed=-1;
    Reticle=Drag=false;
}
namespace {
bool Locate(const FSession& G,FVector2D XY,FMapSpot& Spot) {
    // Cast down onto the uppermost deck or roof. Keep all wheels on the
    // same surface, and reject the edges of cliffs, rails and solid scenery.
    const auto Hit=G.Island.PickSurface(FVector(XY,2000),FVector::DownVector,2160.f);
    if(!Hit.Hit||Hit.Normal.Z<.83)return false;
    const auto& Own=G.Me().V;
    const bool Water=Hit.Surface==ESurface::Water;
    const bool Seaplane=Own.Ability==TEXT("seaplane");
    const bool Change=Water?(!Own.Sea()&&Own.Kind!=EKind::Amphibian&&!Seaplane&&Own.Kind!=EKind::Hover):Own.Sea();
    const auto& Car=Change?G.Fleet[G.Id(Water?TEXT("surge"):TEXT("apex"))]:Own;
    const float Radius=FMath::Max(.5f,Car.Width*.51f);
    if(Water&&G.Island.Terrain(XY.X,XY.Y)>-1.4f)return false;
    FVector Heading=G.Me().S.Rot.GetForwardVector().GetSafeNormal2D();
    if(Heading.IsNearlyZero())Heading=FVector::ForwardVector;
    if(!Water&&Hit.Tangent.SizeSquared2D()>.1&&FMath::Abs(Hit.Tangent.Z)<.5) {
        const auto& Tangent=Hit.Tangent;
        Heading=(Heading|Tangent)<0.?-Tangent:Tangent;
    }
    const FQuat Facing=FRotationMatrix::MakeFromXZ(Heading,Hit.Normal).ToQuat();
    const FVector Base=Hit.Point+Hit.Normal*(Water?.47:.17);
    for(int Axle=-1;Axle<=1;++Axle){
        FVector P=Base+Facing.GetForwardVector()*(Car.Length*.39*Axle);
        FVector Vel=FVector::ZeroVector;
        if(G.Island.Resolve(P,Vel,Radius,FMath::Max(.9f,Car.Height)))return false;
        for(int Side:{-1,1}) {
            FVector Wheel=P+Facing.GetRightVector()*(Side*Radius*.86);
            if(Water) {
                if(G.Island.Terrain(Wheel.X,Wheel.Y)>-.56f)return false;
            } else {
                const auto Test=G.Island.Probe(Wheel+FVector::UpVector*.92,FVector::DownVector,2.15f);
                if(!Test.Hit||Test.Surface==ESurface::Water||Test.Normal.Z<.77||FMath::Abs(Test.Point.Z+.17-Wheel.Z)>.46)return false;
            }
        }
    }
    Spot={G.Island.DistrictName(XY.X,XY.Y),Base,Facing,-1,Water};
    return true;
}
}
bool FNavigation::Plot(FSession& Game,const FVector2D& World,bool GoThere) {
    if(Game.Race)return false;
    if(!GoThere) {
        const auto Hit=Game.Island.PickSurface(FVector(World,2000),FVector::DownVector,2160.f);
        Select(Game,{TEXT("Custom pin"),Hit.Hit?Hit.Point:FVector(World,0.),FQuat::Identity});
        Game.Tone(580,.07f);
        return true;
    }
    FMapSpot Place;
    bool Clear=Locate(Game,World,Place);
    for(int Ring=1;Ring<=5&&!Clear;++Ring)for(int Step=0;Step<8&&!Clear;++Step) {
        const double A=Step*UE_PI*.25+Ring*.32;
        Clear=Locate(Game,World+FVector2D(FMath::Cos(A),FMath::Sin(A))*(Ring*4.),Place);
    }
    if(!Clear){Game.Notify(TEXT("No clear landing here   /   Choose open ground"));return false;}
    const auto& V=Game.Me().V;
    if(Place.Harbor&&!V.Sea()&&V.Kind!=EKind::Amphibian&&V.Ability!=TEXT("seaplane")&&V.Kind!=EKind::Hover)Game.Choose(Game.Id(TEXT("surge")));
    if(!Place.Harbor&&V.Sea())Game.Choose(Game.Id(TEXT("apex")));
    Game.Warp(Place.P,Place.Q);
    Game.Menu(EScreen::Drive);Game.Notify(Place.Name);
    return true;
}
bool FSession::MapKeys() {
    if(!Nav)return false;
    auto& N=*Nav;
    N.AimView(Cursor);
    auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
    auto Held=[&](FKey K){return PC->IsInputKeyDown(K);};
    if(Press(EKeys::Home)||Press(EKeys::Gamepad_LeftThumbstick)) {
        N.Center=FVector2D(PlayerPosition());N.Zoom=FMath::Max(1,N.Zoom);
        N.Reticle=true;N.Pointed=-1;return true;
    }
    if(Press(EKeys::Q)||Press(EKeys::E)||Press(EKeys::Gamepad_FaceButton_Top)) {
        N.Zoom=(N.Zoom+(Press(EKeys::Q)?3:1))%4;
        if(!N.Reticle&&N.Spots.IsValidIndex(Cursor))N.Center=FVector2D(N.Spots[Cursor].P);
        return true;
    }
    if(Press(EKeys::Delete)||Press(EKeys::Gamepad_RightThumbstick)) {
        N.Active=false;N.Line.Reset();Notify(TEXT("Waypoint cleared"));return true;
    }
    if((Press(EKeys::F)||Press(EKeys::Gamepad_FaceButton_Left))&&N.Spots.IsValidIndex(Cursor)) {
        N.Select(*this,N.Spots[Cursor]);Menu(EScreen::Drive);Notify(N.Name);return true;
    }
    if(N.Scale<=0)return false;
    const FVector2D Stick(PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX),-PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY));
    const bool SetPin=Press(EKeys::Gamepad_RightTrigger),Fast=Press(EKeys::Gamepad_LeftTrigger);
    float X=0,Y=0;
    const bool Mouse=PC->GetMousePosition(X,Y);
    FVector2D Pixel=FVector2D(X,Y)-N.ScreenPos;
    const bool Moved=Mouse&&!Pointer.Equals(FVector2D(X,Y),1.);
    if(Moved||Press(EKeys::LeftMouseButton)||Press(EKeys::MiddleMouseButton))N.Reticle=false;
    if(Stick.SizeSquared()>.05||SetPin||Fast) {
        N.Reticle=true;N.Drag=false;
        if(!N.Zoom)N.Zoom=1;
        if(Stick.SizeSquared()>.05)N.Center+=Stick*(Delta*N.Size.Y*.7/N.Scale);
    }
    N.PointerIn=Mouse&&Pixel.X>=0&&Pixel.Y>=0&&Pixel.X<N.Size.X&&Pixel.Y<N.Size.Y;
    if(N.PointerIn&&Press(EKeys::MiddleMouseButton)){N.Grab=Pixel;N.Drag=true;}
    if(N.Drag&&Mouse&&Held(EKeys::MiddleMouseButton)) {
        N.Center+=(N.Grab-Pixel)/N.Scale;N.Grab=Pixel;
        Pointer=FVector2D(X,Y);return true;
    }
    N.Drag=false;N.Pointed=-1;
    if(!N.Reticle&&!N.PointerIn)return false;
    N.Aim=N.Reticle?N.Center:N.FromMap(Pixel);
    const int Wheel=Press(EKeys::MouseScrollUp)-Press(EKeys::MouseScrollDown);
    if(N.PointerIn&&Wheel){
        const double Old=N.Magnification();
        N.Zoom=FMath::Clamp(N.Zoom+Wheel,0,3);
        N.Center=N.Aim-(Pixel-N.Size*.5)*(Old/(N.Scale*N.Magnification()));
        return true;
    }
    double Range=16.;
    for(int I=0;I<N.Spots.Num();++I) {
        const double Offset=(FVector2D(N.Spots[I].P)-N.Aim).Size()*N.Scale;
        if(Offset<Range){Range=Offset;N.Pointed=I;}
    }
    if(SetPin||Fast||(N.PointerIn&&Press(EKeys::LeftMouseButton))) {
        const bool Travel=Fast||Held(EKeys::LeftShift)||Held(EKeys::RightShift);
        if(!Travel&&N.Pointed>=0) {
            // Cycle stacked starts on successive clicks without moving the map.
            int Pick=N.Pointed;
            if(N.Spots.IsValidIndex(Cursor)&&FVector::Dist2D(N.Spots[Cursor].P,N.Spots[Pick].P)*N.Scale<6.)
                for(int I=1;I<=N.Spots.Num();++I) {
                    const int Next=(I+Cursor)%N.Spots.Num();
                    if(FVector::Dist2D(N.Spots[Next].P,N.Spots[Pick].P)*N.Scale<6.){Pick=Next;break;}
                }
            Cursor=N.FocusRow=N.Pointed=Pick;Tone(410,.06);
            if(SetPin)N.Select(*this,N.Spots[Pick]);
        } else N.Plot(*this,N.Aim,Travel);
        return true;
    }
    return false;
}
}
