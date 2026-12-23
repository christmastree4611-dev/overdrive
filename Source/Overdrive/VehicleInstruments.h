#pragma once

#include "DriveTypes.h"
#include "VehicleGeometry.h"
#include "VehicleAttitude.h"
#include "VehicleLoadPanel.h"
#include "VehicleSplitPanel.h"

namespace OD::Coachwork {
// A single unlit section. Topology stays fixed during updates to the digital
// segments and the moving horizon. No HUD font is required.
struct FReadout
{
    enum class ESignal : uint8 { Speed, Gear, Height, Rev, Boost, Wear, Deploy };
    struct FBit
    {
        int32 Vertex;
        ESignal Signal;
        int Position,Number;
        FColor On;
    };
    TArray<FBit> Bits;
    TArray<FColor> Colors;
    TArray<P> Vertices;
    Attitude::FLevel AttitudeLevel;
    FLoadPanel LoadPanel;
    FStintStrip Stint;
    FSplitPanel Timer;
    bool Endurance=false;
    int32 SplitDelta=MAX_int32;
    bool Telescopic=false,Sailing=false,Hydrofoil=false,TrackCar=false;
    double Slide=0.;
    void Configure(const FSpec& Spec)
    {
        Telescopic=Spec.Ability==TEXT("wheelbase");
        Sailing=Spec.Ability==TEXT("sail")||Spec.Ability==TEXT("proa");
        Hydrofoil=Spec.Ability==TEXT("foil")||Spec.Ability==TEXT("proa");
        if (Spec.Kind==EKind::Car)
        {
            static const FName Divisions[]={TEXT("Supercar"),TEXT("Hypercar"),TEXT("Formula"),
                TEXT("Touring"),TEXT("Stock"),TEXT("Drift"),TEXT("Rally"),TEXT("Kart")};
            for (const FName Division:Divisions) if (Spec.RaceClass==Division) {TrackCar=true;break;}
        }
    }
    FColor Idle=FFinish(26,41,51).Color;
    int LastSpeed=-1,LastGear=-16,LastHeight=-1,LastRev=-1,LastBoost=-1,LastDamage=-1,LastGearDown=-1;
    void Layout(FMesh& M,double Size,EKind Kind,bool Vintage=false,bool NavigationDials=false,bool SplitDisplay=false)
    {
        const bool Air=Kind==EKind::Plane||Kind==EKind::Jet||Kind==EKind::Heli||Kind==EKind::Glider;
        const bool Sea=Kind==EKind::Boat||Kind==EKind::Sub;
        const FFinish Ink(189,216,234,EMat::Unlit),BrightText(229,245,251,EMat::Unlit);
        const FFinish Cool(39,218,237,EMat::Unlit),Shift(208,246,71,EMat::Unlit);
        const FFinish Critical(253,49,32,EMat::Unlit),Warm(254,172,31,EMat::Unlit);
        double Depth=0.;
        auto Point=[&](double Right,double Down){return P(Depth*Size,(Right-200.)*.001*Size,(77.-Down)*.001*Size);};
        auto Mark=[&](double Left,double Top,double Width,double Height,FFinish Color,double Lean=0.)
        {
            // Labels can be smaller than the area threshold for a general
            // body panel. Their orientation is fixed, so emit a planar quad.
            auto& Buffer=M.Sections.FindOrAdd(EMat::Unlit);
            const int32 Start=FMesh::Point(Buffer,Point(Left+Lean,Top),-X,Color.Color);
            FMesh::Point(Buffer,Point(Left+Width+Lean,Top),-X,Color.Color);
            FMesh::Point(Buffer,Point(Left+Width,Top+Height),-X,Color.Color);
            FMesh::Point(Buffer,Point(Left,Top+Height),-X,Color.Color);
            FMesh::Indices(Buffer,Start,Start+1,Start+2,-X);
            FMesh::Indices(Buffer,Start,Start+2,Start+3,-X);
        };
        auto Active=[&](double Left,double Top,double Width,double Height,FFinish Color,ESignal Signal,int Place,int Number,double Lean=0.)
        {
            Mark(Left,Top,Width,Height,Color,Lean);
            const int32 First=M.Sections.FindChecked(EMat::Unlit).ProcVertexBuffer.Num()-4;
            Bits.Add({First,Signal,Place,Number,Color.Color});
        };
        // Compact four-by-five block type, in rows from top to bottom.
        auto Glyph=[](TCHAR C)->uint32
        {
            switch (C)
            {
                case 'A': return 0x699f9;
                case 'B': return 0xe9e9e;
                case 'C': return 0x78887;
                case 'D': return 0xe999e;
                case 'E': return 0xf8e8f;
                case 'F': return 0xf8e88;
                case 'G': return 0x78b97;
                case 'H': return 0x99f99;
                case 'I': return 0xe444e;
                case 'K': return 0x9aca9;
                case 'L': return 0x8888f;
                case 'M': return 0x9ff99;
                case 'O': return 0x69996;
                case 'P': return 0xe9e88;
                case 'R': return 0xe9ea9;
                case 'S': return 0x78e1e;
                case 'T': return 0xf4444;
                case 'V': return 0x99996;
                case 'W': return 0x99ff9;
                case 'Y': return 0x99644;
                case '%': return 0x91249;
                case '/': return 0x11248;
                default: return 0;
            }
        };
        auto Label=[&](const TCHAR* Word,double At,double Row,double Dot,FFinish InkColor)
        {
            for (;*Word;Word++,At+=Dot*5.435)
            {
                const uint32 Id=Glyph(*Word);
                for (int Bit=0;Bit<20;Bit++) if (Id&(1u<<(19-Bit)))
                    Mark(At+Dot*(Bit%4),Row+Dot*(Bit/4),Dot*1.024,Dot*1.024,InkColor);
            }
        };
        auto Digit=[&](double At,double Top,double Factor,ESignal Signal,int Place,FFinish InkColor)
        {
            constexpr double Bars[7][4]={{5,0,26,6},{30,5,6,24},{30,34,6,24},{5,57,26,6},
                {0,34,6,24},{0,5,6,24},{5,28.5,26,6}};
            for (int J=0;J<7;J++)
            {
                const auto& Bar=Bars[J];
                const double Slant=(63.-Bar[1]-Bar[3])*.055;
                Active(At+Factor*(Bar[0]+Slant),Top+Factor*Bar[1],Factor*Bar[2],Factor*Bar[3],InkColor,
                    Signal,Place,J,Factor*Bar[3]*.055);
            }
        };
        if (Vintage)
        {
            // Illuminated number drums and a separate small gear window. The
            // mechanical needles are independent of this lower-frequency panel.
            const FFinish AmberText(255,220,156,EMat::Unlit),DialInk(46,29,21,EMat::Unlit);
            const FFinish Strip(29,21,18,EMat::Unlit),Marker(218,182,113,EMat::Unlit);
            Idle=FFinish(44,33,22).Color;
            Label(TEXT("KM/H"),181,42,1.833,DialInk);
            Label(TEXT("RPM"),-86,61,2.174,DialInk);
            Label(TEXT("BST"),455,61,2.174,DialInk);
            auto Window=[&](double Left,double Top,double Width,double Height)
            {
                Depth=.0032;
                Mark(Left,Top,Width,Height,Marker);
                Depth=.0015;
                Mark(Left+2.,Top+2.,Width-4.,Height-4.,Strip);
                Depth=0.;
            };
            Window(141,116,118,46);
            for (int I=0;I<4;I++)
            {
                Digit(147.+I*27.,122.,.531,ESignal::Speed,3-I,AmberText);
                if (I!=3) Mark(171+I*27.,121.,1.2,36.,DialInk);
            }
            Window(-98,123,56,37);
            Digit(-92.,128.,.409,ESignal::Gear,1,AmberText);
            Digit(-72.,128.,.409,ESignal::Gear,0,AmberText);
            Window(439,128,62,29);
            for (int I=0;I<5;I++)
                Active(444.+I*11.,134.,8.,17.,I<2?Critical:Warm,ESignal::Wear,I,0);
        }
        else
        {
            Mark(6,33,389,1.41,Ink);
            Mark(231,41,1.69,72,Ink);
            for (int I=0;I<24;I++)
            {
                const double Thickness=8.+I*.479;
                Active(9.+16.*I,29.-Thickness,13.,Thickness,I<15?Cool:I<19?Shift:I<22?Warm:Critical,ESignal::Rev,I,0,3.4);
            }
            for (int I=0;I<4;I++) Digit(9.+I*41.,44,1.,ESignal::Speed,3-I,BrightText);
            Label(TEXT("KM/H"),176,87,2.446,Ink);
            if (Air||Sea)
            {
                const TCHAR* Unit=Hydrofoil?TEXT("FOIL %"):Sailing?TEXT("SAIL %"):Sea?TEXT("SEA M"):TEXT("ALT M");
                Label(Unit,281,44,2.15,Cool);
                for (int I=0;I<4;I++) Digit(262+I*28.,64,.623,ESignal::Height,3-I,BrightText);
            }
            else
            {
                if (Kind==EKind::Car||Kind==EKind::Amphibian||Kind==EKind::Bike) Stint.Build(M,Size);
                if (Telescopic)
                {
                    // The electric driveline has a single ratio. Show the
                    // current wheelbase in centimetres as the frame slides.
                    Label(TEXT("WB CM"),246,48,2.447,Cool);
                    for (int I=0;I<3;I++) Digit(244+I*24.,69,.532,ESignal::Gear,2-I,Shift);
                }
                else
                {
                    Label(TEXT("GEAR"),248,48,2.311,Cool);
                    Digit(252,66,.669,ESignal::Gear,1,Shift);
                    Digit(281,66,.669,ESignal::Gear,0,Shift);
                }
                Mark(329,41,1.693,72,Ink);
                Label(TEXT("SYS"),343,48,2.407,Ink);
                for (int I=0;I<5;I++)
                    Active(342+I*9.7,71,7.299,30.,I<2?Critical:I<3?Warm:Cool,ESignal::Wear,I,0);
            }
            for (int I=0;I<19;I++)
                Active(13.+I*17.847,125,15.,12.,I>15?Shift:Cool,ESignal::Boost,I,0,-2.1);
            if (Air) Active(361,125,25,12,Shift,ESignal::Deploy,0,0,-2.1);
            else Label(TEXT("BST"),358,125,2.028,Ink);
        }
        if (NavigationDials) AttitudeLevel.Build(M,Size,Air);
        LoadPanel.Build(M);
        if ((TrackCar||SplitDisplay)&&!Vintage&&!NavigationDials)
            Timer.Build(M,Size,!SplitDisplay,LoadPanel.Center,LoadPanel.Size);
        const auto& Buffer=M.Sections.FindChecked(EMat::Unlit).ProcVertexBuffer;
        Colors.Reset(Buffer.Num());
        Vertices.Reset(Buffer.Num());
        for (const auto& V:Buffer){Colors.Add(V.Color);Vertices.Add(V.Position);}
    }
    bool Display(const FState& S,double Limit)
    {
        const bool HorizonMoved=AttitudeLevel.Update(Vertices,S.Rot);
        const bool ContactsChanged=LoadPanel.Update(Colors,Vertices,S,Endurance);
        const bool TyresChanged=Stint.Update(Colors,Vertices,S.Tyres,Endurance);
        const bool SplitChanged=Timer.Update(Colors,Vertices,SplitDelta);
        const int Speed=FMath::Clamp(FMath::RoundToInt(S.Vel.Size()*3.6),0,9999);
        const int Height=Hydrofoil?FMath::RoundToInt(100.*Sat(Sailing?S.Transition:S.Trim)):
            Sailing?FMath::RoundToInt(100.*Sat(S.Deployed)):FMath::Clamp(FMath::RoundToInt(FMath::Abs(S.Pos.Z)),0,9999);
        const int Rev=FMath::RoundToInt(Sat(Sailing?S.Deployed:S.Rpm/FMath::Max(1.,Limit))*24.);
        const int Charge=FMath::RoundToInt(Sat(S.Boost)*19.);
        const int Health=FMath::RoundToInt(Sat(1.-S.Damage)*5.);
        const int Shift=Telescopic?FMath::RoundToInt(290.-200.*Slide):S.Gear;
        const int Wheels=S.GearDown>.71f?1:0;
        if (LastSpeed==Speed&&LastHeight==Height&&LastRev==Rev&&LastBoost==Charge&&
            LastDamage==Health&&LastGear==Shift&&LastGearDown==Wheels)
            return HorizonMoved||ContactsChanged||TyresChanged||SplitChanged;
        LastSpeed=Speed;LastHeight=Height;LastRev=Rev;LastBoost=Charge;
        LastDamage=Health;LastGear=Shift;LastGearDown=Wheels;
        auto Number=[](int N,int Place)
        {
            static constexpr int Digits[]={63,6,91,79,102,109,125,7,127,111};
            static constexpr int Divisor[]={1,10,100,1000};
            if (N<0) return Place?0:80;
            if (Place&&N<Divisor[Place]) return 0;
            return Digits[(N/Divisor[Place])%10];
        };
        for (const FBit& Bit:Bits)
        {
            bool On=false;
            switch (Bit.Signal)
            {
                case ESignal::Speed: On=(Number(Speed,Bit.Position)&(1<<Bit.Number))!=0; break;
                case ESignal::Height: On=(Number(Height,Bit.Position)&(1<<Bit.Number))!=0; break;
                case ESignal::Gear: On=(Number(Shift,Bit.Position)&(1<<Bit.Number))!=0; break;
                case ESignal::Rev: On=Bit.Position<Rev; break;
                case ESignal::Boost: On=Bit.Position<Charge; break;
                case ESignal::Wear: On=Bit.Position<Health; break;
                case ESignal::Deploy: On=Wheels!=0; break;
            }
            const FColor Status=Bit.Signal==ESignal::Wear&&Health>=3?FFinish(39,218,237).Color:Bit.On;
            for (int J=0;J<4;J++) Colors[Bit.Vertex+J]=On?Status:Idle;
        }
        return true;
    }
};
}
