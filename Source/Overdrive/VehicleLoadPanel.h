#pragma once

#include "DriveTypes.h"
#include "VehicleGeometry.h"
#include "VehicleTyreShape.h"

namespace OD::Coachwork {
// Front and rear pairs occupy the spare space just above the units label.
// The lit length is remaining tread, colour is heat relative to the fitted
// compound's operating range. Cold tyres remain visibly distinct from wet.
struct FStintStrip
{
    int32 First=INDEX_NONE;
    int LastCompound=-2;
    uint32 LastState=0;
    double Scale=0.;

    static int Heat(const FTyreSet& Set,int Corner)
    {
        const double Delta=Set.Heat[Corner]-Set.Ideal();
        return Delta<-16.?0:Delta<-8.?1:Delta<16.?2:Delta<29.?3:4;
    }
    static FColor Tint(int Band)
    {
        static const FColor Marks[]={
            FFinish(64,123,246).Color,FFinish(104,206,255).Color,FFinish(74,236,141).Color,
            FFinish(255,175,28).Color,FFinish(255,60,40).Color};
        return Marks[FMath::Clamp(Band,0,4)];
    }

    P At(double U,double V,double Layer=0.) const
    {
        return P(-Layer,U-200.,77.-V)*Scale;
    }
    void Build(FMesh& M,double Size)
    {
        auto& Section=M.Sections.FindOrAdd(EMat::Unlit);
        First=Section.ProcVertexBuffer.Num();
        Scale=.1*Size; // display millimetres into the mesh's centimetres
        // Reusing the existing unlit display section also lets a pit stop
        // replace all of the markings in one instrument upload.
        for (int I=0;I<30;I++)
        {
            const int ID=FMesh::Point(Section,O,-X,FColor::Black);
            FMesh::Point(Section,O,-X,FColor::Black);
            FMesh::Point(Section,O,-X,FColor::Black);
            FMesh::Point(Section,O,-X,FColor::Black);
            FMesh::Indices(Section,ID,ID+2,ID+1,-X);
            FMesh::Indices(Section,ID,ID+3,ID+2,-X);
        }
    }
    bool Update(TArray<FColor>& Colors,TArray<P>& Vertices,const FTyreSet& Set,bool Active)
    {
        if (First<0) return false;
        const int Compound=Active&&Set.Compound<=3?int(Set.Compound):-1;
        uint32 Value=0;
        for (int I=0;I<4&&Compound>=0;I++)
        {
            const int Tread=FMath::RoundToInt(Sat(1.-Set.Wear[I])*14.);
            Value=(Value<<7)|(Heat(Set,I)<<4)|Tread;
        }
        if (LastCompound==Compound&&Value==LastState) return false;
        LastState=Value;
        LastCompound=Compound;
        int Index=First;
        if (Compound<0)
        {
            for (int I=0;I<120;I++) Vertices[First+I]=O;
            return true;
        }
        auto Bar=[&](double Left,double Top,double Width,double Height,FColor Tone,double Layer=0.)
        {
            for (int J=0;J<4;++J) Colors[Index+J]=Tone;
            Vertices[Index++]=At(Left,Top,Layer);
            Vertices[Index++]=At(Left+Width,Top,Layer);
            Vertices[Index++]=At(Left+Width,Top+Height,Layer);
            Vertices[Index++]=At(Left,Top+Height,Layer);
        };
        static const FColor Unlit=FFinish(43,59,71).Color;
        for (int I=0;I<4;I++)
        {
            const double Left=I%2?211.:175.,Top=I<2?43.:64.;
            const uint32 Status=(Value>>(7*(3-I)))&127;
            const int Tread=Status&15;
            Bar(Left,Top,13.,17.,Unlit);
            Bar(Left,Top+14.-Tread,13.,3.+Tread,Tint(Tread?int(Status>>4):4),1.1);
        }
        static constexpr uint32 Letter[]={0x9ff99,0x78e1e,0x99f99,0x99ff9};
        const auto Color=FLinearColor::FromSRGBColor(Tyre::Ink(Set.Compound)).ToFColor(false);
        Bar(191.,43.,17.,4.4,Color);
        Bar(191.,76.6,17.,4.4,Color);
        for (int Bit=0;Bit<20;Bit++)
            Bar(191.+(Bit%4)*4.26,51.5+(Bit/4)*4.25,4.3,4.3,Letter[Compound]&(1u<<(19-Bit))?Color:Unlit);
        return true;
    }
};

// In-dash accelerometer and contact gauges. The four bars are referenced to
// each wheel's own static load, so a heavy rear axle doesn't look overloaded.
// All moving pixels share the existing instrument section and upload cadence.
struct FLoadPanel
{
    struct FWheelLamp
    {
        int32 Bar=0,Symbol=0;
        int Level=-1,Skid=-1,Damage=-1,Heat=-1,Life=-1;
    };
    FWheelLamp Wheel[4];
    P Center=O;
    double Size=1.,Suspension=.15;
    double Rest[2]={1.,1.};
    int32 Needle=INDEX_NONE,SecondAxle=-1;
    int PreviousX=0,PreviousY=0;

    void Set(P Location,const FSpec& V,double Scale=1.)
    {
        Center=Location;
        Size=Scale;
        Suspension=FMath::Max(.03,double(V.Travel));
        Rest[0]=FMath::Max(1.,4.905*V.Mass*V.Bias);
        Rest[1]=FMath::Max(1.,4.905*V.Mass*(1.-V.Bias));
        if (V.Ability==TEXT("tandem")) SecondAxle=0;
        else if (V.Ability==TEXT("bogie")) SecondAxle=1;
    }

    void Build(FMesh& M)
    {
        if (Center.IsZero()) return;
        auto& Section=M.Sections.FindOrAdd(EMat::Unlit);
        const FFinish Line(81,122,145),Dim(39,64,81),Letter(205,231,247),Hot(246,121,43);
        auto Stroke=[&](P A,P B,double Width,FFinish Tone,double Plane=0.)
        {
            const P Edge=((B-A)^X).GetSafeNormal()*(Width*.5);
            const FColor Ink=Tone.Color;
            auto Point=[&](P Q){return FMesh::Point(Section,Center+(Q-X*Plane)*(.001*Size),-X,Ink);};
            const int Id=Point(A-Edge);
            Point(A+Edge); Point(B+Edge); Point(B-Edge);
            FMesh::Indices(Section,Id,Id+1,Id+2,-X);
            FMesh::Indices(Section,Id,Id+2,Id+3,-X);
            return Id;
        };
        auto Mark=[&](double Y0,double Z0,double Width,double High,FFinish Tone,double Plane=0.)
        {
            return Stroke(P(0,Y0-Width*.5,Z0),P(0,Y0+Width*.5,Z0),High,Tone,Plane);
        };
        for (int I=0;I<4;I++)
        {
            const double Side=I%2?1.:-1.,Row=I<2?1.:-1.;
            const double Level=Row*25.;
            // FL / FR / RL / RR, drawn with constant-width strokes.
            for (int J=0;J<2;J++)
            {
                const bool F=J==0&&I<2,L=J==1&&I%2==0;
                const double Start=Side*94.+(J?3.:-14.);
                auto Dash=[&](double Y0,double Z0,double Y1,double Z1)
                {
                    Stroke(P(0,Start+Y0,Level+Row*17.+Z0),P(0,Start+Y1,Level+Row*17.+Z1),2.63,Letter);
                };
                Dash(0.,-7.,0.,7.);
                if (L) Dash(-1.,-6.,11.,-6.);
                else
                {
                    Dash(-1.,6.,10.,6.);
                    Dash(0.,0.,9.,0.);
                    if (!F) {Dash(10.,7.,10.,-1.); Dash(5.,0.,11.,-7.);}
                }
            }
            // The tire symbol reports the condition of this corner. The strip
            // remains load-driven and changes hue independently under sliding.
            auto& Lamp=Wheel[I];
            Lamp.Symbol=Mark(Side*139.,Level,16.,37.,Line);
            for (int K=-1;K<=1;K++) Mark(Side*139.,Level+K*9.,11.,2.1,Dim,.81);
            Lamp.Bar=Section.ProcVertexBuffer.Num();
            for (int K=0;K<9;K++) Mark(Side*(123.-7.*K),Level-Row*4.,5.3,16.+K*.613,Line);
            Mark(Side*95.,Level-Row*18.,4.1,4.1,Letter);
        }
        for (int I=0;I<2;I++)
        {
            const double Radius=I?46.:23.;
            auto At=[&](int J){return P(0,FMath::Cos(J*Tau/32.),FMath::Sin(J*Tau/32.))*Radius;};
            for (int J=0;J<32;J++) Stroke(At(J),At(J+1),I?2.1:1.41,I?Line:Dim);
        }
        Mark(0.,0.,108.,1.49,Dim,.354);
        Mark(0.,0.,1.49,108.,Dim,.354);
        for (double Side:{-1.,1.})
        {
            Mark(Side*51.,0.,4.7,2.4,Letter,.762);
            Mark(0.,Side*51.,2.4,4.7,Letter,.762);
        }
        Needle=Mark(0.,0.,10.8,10.8,Hot,1.243);
        Mark(0.,0.,4.9,4.9,Letter,2.144);
    }

    bool Update(TArray<FColor>& Colors,TArray<P>& Vertices,const FState& State,bool Stint=false)
    {
        if (Needle<0) return false;
        bool Changed=false;
        // The marker follows vehicle acceleration. Each ring represents 1 g.
        const P G=P(0.,State.Lateral,State.Accel).GetClampedToMaxSize(19.62)*(23./9.81);
        const int Lat=FMath::RoundToInt(G.Y),Long=FMath::RoundToInt(G.Z);
        if (Lat!=PreviousY||Long!=PreviousX)
        {
            const P Delta=P(0,Lat-PreviousY,Long-PreviousX)*(.1*Size);
            for (int K=0;K<8;K++) Vertices[Needle+K]+=Delta;
            PreviousX=Long; PreviousY=Lat;
            Changed=true;
        }
        static const FColor Cold=FFinish(33,222,216).Color,Warn=FFinish(255,165,34).Color;
        static const FColor Danger=FFinish(255,54,41).Color,Dark=FFinish(31,49,64).Color;
        static const FColor Ready=FFinish(181,206,223).Color,Free=FFinish(79,104,121).Color;
        // Replay poses have suspension travel and contacts but no tyre forces.
        // Show the measured jounce on a dimmer scale when force data is absent.
        bool ForceData=false;
        for (const auto& W:State.Wheels) ForceData|=W.Load>.01f;
        for (const auto& W:State.Tandem) ForceData|=W.Load>.01f;
        for (int I=0;I<4;I++)
        {
            auto& Lamp=Wheel[I];
            auto Slide=[](const FWheel& W)
            {
                return W.Contact?FMath::Max(FMath::Abs(W.SlipAngle)/14.,FMath::Abs(W.Slip)*3.81):0.;
            };
            const auto& Primary=State.Wheels[I];
            double Load=Primary.Contact?Primary.Load:0.,Slip=Slide(Primary);
            double Jounce=Primary.Contact?Sat(.5+Primary.Travel/Suspension):0.;
            if (I/2==SecondAxle)
            {
                const auto& Other=State.Tandem[I%2];
                if (Other.Contact) Load+=Other.Load;
                Jounce=.5*(Jounce+(Other.Contact?Sat(.5+Other.Travel/Suspension):0.));
                Slip=FMath::Max(Slip,Slide(Other));
            }
            const int Level=FMath::Clamp(FMath::RoundToInt(ForceData?Load*4.811/Rest[I/2]:Jounce*9.),0,9);
            const int Skid=!ForceData?-1:Slip>.968?2:Slip>.594?1:0;
            const int Damage=State.Bend(I)>.53?2:State.Bend(I)>.061?1:0;
            const int Heat=Stint?FStintStrip::Heat(State.Tyres,I):-1;
            const int Life=Stint?FMath::RoundToInt(Sat(1.-State.Tyres.Wear[I])*3.):-1;
            if (Level==Lamp.Level&&Skid==Lamp.Skid&&Damage==Lamp.Damage&&Heat==Lamp.Heat&&Life==Lamp.Life) continue;
            Changed=true;
            Lamp.Level=Level; Lamp.Skid=Skid; Lamp.Damage=Damage;
            Lamp.Heat=Heat; Lamp.Life=Life;
            const FColor TyreTone=Damage==2||Life==0?Danger:Damage?Warn:Stint?FStintStrip::Tint(Heat):Level?Ready:Free;
            const FColor Lit=Skid<0?Free:Skid==2?Danger:Skid?Warn:Cold;
            for (int J=0;J<4;J++) Colors[Lamp.Symbol+J]=TyreTone;
            for (int J=0;J<12;J++) Colors[Lamp.Symbol+4+J]=Life<0||J<Life*4?FFinish(39,64,81).Color:TyreTone;
            for (int J=0;J<36;J++) Colors[Lamp.Bar+J]=J<Level*4?Lit:Dark;
        }
        return Changed;
    }
};
}
