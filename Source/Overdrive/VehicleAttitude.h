#pragma once

#include "VehicleGeometry.h"

namespace OD::Coachwork::Attitude {
inline P Center(double Side) {return P(-.047,Side*.397,.022);}
constexpr double Radius=.097;
const FFinish Sky(51,146,195,EMat::Unlit),Earth(154,83,46,EMat::Unlit);
const FFinish Marine(17,95,121,EMat::Unlit),Waterline(106,190,213,EMat::Unlit);
const FFinish Field(14,24,34,EMat::Unlit),Line(236,247,241,EMat::Unlit);
const FFinish Safety(255,185,38,EMat::Unlit),North(248,77,47,EMat::Unlit);

inline FQuat Roll(const P& Up)
{
    // At vertical pitch the horizon lies completely beyond the dial. The
    // projected up vector has no heading and floating-point noise can flip it.
    if (Up.Y*Up.Y+Up.Z*Up.Z<.000004) return FQuat::Identity;
    return FQuat(X,FMath::Atan2(-Up.Y,Up.Z));
}

inline FQuat Bearing(const FQuat& Orientation)
{
    // The Atlas projects world +X to the right, +Y down. Its north is -Y.
    const P Forward=Orientation.GetAxisX();
    const P Side=Orientation.GetAxisY();
    const double Course=Forward.SizeSquared2D()>.00001?
        FMath::Atan2(Forward.X,-Forward.Y):FMath::Atan2(Side.Y,Side.X);
    return FQuat(X,Course);
}

inline void Line2D(FMesh& M,P From,P To,double Width,FFinish Color)
{
    const P Side=(X^(To-From)).GetSafeNormal()*Width*.5;
    auto& Section=M.Sections.FindOrAdd(EMat::Unlit);
    const int32 Index=FMesh::Point(Section,From-Side,-X,Color.Color);
    FMesh::Point(Section,From+Side,-X,Color.Color);
    FMesh::Point(Section,To+Side,-X,Color.Color);
    FMesh::Point(Section,To-Side,-X,Color.Color);
    FMesh::Indices(Section,Index,Index+1,Index+2,-X);
    FMesh::Indices(Section,Index,Index+2,Index+3,-X);
}

inline void Housing(FMesh& M,P Hub,double R,bool Port,bool Air)
{
    M.Rod(Rubber,Hub+X*R*1.236,Hub+X*R*.117,R*1.206,32);
    M.Ring(Grey,Hub+X*R*.1,X,R*1.132,R*.059,36,6);
    M.Rod(Field,Hub+X*R*.153,Hub+X*R*.059,R*1.091,48);
    M.Ring(Carbon,Hub+X*R*.049,X,R*.991,R*.026,48,6);
    if (Port)
    {
        M.Rod(Air?Sky:Waterline,Hub+X*R*.053,Hub+X*R*.034,R*.959,48);
        for (int K=-6;K<=6;K++)
        {
            const double A=FMath::DegreesToRadians(10.*K);
            const P Axis(0,FMath::Sin(A),FMath::Cos(A));
            const P Start=Hub-X*R*.081;
            Line2D(M,Start+Axis*R*(K%3==0?.896:.966),Start+Axis*R*1.071,
                R*(K%3==0?.046:.023),Line);
        }
        for (double S:{-1.,1.})
        {
            const P Anchor=Hub-X*R*.107;
            const P Bend=Anchor+Y*R*S*.279;
            for (bool Border:{true,false})
            {
                const double Stroke=R*(Border?.147:.079);
                const P Offset=Border?X*R*.035:O;
                const auto Color=Border?Field:Safety;
                Line2D(M,Bend+Offset,Anchor+Y*R*S*.761+Offset,Stroke,Color);
                Line2D(M,Bend+Offset,Bend+Offset-Z*R*.156,Stroke,Color);
            }
        }
        M.Rod(Field,Hub-X*R*.067,Hub-X*R*.103,R*.123,12);
        M.Rod(Safety,Hub-X*R*.104,Hub-X*R*.122,R*.079,12);
    }
    else
    {
        const P Arrow=Hub-X*R*.047;
        M.Tri(Safety,Arrow+P(0,-.119,1.11)*R,Arrow+P(0,.119,1.11)*R,Arrow+Z*R*.819,-X);
        Line2D(M,Arrow-Z*R*.353,Arrow+Z*R*.462,.053*R,Safety);
        Line2D(M,Arrow-Y*R*.376,Arrow+Y*R*.376,.059*R,Safety);
        Line2D(M,Arrow-P(0,.147,.323)*R,Arrow+P(0,.147,-.323)*R,.046*R,Safety);
        if (Air) M.Tri(Safety,Arrow+P(0,-.067,.239)*R,Arrow+P(0,.067,.239)*R,Arrow+Z*R*.516,-X);
    }
}

inline void Card(FMesh& M,double R)
{
    for (int K=0;K<72;K++)
    {
        const double A=Tau*K/72.;
        const P Axis(0,FMath::Sin(A),FMath::Cos(A));
        const bool Major=K%6==0;
        Line2D(M,Axis*(R*(Major?.764:K%2?.894:.841)),Axis*R*.964,
            R*(Major?.046:.021),K==0?North:Line);
    }
    // Stroke the cardinal points as part of the rotating card.
    for (int I=0;I<4;I++)
    {
        const FQuat Q(X,-I*.25*Tau);
        const P Up=Q.RotateVector(Z),Right=Q.RotateVector(Y);
        auto Stroke=[&](double U,double V,double U1,double V1){
            Line2D(M,(Right*U+Up*(.576+V))*R,(Right*U1+Up*(.576+V1))*R,.053*R,I==0?North:Line);};
        constexpr double W=.086,H=.122;
        if (I==0)
        {
            Stroke(-W,H,-W,-H); Stroke(-W,H,W,-H); Stroke(W,-H,W,H);
            M.Tri(North,Up*R*.977,(Up*.749-Right*.119)*R,(Up*.749+Right*.119)*R,-X);
        }
        else if (I==1||I==2)
        {
            Stroke(-W,H,W,H); Stroke(-W,0.,W,0.); Stroke(-W,-H,W,-H);
            Stroke(-W,H,-W,0.); Stroke(I==2?W:-W,0.,I==2?W:-W,-H);
        }
        else
        {
            Stroke(-.139,H,-.097,-H);Stroke(-.097,-H,0.,.047);
            Stroke(0.,.047,.097,-H);Stroke(.097,-H,.139,H);
        }
    }
}

// The fixed topology fills only the earth segment. Its chord is the true
// horizon. Pitch marks are clipped to the same circular aperture.
struct FLevel
{
    static constexpr int Arc=44,Lines=17;
    int32 Start=INDEX_NONE;
    double Scale=0.;
    P Last=O;
    void Build(FMesh& M,double Size,bool Air)
    {
        Scale=Size;
        auto& Section=M.Sections.FindOrAdd(EMat::Unlit);
        Start=Section.ProcVertexBuffer.Num();
        const FColor Ground=(Air?Earth:Marine).Color;
        auto At=[&](P Normal,FColor Tone){
            return FMesh::Point(Section,(Center(-1.)+Normal*Radius)*Size,-X,Tone);};
        At(O,Ground);
        for (int K=0;K<=Arc;K++)
        {
            const double A=Half*(double(K)/Arc-.5);
            const int32 End=At(P(0,FMath::Sin(A),-FMath::Cos(A)),Ground);
            if (K) FMesh::Indices(Section,Start,End-1,End,-X);
        }
        for (int I=0;I<Lines;I++)
        {
            const int32 Index=At(-Y,Line.Color);
            At(-Y+Z,Line.Color); At(Y+Z,Line.Color); At(Y,Line.Color);
            FMesh::Indices(Section,Index,Index+1,Index+2,-X);
            FMesh::Indices(Section,Index,Index+2,Index+3,-X);
        }
    }
    bool Update(TArray<P>& Positions,const FQuat& Orientation)
    {
        if (Start==INDEX_NONE) return false;
        const P Up=Orientation.UnrotateVector(Z);
        if (Up.Equals(Last,.0017)) return false;
        Last=Up;
        const FQuat Bank=Roll(Up);
        const double Pitch=FMath::Asin(FMath::Clamp(Up.X,-1.,1.));
        const double Height=-Pitch*1.117;
        const double Horizon=FMath::Clamp(Height,-.958,.958);
        const double Sweep=FMath::Acos(-Horizon/.958);
        int32 Index=Start;
        auto Set=[&](double Depth,double U,double V){
            Positions[Index++]=(Center(-1.)+Bank.RotateVector(P(Depth,U,V))*Radius)*(Scale*100.);};
        Set(0.,0.,Horizon);
        for (int K=0;K<=Arc;K++)
        {
            const double Angle=Sweep*(2.*K/Arc-1.);
            Set(0.,.958*FMath::Sin(Angle),-.958*FMath::Cos(Angle));
        }
        for (int K=-Lines/2;K<=Lines/2;K++)
        {
            const double H=Height+K*FMath::DegreesToRadians(10.)*1.117;
            const double Width=K==0?.946:K%2==0?.276:.146;
            const double Edge=FMath::Min(Width,FMath::Sqrt(FMath::Max(0.,.883-H*H)));
            const double Y0=FMath::Clamp(H,-.933,.933);
            const double T=K==0?.019:.013;
            Set(-.029,-Edge,Y0-T); Set(-.029,-Edge,Y0+T);
            Set(-.029,Edge,Y0+T); Set(-.029,Edge,Y0-T);
        }
        return true;
    }
};
}
