#include "IslandPrivate.h"

namespace OD
{
TArray<FInversionFrame> FInversion::Path(int32 Lane)
{
    using Aurora::Ramp;
    TArray<FInversionFrame> Line;
    if(Lane<0||Lane>=Count) return Line;
    const FVector Origin=Start(Lane);
    const FVector X=FVector::ForwardVector,Y=FVector::RightVector,Z=FVector::UpVector;
    const auto Frame=[&](double Run,double Shift,double Rise,double Pitch,double Roll,double Yaw)
    {
        const FQuat Q=FQuat(Z,Yaw)*FQuat(Y,-Pitch)*FQuat(X,Roll);
        Line.Add({Origin+FVector(Run,Shift,Rise),Q.GetNormalized()});
    };

    if(Lane==1)
    {
        // Two opposite decks give the loop an unobstructed, full-length
        // return. The shift occurs on the inverted bridge between the arches.
        constexpr double Radius=270./UE_DOUBLE_PI;
        for(int32 I=0;I<=312;++I) Frame(3.*I,0.,0.,0.,0.,0.);
        for(int32 I=1;I<=90;++I)
        {
            const double A=I*UE_DOUBLE_PI/90.;
            Frame(936.+Radius*FMath::Sin(A),0.,Radius*(1.-FMath::Cos(A)),A,0.,0.);
        }
        for(int32 I=1;I<=176;++I)
        {
            const double T=I/176.;
            const double Yaw=-FMath::Atan2(65.*6.*T*(1.-T),528.);
            Frame(936.-3.*I,65.*Ramp(0.,1.,T),2.*Radius,UE_DOUBLE_PI,0.,Yaw);
        }
        for(int32 I=1;I<=90;++I)
        {
            const double A=(1.+I/90.)*UE_DOUBLE_PI;
            Frame(408.+Radius*FMath::Sin(A),65.,Radius*(1.-FMath::Cos(A)),A,0.,0.);
        }
        for(int32 I=1;I<=431;++I) Frame(408.+1292.*I/431.,65.,0.,0.,0.,0.);
        for(FInversionFrame& F:Line)
        {
            const double S=F.P.X-Origin.X;
            if(F.P.Y==Origin.Y && ((S>=93.&&S<120.)||(S>=681.&&S<720.))) F.Boost=.73f;
        }
        return Line;
    }

    const auto Height=[&](double S)
    {
        if(Lane==0) return 59.*Ramp(87.,674.,S)*Ramp(1610.,1030.,S);
        // Take-off and receiver are matched to the assisted flight arc:
        // a .204 launch slope and .061 drop per horizontal metre travel.
        if(S<850.) return 36.*Ramp(48.,429.,S);
        if(S<1000.) return 36.+(.102/104.)*(S-850.)*(S-850.);
        const double D=S-1089.;
        constexpr double Contact=36.+.102*104.-.061*135.;
        if(D<28.) return Contact-.326*D;
        const double Run=FMath::Min(110.,D-28.);
        return (Contact-.326*28.-.326*Run*(1.-Run/220.))*Ramp(1640.,1230.,S);
    };
    for(int32 I=0;I<=567;++I)
    {
        const double S=FMath::Min(3.*I,1700.);
        double Angle=0.;
        if(Lane==0)
            Angle=Ramp(132.,396.,S)+Ramp(543.,804.,S)+Ramp(966.,1227.,S)+Ramp(1350.,1599.,S);
        else
        {
            // Keep the tangent and frame exactly vertical on both sides
            // of each wall leap. The final cut is a ballistic ocean jump.
            if((S>498.&&S<507.)||(S>954.&&S<1050.)||(S>1440.&&S<1449.)) continue;
            Angle=Ramp(135.,393.,S)-Ramp(585.,801.,S)-Ramp(1227.,1389.,S)+Ramp(1494.,1650.,S);
        }
        const double Slope=(Height(S+.01)-Height(S-.01))/.02;
        Frame(S,0.,Height(S),FMath::Atan2(Slope,1.),Angle*(UE_DOUBLE_PI*.5),0.);
        FInversionFrame& F=Line.Last();
        if(S>=90.&&S<123.) F.Boost=.68f;
        if(Lane==2)
        {
            F.Gap=(S==498.||S==954.||S==1440.);
            if(S>=939.&&S<=954.) F.JumpRange=135.f;
            if((S>=366.&&S<384.)||(S>=825.&&S<849.)||(S>=1335.&&S<1359.)) F.Boost=.59f;
        }
    }
    return Line;
}

namespace Aurora
{
void FStuntPatch::Trace(const FVector& O,const FVector& D,double& Best,FGround& Hit) const
{
    const FVector Delta=O-P;
    // Reject far patches in stacked cells before refining a wheel contact.
    const double Radius=FInversion::Half+4.+Best;
    if(Delta.SizeSquared()>Radius*Radius) return;

    // The ray, the vector to the section and its right axis are coplanar.
    // (D ^ (Y + u Turn)) . (Delta - u Step) = 0 is a quadratic. Its
    // derivative at the contact is D . Normal, so only the negative root
    // faces a tyre probe. Choose the stable form when B is negative.
    const FVector Base=D^Y,Change=D^Turn;
    const double A=-(Change|Step),B=(Change|Delta)-(Base|Step),C=Base|Delta;
    double U;
    if(FMath::Abs(A)<1.e-12)
    {
        if(B>=-1.e-6) return;
        U=-C/B;
    }
    else
    {
        const double Disc=B*B-4.*A*C;
        if(Disc<1.e-12) return;
        const double Root=FMath::Sqrt(Disc);
        U=B<0.?2.*C/(Root-B):-(B+Root)/(2.*A);
    }
    if(U<-.00001||U>1.00001) return;
    const FVector R=Y+Turn*U,Side=Base+Change*U,Q=Delta-Step*U;
    const double Den=Side.SizeSquared();
    if(Den<1.e-12) return;
    const double V=((D^Q)|Side)/Den;
    if(FMath::Abs(V)>FInversion::Half) return;
    const double T=((R^Q)|Side)/Den;
    if(T<-.0001||T>=Best) return;
    const FVector Along=(FMath::Lerp(T0,T1,U)+Turn*(V/Step.Size())).GetSafeNormal();
    const FVector Normal=(Along^R).GetSafeNormal();
    if((Normal|D)>=-UpCutoff) return;
    Best=T;
    Hit.Hit=true;
    Hit.Point=O+D*T;
    Hit.Normal=Normal;
    Hit.Tangent=Along;
    Hit.Surface=ESurface::Stunt;
    Hit.Offset=float(V);
    Hit.Magnet=Hit.Guide=1.f;
    Hit.Boost=Boost;
    Hit.JumpRange=Jump;
}

static void AddStuntPatch(FIslandData& Land,const FInversionFrame& A,const FInversionFrame& B)
{
    const FVector U=A.Q.GetRightVector(),V=B.Q.GetRightVector();
    const int32 Ref=Land.Strips.Add({A.P,B.P-A.P,U,V-U,A.Q.GetForwardVector(),
                                     B.Q.GetForwardVector(),A.Boost,A.JumpRange});
    const FVector P=U.GetAbs()*FInversion::Half,Q=V.GetAbs()*FInversion::Half;
    const FIntPoint Low=Bucket(FMath::Min(A.P.X-P.X,B.P.X-Q.X)-6.,FMath::Min(A.P.Y-P.Y,B.P.Y-Q.Y)-6.);
    const FIntPoint High=Bucket(FMath::Max(A.P.X+P.X,B.P.X+Q.X)+6.,FMath::Max(A.P.Y+P.Y,B.P.Y+Q.Y)+6.);
    for(int32 X=Low.X;X<=High.X;++X)
        for(int32 Y=Low.Y;Y<=High.Y;++Y) Land.Index.FindOrAdd(FIntPoint(X,Y)).Strips.Add(Ref);
}

// These strips are wide enough for a staggered grid. Split the visible skin
// across the width so its triangles closely match a twisting tyre surface.
static void StuntSkin(FCity& City,const FInversionFrame& A,const FInversionFrame& B,
                      double Distance,FColor Hue)
{
    const FVector L=A.Q.GetRightVector(),R=B.Q.GetRightVector();
    const FVector U=A.Q.GetUpVector(),V=B.Q.GetUpVector();
    const FVector Step=B.P-A.P;
    const double Length=Step.Size();
    constexpr double Half=FInversion::Half;
    const FColor White=RGB(0xE9F2F1),Tint=RGB(0x313A4D),Steel=RGB(0x7D8B9C);
    const FColor Color=A.Boost>0.f?RGB(0x126C70):A.JumpRange>0?RGB(0x8F4752):RGB(0x485469);
    const int32 Band=FMath::FloorToInt(Distance/12.);
    City.bSteel=true;
    FProcMeshSection& S=City.Section(A.P,EMat::Road);
    City.bSteel=false;
    const int32 Rows=(R-L).SizeSquared()>.00004?8:2;
    for(int32 K=0;K<=Rows;++K)
    {
        const double W=Half*(2.*K/Rows-1.);
        const FVector Shift=(R-L)*(W/Length);
        const FVector F=A.Q.GetForwardVector()+Shift,G=B.Q.GetForwardVector()+Shift;
        const uint32 I=City.Vertex(S,A.P+L*W,(F^L).GetSafeNormal(),Color);
        City.Vertex(S,B.P+R*W,(G^R).GetSafeNormal(),Color);
        S.ProcVertexBuffer[I].UV0=FVector2D(Distance,W);
        S.ProcVertexBuffer[I+1].UV0=FVector2D(Distance+Length,W);
        S.ProcVertexBuffer[I].Tangent.TangentX=F.GetSafeNormal();
        S.ProcVertexBuffer[I+1].Tangent.TangentX=G.GetSafeNormal();
        if(K>0) S.ProcIndexBuffer.Append({I-2,I+1,I-1,I-2,I,I+1});
    }

    const auto Strip=[&](double W0,double H0,double W1,double H1,FColor C,EMat M=EMat::Matte)
    {
        if(W0>W1&&H0>=0.&&H0==H1) { const double Save=W0; W0=W1; W1=Save; }
        City.Quad(A.P+L*W0+U*H0,B.P+R*W0+V*H0,B.P+R*W1+V*H1,A.P+L*W1+U*H1,C,M);
    };
    Strip(Half,-.82,-Half,-.82,Tint);
    for(double Sign:{-1.,1.})
    {
        const double W=Half*Sign;
        Strip(W,Sign<0.?-.82:0.,W,Sign<0.?0.:-.82,Hue);
        Strip(W-.7*Sign,.022,W-.06*Sign,.022,Band%2?White:Hue);
        Strip(W-1.17*Sign,.025,W-.98*Sign,.025,Hue,EMat::Lamp);
        if(A.Boost>0.f)
        {
            const FVector P=A.P+U*.061,Q=A.P+Step*.52+U*.061;
            const FVector Left=Sign>0.?P+L*11.:Q,RightPoint=Sign>0.?Q:P-L*11.;
            City.Quad(Left,RightPoint,RightPoint+Step*.26,Left+Step*.26,RGB(0x69FFF0),EMat::Lamp);
        }
        else if(Band%3==1) Strip(4.3*Sign,.029,4.46*Sign,.029,White);
    }
    if(FMath::FloorToInt(Distance/3.)%4==0)
    {
        const FVector Center=A.P-U*1.09;
        City.Pole(Center-L*Half,Center+L*Half,.28,.28,Steel,4,EMat::Metal);
    }
}

static void StuntHalo(FCity& City,const FInversionFrame& Pose,FColor Hue)
{
    const FVector R=Pose.Q.GetRightVector(),N=Pose.Q.GetUpVector(),F=Pose.Q.GetForwardVector();
    FVector Previous=Pose.P+R*18.;
    for(int32 I=1;I<=24;++I)
    {
        const double A=I*UE_DOUBLE_PI/12.;
        const FVector Point=Pose.P+(R*FMath::Cos(A)+N*FMath::Sin(A))*18.;
        City.Pole(Previous,Point,.67,.67,RGB(0x293749),6,EMat::Metal);
        City.Pole(Previous-F*.62,Point-F*.62,.25,.25,I%6?Hue:RGB(0xFFFFFF),4,EMat::Lamp);
        Previous=Point;
    }
    for(double Sign:{-1.,1.})
    {
        const FVector End=Pose.P+R*(15.*Sign)-N*.4;
        City.Pole(End,End+R*(3.*Sign),.57,.57,Hue,6);
        const FVector Leg=Pose.P+FVector(0.,11.*Sign,-14.);
        City.Pole(Leg,FVector(Leg.X,Leg.Y,-5.),1.,1.45,RGB(0x4E5869),8);
        City.Pole(Leg-Up(6.),Leg-FVector(0.,6.*Sign,3.2),.61,.61,Hue,6);
    }
}

static void CeilingMasts(FCity& City,FColor Hue)
{
    // Outside the two passes, a cable cradle suspends the high crossover.
    const FColor Lead=RGB(0x414B62),Porcelain=RGB(0xDFE7EC);
    const double Height=FInversion::Level+540./UE_DOUBLE_PI;
    for(double X:{-4425.,-4200.,-3955.})
    {
        for(double Sign:{-1.,1.})
        {
            const FVector Foot(X,3522.5+Sign*67.,-7.);
            const FVector Summit(X,3522.5+Sign*54.,Height+26.);
            City.Pole(Foot,Summit,3.08,1.56,Porcelain,8);
            City.Pole(Summit,Summit+Up(16.),1.6,.6,Hue,8);
            City.Pole(Summit+Up(16.),Summit+Up(16.8),.66,.51,Hue,6,EMat::Lamp);
            City.Pole(Foot+Up(9.),Foot+Up(18.),4.,4.,Lead,8);
            City.D.Wall(Foot+Up(72.),FVector(6.,6.,140.),FVector::ForwardVector,false);
            for(double D:{-97.,-51.,51.,97.})
            {
                const double Dist=FMath::Clamp((-3914.-X-D)/528.,0.,1.);
                const FVector Catch(X+D,3490.+65.*Ramp(0.,1.,Dist)+Sign*14.85,Height+.84);
                if(Catch.X< -4442.||Catch.X> -3914.) continue;
                City.Pole(Summit,Catch,.207,.207,Porcelain,5);
            }
        }
        const FVector A(X,3468.5,Height+26.),B(X,3576.5,Height+26.);
        City.Pole(A,B,1.51,1.51,Lead,8);
        City.Pole(A+Up(1.52),B+Up(1.52),.32,.32,Hue,4,EMat::Lamp);
    }
}

static void InversionLanes(FCity& City)
{
    const FColor Hues[]={RGB(0x1DF1C8),RGB(0xFA7747),RGB(0xBD85FF)};
    for(int32 Lane=0;Lane<FInversion::Count;++Lane)
    {
        const TArray<FInversionFrame> Path=FInversion::Path(Lane);
        const FColor Hue=Hues[Lane];
        double Distance=0.;
        int32 Crest=0;
        for(int32 I=1;I<Path.Num();++I)
        {
            const FInversionFrame& A=Path[I-1];
            const FInversionFrame& B=Path[I];
            if(!A.Gap)
            {
                AddStuntPatch(City.D,A,B);
                if(City.Owner) StuntSkin(City,A,B,Distance,Hue);
            }
            if(City.Owner)
            {
                if(Lane!=1 && (I%40==11||A.Gap||((I>1)&&Path[I-2].Gap))) StuntHalo(City,A,Hue);
                if(Lane==1 && (I%37==5) && A.P.Z<28.01)
                {
                    const FVector Leg=A.P-Up(1.75);
                    City.Pole(Leg,Leg-Up(34.),1.94,2.17,RGB(0x55647A),8);
                    for(double Sign:{-1.,1.})
                        City.Pole(Leg-Up(8.),Leg+FVector(0.,12.*Sign,.76),.88,.72,Hue,6);
                }
                if(Lane==1 && FMath::Abs(A.Q.GetForwardVector().Z)>.999 && I>Crest+20)
                {
                    Crest=I;
                    const FVector U=A.Q.GetRightVector();
                    for(double Sign:{-1.,1.})
                    {
                        const FVector Outer=A.P+U*(Sign*24.);
                        City.Pole(Outer,Outer-Up(A.P.Z+6.),1.66,2.8,Hue,8);
                        City.Pole(A.P+U*(Sign*15.),Outer,1.,1.,RGB(0xDFE7EC),8);
                    }
                }
            }
            Distance+=FVector::Dist(A.P,B.P);
        }
    }
    CeilingMasts(City,Hues[1]);
}

void FCity::InversionPoint()
{
    InversionHub();
    InversionLanes(*this);
}
}
}
