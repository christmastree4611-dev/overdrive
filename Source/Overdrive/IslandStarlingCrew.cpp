#include "IslandStarlingPrivate.h"
#include "IslandBelvedere.h"

namespace OD::Aurora::Starling
{
void FVenue::Mechanics()
{
    if(!City.Owner) return;
    using R=FPitRig;
    City.Detail=23;
    City.PropKey=R::Outline;
    for(double S:{-1.,1.})
    {
        const FVector A(S*5.93,-2.35,.16),B(S*5.93,5.23,.16);
        City.Stripe(A,B,.22,Cyan,EMat::Lamp);
        City.Stripe(B,B-East*(S*5.99),.22,Cyan,EMat::Lamp);
        const FVector C(S*3.81,-1.7,.16);
        City.Stripe(C,C+South*3.37,.29,Mint,EMat::Lamp);
        City.Stripe(C,C-East*(S*1.64),.28,Mint,EMat::Lamp);
    }
    City.PropKey=R::Guide;
    for(int32 I=0;I<3;++I)
    {
        const FVector Q(-9.3+I*2.1,-6.65+I*1.95,.162);
        City.Stripe(Q-East*1.44,Q,.42,Mint,EMat::Lamp);
        City.Stripe(Q-South*1.44,Q,.42,Mint,EMat::Lamp);
    }
    for(int32 ID=R::Hold;ID<=R::Release;++ID)
    {
        City.PropKey=ID;
        const bool Green=ID==R::Release;
        const FColor Hue=Green?Mint:Red;
        const FVector Board(5.71,.12,4.98);
        City.Pole(Board+South*7.41,Board,.121,.112,Silver,6,EMat::Metal);
        City.Box(Board,FVector(.42,4.14,1.61),Ink,EMat::Metal);
        City.Text(Board-East*.26,-East,Green?TEXT("GO"):TEXT("HOLD"),.93,Hue);
        for(double S:{-1.,1.})
        {
            const FVector Point=Board+South*(S*1.74);
            City.Pole(Point-East*.23,Point-East*.29,.17,.17,Hue,12,EMat::Lamp);
            City.Pole(Point-East*.29,Point-East*.31,.17,0.,Hue,12,EMat::Lamp);
        }
    }
    for(int32 J=0;J<2;++J)
    {
        City.PropKey=R::Jack+J;
        const double S=J?1.:-1.;
        const FVector Foot=East*S,Stem=Foot*1.01+Up(.21),Lever=Foot*1.74+Up(1.04);
        City.Box(Foot*.36+Up(.041),FVector(1.44,.33,.051),Halo,EMat::Metal);
        City.Box(Foot*.81+Up(.124),FVector(.49,.362,.139),Red,EMat::Metal);
        City.Pole(Stem,Lever,.063,.048,Silver,6,EMat::Metal);
        City.Pole(Lever-South*.31,Lever+South*.31,.057,.057,Ink,6);
        for(double D:{-1.,1.})
        {
            const FVector Q=Foot*.86+Up(.122)+South*(D*.22);
            City.Pole(Q,Q+South*(D*.08),.113,.113,Ink,7,EMat::Rubber);
            City.Box(Q+Up(.09),FVector(.43,.08,.14),Red);
        }
        City.PropKey=R::Pad+J;
        const FVector Pad=-Foot*.206;
        City.Pole(Pad-Up(.052),Pad+Up(.071),.083,.078,Silver,8,EMat::Metal);
        City.Box(Pad+Up(.078),FVector(.24,.332,.029),Ink,EMat::Rubber);
    }
    for(int32 K=0;K<4;++K)
    {
        const double S=K%2?1.:-1.,Side=K<2?1.:-1.;
        const FVector F=South*(-S),Away=East*Side;
        City.PropKey=R::Upper+K;
        // The mechanic kneels outside the tyre, reaching in with both
        // gloved hands. Legs trail away from the moving spare wheel.
        const FVector Hip=Up(.52)-F*.49+Away*.15,Chest=Hip+Up(.33)+F*.19;
        const FVector Head=Chest+Up(.21)+F*.083;
        const FColor Suit=K<2?Blue:Navy;
        City.Pole(Hip-Up(.21),Chest,.17,.208,Suit,7);
        City.Pole(Chest-Up(.13)-F*.071,Chest-Up(.075)-F*.037,.208,.211,Halo,7);
        City.Pole(Chest-Up(.041),Head-Up(.107),.149,.111,Ink,9);
        City.Pole(Head-Up(.142),Head-Up(.088),.114,.152,White,13,EMat::Gloss);
        City.Pole(Head-Up(.088),Head+Up(.047),.152,.158,White,13,EMat::Gloss);
        City.Pole(Head+Up(.047),Head+Up(.076),.158,.147,Suit,13,EMat::Gloss);
        City.Pole(Head+Up(.076),Head+Up(.124),.147,.117,White,13,EMat::Gloss);
        City.Pole(Head+Up(.124),Head+Up(.157),.117,.058,White,13,EMat::Gloss);
        City.Pole(Head+Up(.157),Head+Up(.165),.058,0.,White,13,EMat::Gloss);
        for(int32 J=-4;J<4;++J)
        {
            const auto Visor=[&](double T)
            {
                return Head+F*(.181*FMath::Cos(T))+Right(F)*(.164*FMath::Sin(T));
            };
            const FVector A=Visor(J*.31),B=Visor((J+1)*.31);
            City.Quad(A-Up(.046),B-Up(.046),B+Up(.049),A+Up(.049),Ink,EMat::Glass);
            City.Quad(A+Up(.049),B+Up(.049),B+Up(.061),A+Up(.061),Halo,EMat::Gloss);
        }
        const FVector Tool=Up(.354)+F*.113;
        City.Pole(Tool-F*.22,Tool+F*.23,.072,.066,Silver,8,EMat::Metal);
        City.Box(Tool-Up(.071),FVector(.135,.18,.19),Halo);
        for(double D:{-1.,1.})
        {
            const FVector W=Away*D;
            City.Pole(Head+W*.139,Head+W*.169,.053,.05,Ink,9);
            City.Pole(Head+W*.169,Head+W*.172,.045,0.,Red,9,EMat::Gloss);
            City.PropKey=R::Crew+K;
            const FVector Knee=Hip+W*.16+F*(D>0.?.263:.144)-Up(D>0.?.223:.409);
            const FVector Boot=Knee-F*(D>0.?-.035:.42)+Up(.084-Knee.Z);
            City.Pole(Hip+W*.11,Knee,.119,.093,Suit,6);
            City.Pole(Knee,Boot,.094,.065,Navy,6);
            City.Box(Boot,FVector(.155,.28,.135),Ink);
            City.Box(Boot-Up(.056),FVector(.161,.285,.025),Silver);
            City.PropKey=R::Upper+K;
            const FVector Shoulder=Chest+W*.159-Up(.02);
            const FVector Elbow=Shoulder+F*.11+W*.066-Up(.271);
            const FVector Hand=Tool+W*.086-F*.082-Up(.026);
            City.Pole(Shoulder,Elbow,.081,.063,Suit,6);
            City.Pole(FMath::Lerp(Shoulder,Elbow,.37),FMath::Lerp(Shoulder,Elbow,.5),.084,.082,White,6);
            City.Pole(Elbow,Hand,.067,.052,Suit,6);
            City.Box(Hand,FVector(.091,.106,.105),White);
        }
    }
    City.PropKey=R::Boom;
    const FVector Root(2.89,8.1,6.46),Tip(-1.87,1.84,5.71);
    City.Pole(Root,Tip,.116,.071,Halo,6,EMat::Metal);
    City.Pole(Root+Up(.41),Tip+Up(.036),.043,.035,Ink,5);
    City.Pole(Tip,Tip-Up(1.21),.04,.04,Ink,5);
    City.Box(Tip-Up(1.33),FVector(.31,.23,.35),Red,EMat::Metal);
    City.PropKey=0;
    City.Detail=0;
}
}

namespace OD
{
void FIsland::ShowPits(int32 Slot,float Approach,float Service,const FSpec* Spec,const FState* Driver)
{
    if(!Data) return;
    using R=Aurora::FPitRig;
    auto& Rig=Data->PitRig;
    const bool Assigned=Slot>=0&&Slot<FStarling::Count;
    const FVector Shift=Driver&&Driver->Pos.X>5500.?FBelvedere::Shift():FVector::ZeroVector;
    // After the short green release the service signal returns to zero,
    // even while the driver is still within the limited section.
    const bool Beyond=Assigned&&Driver&&Service<=0.f&&Driver->Pos.X>FStarling::Box(Slot).X+Shift.X+6.5
                      &&FMath::Abs(Driver->Pos.Y-FStarling::FastY-Shift.Y)<54.;
    const bool Enabled=Assigned&&!Beyond;
    if(!Rig.Active&&!Enabled) return;
    Rig.Active=Enabled;
    const auto Set=[&](int32 Part,bool Visible,FVector P,FQuat Rotation=FQuat::Identity)
    {
        UProceduralMeshComponent* Mesh=Rig.Mesh[Part].Get();
        if(!Mesh) return;
        if(Visible) Mesh->SetWorldLocationAndRotation(P*100.,Rotation);
        if(Visible!=Mesh->IsVisible()) Mesh->SetVisibility(Visible);
    };
    if(!Enabled)
    {
        for(int32 I=0;I<R::Count;++I) Set(I,false,FVector::ZeroVector);
        return;
    }
    const FVector B=FStarling::Box(Slot)+Shift;
    const bool Released=Service>=.9999f;
    const bool Working=Service>0.f&&!Released;
    Set(R::Outline,true,B);
    Set(R::Guide,Approach>.02f&&!Working&&!Released,B);
    Set(R::Hold,Approach>.43f&&!Released,B);
    Set(R::Release,Released,B);
    const auto Stroke=[&](double In,double Full,double Out,double Retracted)
    {
        return Aurora::Ramp(In,Full,Service)-Aurora::Ramp(Out,Retracted,Service);
    };
    const FVector Center=Driver?Driver->Pos:B;
    const FQuat Heading=Driver?Driver->Rot.GetForwardVector().GetSafeNormal2D().ToOrientationQuat():FQuat::Identity;
    const FVector F=Heading.GetForwardVector(),Right=Heading.GetRightVector();
    const double Width=Spec?Spec->Width:1.96,Base=Spec?Spec->Wheelbase:2.72;
    const double Radius=Spec?Spec->WheelRadius:.34,Nose=(Spec?Spec->Length:4.71)*.5;
    Set(R::Boom,Working,B+FVector(0.,0.,1.07*(1.-Stroke(.01,.31,.7,.99))));
    const double Raised=Stroke(.2,.29,.76,.82);
    for(int32 J=0;J<2;++J)
    {
        const FVector Trolley=Center+F*((J?1.:-1.)*(Nose+1.77-1.84*Stroke(.01,.19,.829,.96)));
        Set(R::Jack+J,Working,Trolley,Heading);
        Set(R::Pad+J,Working,Trolley+FVector(0.,0.,.12*Raised),Heading);
    }
    for(int32 K=0;K<4;++K)
    {
        const double Side=K%2?1.:-1.,Axle=K<2?1.:-1.;
        const double Lateral=Width*.5;
        const FVector Contact=Center+F*(Axle*Base*.5);
        const double Reach=Stroke(.03,.28,.77,.98);
        const double Work=FMath::Sin(Service*51.)*Stroke(.25,.32,.65,.76);
        const FVector Knee=Contact+Right*(Side*(Lateral+2.37-2.072*Reach));
        const double ToolHeight=FMath::Clamp(Radius+.094*Raised-.354,-.079,.19);
        const double Clear=Stroke(.307,.398,.588,.694);
        const FVector Torso=Knee+Right*(Side*(.018*Work+.458*Clear))+FVector(0.,0.,ToolHeight);
        Set(R::Crew+K,Working,Knee+Right*(Side*.391*Clear),Heading);
        Set(R::Upper+K,Working,Torso,Heading);
    }
}
}
