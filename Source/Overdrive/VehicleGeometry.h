#pragma once

#include "PilotLook.h"

#include "ODMaterials.h"
#include "ProceduralMeshComponent.h"

// Small metre-space surface modeller. Each moving part is a single mesh with one
// contiguous section per finish. All source colours are specified as sRGB bytes.
namespace OD::Coachwork {
using P = FVector;
const P X(1,0,0), Y(0,1,0), Z(0,0,1), O(0,0,0);
constexpr double Tau = 6.283185307179586;
constexpr double Half = Tau*.5;

struct FFinish
{
    FColor Color;
    EMat Mat;
    FFinish(FColor C,EMat M=EMat::Gloss):Color(FLinearColor::FromSRGBColor(C).ToFColor(false)),Mat(M) {}
    FFinish(int R,int G,int B,EMat M=EMat::Gloss):FFinish(FColor(R,G,B),M){}
};

const FFinish Black(15,19,25,EMat::Matte), Rubber(26,31,37,EMat::Rubber), Charcoal(38,44,53,EMat::Rubber);
const FFinish Carbon(34,41,50), Grey(82,94,108,EMat::Metal), Gun(58,65,73,EMat::Metal);
const FFinish Alloy(182,200,214,EMat::Metal), Bright(234,238,243,EMat::Metal), Gold(228,152,51,EMat::Metal);
const FFinish Glass(27,46,65,EMat::Glass), White(243,247,249), Red(231,42,27), Amber(249,169,28);
const FFinish Ice(168,235,255,EMat::Lamp), Scarlet(255,17,29,EMat::Lamp), Orange(254,103,22,EMat::Lamp);
const FFinish RedHot(255,32,13,EMat::Neon), Plasma(61,166,255,EMat::Neon);
const FFinish Shadow(8,11,15,EMat::Matte), Leather(40,43,47,EMat::Matte);
inline double Lerp(double A,double B,double T){return A+(B-A)*T;}
inline double Sat(double X0){return FMath::Clamp(X0,0.,1.);}
inline double Ease(double T){T=Sat(T); return T*T*(3.-2.*T);}
inline double Bell(double T){return FMath::Exp(-T*T);}
inline double Super(double C,double Exponent){return (C<0?-1.:1.)*FMath::Pow(FMath::Abs(C),Exponent);}

struct FContour
{
    double Axial, CenterZ, RadiusY, RadiusZ, OffsetY=0.;
};
struct FMesh
{
    TMap<EMat,FProcMeshSection> Sections;
    FPilotLook Pilot;
    int32 Entry=0,Printed=0;
    bool Simple=false;

    static int32 Point(FProcMeshSection& S,const P& Q,const P& N,FColor Color)
    {
        const int32 I=S.ProcVertexBuffer.AddDefaulted();
        FProcMeshVertex& V=S.ProcVertexBuffer[I];
        V.Position=Q*100.;
        V.Normal=N;
        V.Tangent.TangentX=((FMath::Abs(N.Z)>.98?Y:Z)^N).GetSafeNormal();
        V.Color=Color;
        V.UV0=FVector2D(Q.X+Q.Z,Q.Y);
        S.SectionLocalBox+=V.Position;
        return I;
    }
    static void Indices(FProcMeshSection& S,int32 A,int32 B,int32 C,const P& Normal)
    {
        const auto* V=S.ProcVertexBuffer.GetData();
        const bool Flip=(((V[B].Position-V[A].Position)^(V[C].Position-V[A].Position))|Normal)>0.;
        S.ProcIndexBuffer.Add(A);
        S.ProcIndexBuffer.Add(Flip?C:B);
        S.ProcIndexBuffer.Add(Flip?B:C);
    }
    void Tri(FFinish F,P A,P B,P C,P Facing)
    {
        auto& S=Sections.FindOrAdd(F.Mat);
        P N=((B-A)^(C-A)).GetSafeNormal();
        if ((N|Facing)<0.) N=-N;
        if (N.IsNearlyZero()) return;
        int32 I=Point(S,A,N,F.Color); Point(S,B,N,F.Color); Point(S,C,N,F.Color);
        Indices(S,I,I+1,I+2,N);
    }
    void Quad(FFinish F,P A,P B,P C,P D,P Facing)
    {
        auto& S=Sections.FindOrAdd(F.Mat);
        P N=((C-A)^(D-B)).GetSafeNormal();
        if ((N|Facing)<0.) N=-N;
        if (N.IsNearlyZero()) return;
        int32 I=Point(S,A,N,F.Color); Point(S,B,N,F.Color); Point(S,C,N,F.Color); Point(S,D,N,F.Color);
        Indices(S,I,I+1,I+2,N); Indices(S,I,I+2,I+3,N);
    }
    // Smooth indexed grid with normals taken from adjacent points. Facing points
    // approximately outward and prevents mirrored body panels flipping winding.
    template<class FPosition,class FDirection>
    void Surface(FFinish F,int U,int V,FPosition Where,FDirection Facing,bool WrapV=false)
    {
        auto& S=Sections.FindOrAdd(F.Mat);
        const int Base=S.ProcVertexBuffer.Num();
        const int Pitch=V+1;
        TArray<P,TInlineAllocator<128>> Grid;
        Grid.Reserve((U+1)*Pitch);
        for (int I=0; I<=U; ++I)
            for (int J=0; J<=V; ++J) Grid.Add(Where(double(I)/U,double(J)/V));
        if (Base+Grid.Num()>S.ProcVertexBuffer.Max())
            S.ProcVertexBuffer.Reserve(FMath::Max(Base+Grid.Num(),Base*3/2+64));
        for (int I=0; I<=U; ++I)
        {
            for (int J=0; J<=V; ++J)
            {
                int K=I*Pitch+J;
                P D1=Grid[I==U?K:K+Pitch]-Grid[I==0?K:K-Pitch];
                P D2=Grid[J==V?(WrapV?K-V+1:K):K+1]-Grid[J==0?(WrapV?K+V-1:K):K-1];
                P N=(D1^D2).GetSafeNormal();
                const P Want=Facing(double(I)/U,double(J)/V);
                if ((N|Want)<0.) N=-N;
                if (N.IsNearlyZero()) N=Want.GetSafeNormal();
                Point(S,Grid[K],N,F.Color);
                if (I && J)
                {
                    int A=K+Base-Pitch-1;
                    Indices(S,A,A+Pitch,A+Pitch+1,N);
                    Indices(S,A,A+Pitch+1,A+1,N);
                }
            }
        }
    }
    void Block(FFinish F,P Center,P Size,FRotator R=FRotator::ZeroRotator)
    {
        const FQuat Q=R.Quaternion();
        const P A=Q.GetAxisX()*(Size.X*.5),B=Q.GetAxisY()*(Size.Y*.5),C=Q.GetAxisZ()*(Size.Z*.5);
        for (double D:{-1.,1.})
        {
            P T=Center+A*D;
            Quad(F,T+B+C,T+B-C,T-B-C,T-B+C,A*D);
            T=Center+B*D; Quad(F,T+A+C,T+A-C,T-A-C,T-A+C,B*D);
            T=Center+C*D; Quad(F,T+A+B,T+A-B,T-A-B,T-A+B,C*D);
        }
    }
    void Bar(FFinish F,P A,P B,double Width,double Depth)
    {
        Block(F,(A+B)*.5,P((B-A).Size(),Width,Depth),(B-A).Rotation());
    }
    void Cap(FFinish F,P Center,P A,P B,double R,double R2,int Steps,P Facing,double E=1.)
    {
        auto& S=Sections.FindOrAdd(F.Mat);
        const int32 Id=Point(S,Center,Facing,F.Color);
        for (int I=0;I<=Steps;++I)
        {
            double T=Tau*I/Steps;
            P Q=Center+A*(Super(FMath::Cos(T),E)*R)+B*(Super(FMath::Sin(T),E)*R2);
            int32 K=Point(S,Q,Facing,F.Color);
            if (I) Indices(S,Id,K-1,K,Facing);
        }
    }
    void Tube(FFinish F,P A,P B,double R,double R2,int Steps=10,bool Caps=true)
    {
        P Axis=(B-A).GetSafeNormal();
        if (Axis.IsNearlyZero()) return;
        P U,V;
        Axis.FindBestAxisVectors(U,V);
        auto Dir=[=](double T){return U*FMath::Cos(T*Tau)+V*FMath::Sin(T*Tau);};
        Surface(F,1,Steps,[=](double T,double S){return A+(B-A)*T+Dir(S)*Lerp(R,R2,T);},
            [=](double,double S){return Dir(S);},true);
        if (Caps)
        {
            if (R>.0001) Cap(F,A,U,V,R,R,Steps,-Axis);
            if (R2>.0001) Cap(F,B,U,V,R2,R2,Steps,Axis);
        }
    }
    void Rod(FFinish F,P A,P B,double Radius,int Steps=8){ Tube(F,A,B,Radius,Radius,Steps); }
    void Sphere(FFinish F,P Center,P Radii,int Steps=16,FRotator R=FRotator::ZeroRotator)
    {
        const FQuat Q=R.Quaternion();
        auto Dir=[=](double U,double V) {
            const double A=(U-.5)*Half,B=V*Tau;
            return P(FMath::Cos(A)*FMath::Cos(B),FMath::Cos(A)*FMath::Sin(B),FMath::Sin(A));
        };
        Surface(F,Steps/2,Steps,[=](double U,double V){return Center+Q.RotateVector(Dir(U,V)*Radii);},
            [=](double U,double V){return Q.RotateVector(Dir(U,V));},true);
    }
    void Ring(FFinish F,P Center,P Axis,double R,double Thickness,int Steps=24,int Sides=6)
    {
        P U,V;
        Axis=Axis.GetSafeNormal();
        Axis.FindBestAxisVectors(U,V);
        auto Plane=[=](double S){return U*FMath::Cos(S*Tau)+V*FMath::Sin(S*Tau);};
        auto Dir=[=](double T,double S){return Plane(S)*FMath::Cos(T*Tau)+Axis*FMath::Sin(T*Tau);};
        Surface(F,Sides,Steps,[=](double T,double S){return Center+Plane(S)*R+Dir(T,S)*Thickness;},Dir,true);
    }
    // Link elliptical or squared-off body stations. Radius dimensions are half sizes.
    void Loft(FFinish F,std::initializer_list<FContour> Stations,double E=.74,int Steps=20,bool Caps=true)
    {
        if (Stations.size()<2) return;
        auto First=Stations.begin();
        int Count=static_cast<int>(Stations.size())-1;
        auto Skin=[=](double U,double V) {
            const auto& C=First[FMath::RoundToInt(U*Count)];
            return P(C.Axial,C.OffsetY+Super(FMath::Cos(V*Tau),E)*C.RadiusY,C.CenterZ+Super(FMath::Sin(V*Tau),E)*C.RadiusZ);
        };
        Surface(F,Count,Steps,Skin,[](double,double V){return P(0,FMath::Cos(V*Tau),FMath::Sin(V*Tau));},true);
        if (Caps) for (int I:{0,Count})
        {
            auto& C=First[I];
            Cap(F,P(C.Axial,C.OffsetY,C.CenterZ),Y,Z,C.RadiusY,C.RadiusZ,Steps,I?X:-X,E);
        }
    }
    void Foil(FFinish F,P Back,P Nose,P TipNose,P TipBack,double Thickness,P Normal=Z)
    {
        P D=Normal.GetSafeNormal()*(Thickness*.5);
        Quad(F,Back+D,Nose+D,TipNose+D,TipBack+D,D);
        Quad(F,Back-D,Nose-D,TipNose-D,TipBack-D,-D);
        Quad(F,Back+D,Nose+D,Nose-D,Back-D,Back-TipBack);
        Quad(F,TipBack+D,TipNose+D,TipNose-D,TipBack-D,TipBack-Back);
        Quad(F,Nose+D,TipNose+D,TipNose-D,Nose-D,Nose-Back);
        Quad(F,Back+D,TipBack+D,TipBack-D,Back-D,Back-Nose);
    }
    void Press(FFinish F,P Center,P Size,double Bevel=.061,double Exponent=.259)
    {
        double L=Center.X-Size.X*.5,H=Center.X+Size.X*.5;
        double Width=Size.Y*.5,Height=Size.Z*.5;
        double Reach=FMath::Clamp(Bevel,.001,FMath::Min3(Size.X,Size.Y,Size.Z)*.24);
        Loft(F,{{L,Center.Z,Width-Reach,Height-Reach,Center.Y},
            {L+Reach,Center.Z,Width,Height,Center.Y},
            {H-Reach,Center.Z,Width,Height,Center.Y},
            {H,Center.Z,Width-Reach,Height-Reach,Center.Y}},Exponent,16);
    }
};
}
