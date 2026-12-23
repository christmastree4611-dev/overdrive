#pragma once

#include "VehicleGeometry.h"

namespace OD::Coachwork {
// A compact lap timer beside the rev counter or above the load display. Each
// element occupies one quad in the existing unlit instrument section.
// Coordinates below use millimetres before applying the dashboard scale.
struct FSplitPanel
{
    int32 First=-1,Last=MAX_int32;
    TArray<P> Points;
    P Center=O;
    void Build(FMesh& M,double Size,bool HasDials,P Display,double Unit)
    {
        auto& Section=M.Sections.FindOrAdd(EMat::Unlit);
        First=Section.ProcVertexBuffer.Num();
        const bool Stack=!Display.IsZero();
        Center=Stack?Display+P(-.007,0,.084)*Unit+Z*.079*Size:
            (HasDials?P(-.093,-.604,.029):P(-.051,-.498,.018))*Size;
        auto Bar=[&](double Left,double Top,double Width,double Height,double Layer=2.,double Lean=0.)
        {
            auto Add=[&](double Across,double Down)
            {
                const P Place=Center+P(-Layer,Across-147.,79.-Down)*(.001*Size);
                Points.Add(Place);
                FMesh::Point(Section,O,-X,FColor::Black);
                Section.SectionLocalBox+=Place*100.;
            };
            const int32 K=Section.ProcVertexBuffer.Num();
            Add(Left+Lean,Top); Add(Left+Lean+Width,Top);
            Add(Left+Width,Top+Height); Add(Left,Top+Height);
            FMesh::Indices(Section,K,K+1,K+2,-X);
            FMesh::Indices(Section,K,K+2,K+3,-X);
        };
        if (Stack) Bar(22,152,250,23,-22.);
        else Bar(282,43,79,67,-48.);
        Bar(0,0,294,158,0.);
        Bar(5,5,284,148,1.);
        Bar(11,9,272,7);
        Bar(18,63,33,9);
        Bar(30,51,9,33);
        Bar(161,97,10,11);
        for (double Left:{61.,111.,180.,230.})
        {
            // a,b,c,d,e,f,g segment order, matching the speed display.
            Bar(Left+9,27,31,8);       Bar(Left+39,33,8,32,2.,2.);
            Bar(Left+37,70,8,32,2.,2.); Bar(Left+5,101,31,8);
            Bar(Left-1,70,8,32,2.,2.); Bar(Left+1,33,8,32,2.,2.);
            Bar(Left+7,63,31,8);
        }
        for (int I=-10;I<=10;I++)
            Bar(142.+I*12.4,I?126:119,9.,I?13.:27.);
    }
    bool Update(TArray<FColor>& Colors,TArray<P>& Vertices,int32 Delta)
    {
        if (First<0||Delta==Last) return false;
        Last=Delta;
        if (Delta==MAX_int32)
        {
            for (int I=0;I<Points.Num();I++) Vertices[First+I]=O;
            return true;
        }
        const int Amount=FMath::Clamp(FMath::Abs(Delta),0,9999);
        const auto Accent=Delta<0?FFinish(57,255,158).Color:Delta>0?
            FFinish(255,94,64).Color:FFinish(217,239,255).Color;
        const auto Idle=FFinish(27,40,52).Color;
        const auto Silver=FFinish(89,113,124).Color;
        int Index=0;
        auto Tint=[&](FColor Color)
        {
            for (int K=0;K<4;K++,Index++)
            {
                Vertices[First+Index]=Points[Index]*100.;
                Colors[First+Index]=Color;
            }
        };
        Tint(Idle); Tint(Silver); Tint(FFinish(7,13,24).Color);
        Tint(Accent); Tint(Delta?Accent:Idle); Tint(Delta>0?Accent:Idle); Tint(Accent);
        static constexpr int Digits[]={63,6,91,79,102,109,125,7,127,111};
        for (int Place:{1000,100,10,1})
        {
            const int Mask=Place==1000&&Amount<1000?0:Digits[(Amount/Place)%10];
            for (int J=0;J<7;J++) Tint(Mask&(1<<J)?Accent:Idle);
        }
        // The bottom band expands a tenth at a time from the zero marker.
        const int Spread=FMath::Min(10,(Amount+9)/10);
        for (int I=-10;I<=10;I++)
            Tint(I==0?Silver:(I*Delta>0&&FMath::Abs(I)<=Spread?Accent:Idle));
        return true;
    }
};
}
