#pragma once

#include "VehicleGeometry.h"

// Shared by the runtime and the offscreen mesh preview. Positions in this
// model are metres. Section vertices enter and leave in UE centimetres.
namespace OD::Coachwork::Damage {
struct FDent
{
    P At,Out,Across,Up;
    P Inverse;
    double Energy=0,Depth=0;
    int32 Seed=0;
};
struct FPanel
{
    P A,B,C,N;
};
struct FOriginal
{
    FVector3f Position,Normal;
    FColor Tone;
    FOriginal(const FProcMeshVertex& V):Position(V.Position),Normal(V.Normal),Tone(V.Color){}
};
struct FSheet
{
    TArray<FOriginal> Baseline;
    int32 Part=0, Material=0;
    bool Glass=false,Lamp=false,Paint=false,Changed=false,Lid=false;
    void Keep(const FProcMeshSection& Geometry)
    {
        Baseline.Reset(Geometry.ProcVertexBuffer.Num());
        for (const auto& V:Geometry.ProcVertexBuffer) Baseline.Emplace(V);
    }
};
struct FSurface
{
    TArray<P> Positions,Normals;
    TArray<FColor> Colors;
    TArray<uint8> Moved;
};
struct FShape
{
    const P Size;
    const double Unit;
    const bool Windows;
    TArray<FDent,TInlineAllocator<8>> Hits;
    int32 Count=0;

    FShape(P Dimensions,bool HasGlass)
        :Size(Dimensions),Unit(FMath::Clamp(FMath::Min(Size.Y,Size.Z*.862),.318,1.972)),Windows(HasGlass){}

    void SizeDent(FDent& Hit)
    {
        const double Force=FMath::Sqrt(FMath::Min(1.,Hit.Energy*2.414));
        const double Side=FMath::Abs(Hit.Out.Y);
        const double Length=FMath::Clamp(Size.X*.614,Unit*.91,Unit*1.784);
        const double Span=FMath::Clamp(Size.Y*1.346,Unit*.84,Unit*1.643);
        Hit.Inverse=P(1./(Unit*(.668+.623*Force)),
            1./(Lerp(Span,Length,Side)*(.607+.421*Force)),1./(Unit*(.576+.489*Force)));
        Hit.Depth=Unit*(.456-.133*Side)*Force;
    }
    void Strike(P Requested,double Energy)
    {
        if (Energy<=.0001||Requested.ContainsNaN()) return;
        P At=Requested;
        const bool Roof=At.Z>Size.Z*.826&&FMath::Abs(At.X)<Size.X*.467&&FMath::Abs(At.Y)<Size.Y*.844;
        const double SignX=At.X>0.?1.:-1.,SignY=At.Y>0.?1.:-1.;
        const double L=FMath::Abs(At.X)/Size.X,W=FMath::Abs(At.Y)/Size.Y;
        const bool Side=!Roof&&W>L&&W>.108;
        const bool Center=!Roof&&W+L<.108;
        const double H=At.Z<.114*Size.Z?Size.Z*.371:FMath::Clamp(At.Z,Size.Z*.246,Size.Z*.869);
        P Out=O;
        if (Roof)
        {
            Out=Z;
            At.Z=Size.Z*.967;
        }
        else if (Side)
        {
            At=P(FMath::Clamp(At.X,-Size.X*.939,Size.X*.939),SignY*.945*Size.Y,H);
            Out=(Y*SignY+X*(.489*SignX*Ease((L-.437)/.563))).GetSafeNormal();
        }
        else
        {
            At=P((Center?1.:SignX)*Size.X*.957,FMath::Clamp(At.Y,-Size.Y*.862,Size.Y*.862),H);
            Out=(X*(Center?1.:SignX)+Y*(.419*SignY*Ease((W-.28)/.72))).GetSafeNormal();
        }
        // Merge repeated contacts along the same face. Each dent deforms the
        // rest mesh once, avoiding cumulative drift through long races.
        int32 Index=INDEX_NONE, Weakest=0;
        for (int32 I=0;I<Hits.Num();I++)
        {
            if (Hits[I].Energy<Hits[Weakest].Energy) Weakest=I;
            if ((Hits[I].At-At).SizeSquared()<FMath::Square(Unit*.461)&&(Hits[I].Out|Out)>.814)
            {
                Index=I;
                break;
            }
        }
        if (Index!=INDEX_NONE)
        {
            FDent& Hit=Hits[Index];
            Hit.At=FMath::Lerp(Hit.At,At,.37*Energy/(Hit.Energy+Energy));
            Hit.Energy=FMath::Min(1.,Hit.Energy+Energy);
            SizeDent(Hit);
            return;
        }
        if (Hits.Num()>=7)
        {
            if (Energy<Hits[Weakest].Energy*.47) return;
            Index=Weakest;
        }
        else Index=Hits.AddDefaulted();
        FDent& Hit=Hits[Index];
        Hit.At=At; Hit.Out=Out; Hit.Energy=Energy; Hit.Seed=++Count;
        Hit.Across=Roof?Y:(Z^Out).GetSafeNormal();
        Hit.Up=(Out^Hit.Across).GetSafeNormal();
        SizeDent(Hit);
    }
    void Repair(double Ratio)
    {
        for (int32 I=Hits.Num()-1;I>=0;I--)
        {
            FDent& Hit=Hits[I];
            Hit.Energy*=Ratio;
            if (Hit.Energy<.003) Hits.RemoveAt(I);
            else SizeDent(Hit);
        }
    }
    bool Deform(FSheet& Sheet,const FProcMeshSection& Mesh,P Origin,FSurface& Output,TArray<FPanel>& Panes) const
    {
        const int32 N=Sheet.Baseline.Num();
        if (N==0||N!=Mesh.ProcVertexBuffer.Num()) return false;
        Output.Positions.SetNumUninitialized(N);
        Output.Normals.SetNumUninitialized(N);
        Output.Colors.SetNumUninitialized(N);
        Output.Moved.SetNumUninitialized(N);
        bool Affected=false;
        static const FColor Dim=FFinish(44,32,34).Color,Dull=FFinish(39,42,46).Color;
        static const FColor Bare=FFinish(161,163,159).Color,Frosted=FFinish(81,107,134).Color;
        for (int32 J=0;J<N;J++)
        {
            const FOriginal& Base=Sheet.Baseline[J];
            const P V=P(Base.Position)*.01+Origin;
            P Shift=O;
            double Abrasion=0.,Force=0.;
            for (const FDent& Hit:Hits)
            {
                P Q=V-Hit.At;
                const double T=(Q|Hit.Across)*Hit.Inverse.Y;
                const double U=(Q|Hit.Up)*Hit.Inverse.Z;
                const double K=(Q|Hit.Out)*Hit.Inverse.X;
                const double R2=T*T+U*U+K*K;
                if (R2>=1.) continue;
                const double Weight=FMath::Square(1.-R2);
                const double Ridge=FMath::Sin(9.63*T+4.31*U+Hit.Seed*3.11);
                const double Grain=FMath::Sin(11.9*U-5.47*T+2.02*K);
                const double Crush=Hit.Depth*Weight;
                Shift-=Hit.Out*(Crush*(.886+.112*Ridge+.063*Grain));
                Shift+=Hit.Up*(Crush*(.143*Grain+.043*Ridge+.138));
                Shift+=Hit.Across*(Crush*(.084*Ridge-.072*T));
                if (Sheet.Lid) Shift+=Z*(Crush*(.28+.19*FMath::Sin(18.*K+3.*T)));
                Force=FMath::Max(Force,Crush/Unit);
                Abrasion=FMath::Max(Abrasion,Weight*FMath::Sqrt(Hit.Energy)*(.87+.66*Ridge+.46*Grain));
            }
            Output.Moved[J]=Force>.0001;
            Affected|=Output.Moved[J]!=0;
            Output.Positions[J]=P(Base.Position)+Shift.GetClampedToMaxSize(Unit*.48)*100.;
            Output.Normals[J]=Output.Moved[J]?O:P(Base.Normal);
            FColor Color=Base.Tone;
            if (Sheet.Lamp&&Force>.119) Color=Dim;
            else if (Abrasion>.044||Force>.021)
            {
                const double Blend=Sheet.Glass?Sat(Force*.971):Sat((Abrasion-.114)*.731+Force*.417);
                const FColor Target=Sheet.Glass?Frosted:Sheet.Paint&&Abrasion>.481?Bare:Dull;
                Color.R=uint8(Lerp(Color.R,Target.R,Blend));
                Color.G=uint8(Lerp(Color.G,Target.G,Blend));
                Color.B=uint8(Lerp(Color.B,Target.B,Blend));
            }
            Output.Colors[J]=Color;
        }
        const bool NeedsUpload=Affected||Sheet.Changed;
        Sheet.Changed=Affected;
        const bool Collect=Sheet.Glass&&Windows&&!Hits.IsEmpty();
        if (!Collect&&!NeedsUpload) return false;
        const auto& Indices=Mesh.ProcIndexBuffer;
        for (int32 I=0;I+2<Indices.Num();I+=3)
        {
            const int32 A0=Indices[I],B0=Indices[I+1],C0=Indices[I+2];
            if (!Collect&&!Output.Moved[A0]&&!Output.Moved[B0]&&!Output.Moved[C0]) continue;
            const P V0=Output.Positions[A0],V1=Output.Positions[B0],V2=Output.Positions[C0];
            P Face=((V2-V0)^(V1-V0)).GetSafeNormal();
            if (Face.IsNearlyZero()) continue;
            if ((Face|P(Sheet.Baseline[A0].Normal))<0.) Face=-Face;
            for (int32 Id:{A0,B0,C0}) if (Output.Moved[Id]) Output.Normals[Id]+=Face;
            if (Collect&&V0.Z*.01+Origin.Z>Size.Z*.395)
                Panes.Add({V0*.01+Origin,V1*.01+Origin,V2*.01+Origin,Face});
        }
        for (int32 I=0;I<N;I++)
        {
            if (!Output.Moved[I]) continue;
            if (!Output.Normals[I].Normalize()) Output.Normals[I]=P(Sheet.Baseline[I].Normal);
        }
        return NeedsUpload;
    }
    void Fracture(FMesh& Art,const TArray<FPanel>& Panels) const
    {
        if (Panels.IsEmpty()||Hits.IsEmpty()) return;
        const FFinish Edge(211,231,235,EMat::Glass),Hairline(148,176,199,EMat::Glass);
        // Find the exposed pane nearest the actual strike. Sample each branch
        // on that same pane, terminating at frame edges and strong curvature.
        int CountCracks=0;
        for (const FDent& Hit:Hits)
        {
            if (Hit.Energy<.056||CountCracks>=4) continue;
            P Point=Hit.At;
            Point.Z=FMath::Max(Point.Z,Size.Z*.814);
            const FPanel* Pane=nullptr;
            double Lowest=1.e9;
            for (const auto& Face:Panels)
            {
                const P Center=(Face.A+Face.B+Face.C)/3.;
                const P Dist=(Center-Point)/Size;
                const double Facing=FMath::Abs(Face.N|Hit.Out);
                if (Center.Z<Size.Z*.581||Facing<.169) continue;
                const double Score=Dist.SizeSquared()+(1.-Facing)*.231;
                if (Score<Lowest) { Lowest=Score; Pane=&Face; }
            }
            if (!Pane||Lowest>1.61) continue;
            const P Origin=(Pane->A+Pane->B+Pane->C)/3.;
            const P Out=(Pane->N|Hit.Out)>0.?Pane->N:-Pane->N;
            P Axis1,Axis2;
            Out.FindBestAxisVectors(Axis1,Axis2);
            FRandomStream Stream(1571+Hit.Seed*1091);
            const double Amount=Sat(Hit.Energy*3.151);
            const double Radius=FMath::Clamp((.149+.359*Amount)*Unit,.082,.81);
            TArray<const FPanel*,TInlineAllocator<96>> Nearby;
            for (const auto& Tri:Panels)
            {
                if (FMath::Abs(Out|Tri.N)<.658) continue;
                const double Dist2=FMath::Min3((Origin-Tri.A).SizeSquared(),(Origin-Tri.B).SizeSquared(),(Origin-Tri.C).SizeSquared());
                if (Dist2<Radius*Radius*2.84||&Tri==Pane) Nearby.Add(&Tri);
            }
            auto Trace=[&](P Query,P& Result)
            {
                double Nearest=Radius*.495;
                bool Found=false;
                for (const FPanel* Tri:Nearby)
                {
                    const double Gap=((Tri->A-Query)|Tri->N)/(Out|Tri->N);
                    const double Distance=FMath::Abs(Gap);
                    if (Distance>=Nearest) continue;
                    const P Delta=(Query-Tri->A)+Out*Gap;
                    const P E1=Tri->B-Tri->A,E2=Tri->C-Tri->A;
                    const P Basis=E1^E2;
                    const double Area=Basis.SizeSquared();
                    if (Area<1.e-12) continue;
                    const double U=(Delta^E2)|Basis,V=(E1^Delta)|Basis;
                    if (U<0.||V<0.||U+V>Area) continue;
                    Nearest=Distance;
                    Result=Query+Out*(Gap+.008);
                    Found=true;
                }
                return Found;
            };
            auto Direction=[&](double Angle){return Axis1*FMath::Cos(Angle)+Axis2*FMath::Sin(Angle);};
            auto Crack=[&](P From,P To,double Width,FFinish Tone)
            {
                const P Rim=((To-From)^Out).GetSafeNormal()*Width;
                Art.Quad(Tone,From-Rim,From+Rim,To+Rim*.67,To-Rim*.67,Out);
            };
            const int Rays=7+FMath::RoundToInt(7.*Amount);
            const P Start=Origin+Out*.008;
            P Last=Start;
            for (int I=0;I<=Rays;I++)
            {
                const double Angle=(I+Stream.FRandRange(-.223f,.223f))*Tau/Rays;
                const double Reach=Radius*Stream.FRandRange(.46f,1.083f);
                P Prev=Start;
                for (int K=1;K<=6;K++)
                {
                    const double T=K/6.;
                    P Next;
                    if (!Trace(Origin+Direction(Angle+Stream.FRandRange(-.092f,.092f))*Reach*T,Next)) break;
                    Crack(Prev,Next,.0011+.0039*(1.-T),K<=2?Edge:Hairline);
                    if (K==1)
                    {
                        if (I&&((Last-Next).Size()<Radius*.241)) Crack(Last,Next,.0021,Hairline);
                        Last=Next;
                    }
                    if ((K==2||K==4)&&Stream.FRand()>.342f)
                    {
                        const double Branch=Angle+(I%2?.764:-.677);
                        P Spur;
                        if (Trace(Next+Direction(Branch)*Radius*.193,Spur)) Crack(Next,Spur,.0018,Hairline);
                    }
                    Prev=Next;
                }
            }
            for (int I=0;I<9;I++)
            {
                P One,Two;
                if (Trace(Origin+Direction(Tau*I/9.)*Radius*.086,One)&&
                    Trace(Origin+Direction(Tau*(I+.831)/9.)*Radius*.066,Two))
                    Art.Tri(I%2?Edge:Hairline,Start,One,Two,Out);
            }
            CountCracks++;
        }
    }
};
}
