#include "IslandPrivate.h"

namespace OD::Aurora
{
double SpeedwaySlope(FVector P)
{
    const double X=FMath::Abs(P.X-2440.)-320.;
    const double Depth=X<0.?X:308.*FMath::Atan2(X,FMath::Abs(P.Y-3250.));
    return .398*Ramp(-137.,137.,Depth);
}

// A ruled strip twists while the oval transitions between straight and
// bank. Evaluate its continuous tangent plane at the tyre's ray contact,
// including the longitudinal rise of a wheel outside the centre line.
void SmoothBank(FGround& Ground,FVector Ray)
{
    const FVector P=Ground.Point;
    const double X=FMath::Abs(P.X-2440.)-320.,Y=FMath::Abs(P.Y-3250.);
    if(X< -137.) return;
    const double SX=P.X<2440.?-1.:1.,SY=P.Y<3250.?-1.:1.;
    const double R=X<0.?Y:FMath::Sqrt(X*X+Y*Y);
    const double Offset=R-308.;
    if(Offset< -19.01||Offset>21.01) return;
    const FVector Out=X<0.?FVector(0.,SY,0.):FVector(X*SX,Y*SY,0.)/R;
    const double Depth=X<0.?X:308.*FMath::Atan2(X,Y);
    const double T=FMath::Clamp((Depth+137.)/274.,0.,1.);
    const double Slope=.398*T*T*(3.-2.*T),Z=20.+Offset*Slope;
    if(FMath::Abs(P.Z-Z)>.1) return;
    const FVector Growth=X<0.?FVector(SX,0.,0.):FVector(Y*SX,-X*SY,0.)*(308./(R*R));
    const FVector Gradient=Out*Slope+Growth*(Offset*.398*6.*T*(1.-T)/274.);
    Ground.Normal=(Up(1.)-Gradient).GetSafeNormal();
    const FVector F=Right(Out);
    Ground.Tangent=(F+Up(F|Gradient)).GetSafeNormal();
    const double Den=Ray|Ground.Normal;
    if(Den<-.2) Ground.Point+=Ray*((Z-P.Z)*Ground.Normal.Z/Den);
}

void FCity::Speedway()
{
    constexpr int32 Count=432;
    constexpr double R=308.,Straight=640.,Arc=PI*R;
    const FColor White=RGB(0xE3E6DB),Steel=RGB(0x506276),Pale=RGB(0xABB9BD);
    const FColor Cyan=RGB(0x19BFB7),Red=RGB(0xF45434),Tar=RGB(0x484D55),PaintColor=RGB(0xF2BD41);
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    TArray<FVector> Path,Normals;
    for(int32 I=0;I<Count;++I)
    {
        double T=FMath::Fmod(180.+(2.*Straight+2.*Arc)*I/Count,2.*Straight+2.*Arc);
        const bool Back=T>=Straight+Arc;
        if(Back) T-=Straight+Arc;
        const double S=Back?-1.:1.;
        const FVector Origin(2440.,3250.,20.);
        const FVector N=T<Straight ? -South*S : Az((T-Straight)/R-.5*PI)*S;
        const double X=T<Straight ? T-320.:320.;
        Path.Add(Origin+East*(S*X)+N*R);
        Normals.Add(N+Up(SpeedwaySlope(Path.Last())));
    }
    const FVector Start=Path[0],FirstNormal=Normals[0];
    Path.Add(Start);
    Normals.Add(FirstNormal);
    Map.Roads.Add(Path);
    Map.RoadWidths.Add(38.f);
    for(int32 I=1;I<Path.Num();++I)
    {
        const FVector A=Path[I-1],B=Path[I],U=Normals[I-1],V=Normals[I];
        const FVector F=(B-A).GetSafeNormal2D();
        const double L=FVector::Dist2D(A,B);
        const FVector L1=A+U*19.,L2=B+V*19.,R1=A-U*19.,R2=B-V*19.;
        const int32 Strips=FMath::Abs(U.Z-V.Z)>.00001 ? 10:1;
        for(int32 Strip=0;Strip<Strips;++Strip)
        {
            const double T0=double(Strip)/Strips,T1=double(Strip+1)/Strips;
            const FVector P=FMath::Lerp(L1,R1,T0),Q=FMath::Lerp(L2,R2,T0);
            const FVector E=FMath::Lerp(L1,R1,T1),K=FMath::Lerp(L2,R2,T1);
            Quad(P,Q,K,E,Tar,EMat::Road);
            D.Floor(P,Q,K,E);
            if(Owner)
            {
                auto& Vertices=Section(P,EMat::Road).ProcVertexBuffer;
                Vertices.Last(3).UV1=Vertices.Last(2).UV1=FVector2D(T0*4.-2.,1.);
                Vertices.Last(1).UV1=Vertices.Last(0).UV1=FVector2D(T1*4.-2.,1.);
            }
        }
        const auto Band=[&](double Offset,double Width,FColor Hue)
        {
            const FVector P=A+U*Offset+Up(.033),Q=B+V*Offset+Up(.033);
            Quad(P+U*(Width*.5),Q+V*(Width*.5),Q-V*(Width*.5),P-U*(Width*.5),Hue,EMat::Road);
            RoadMask(P+U*(Width*.5),1.,-2.,-2.);
        };
        Band(18.4,.29,White);
        Band(-18.4,.35,PaintColor);
        if(I%2) for(double Lane:{-9.36,0.,9.36}) Band(Lane,.20,White);

        const FVector OuterA=A+U*21.,OuterB=B+V*21.;
        const FVector InnerA=R1-U.GetSafeNormal2D()*9.,InnerB=R2-V.GetSafeNormal2D()*9.;
        Quad(OuterA,OuterB,L2,L1,I%2?Red:White);
        D.Floor(OuterA,OuterB,L2,L1);
        Quad(R1,R2,InnerB,InnerA,I%36<4?Cyan:Steel,EMat::Road);
        D.Floor(R1,R2,InnerB,InnerA);
        for(double S:{-1.,1.})
        {
            const FVector P=S>0.?OuterA:InnerA,Q=S>0.?OuterB:InnerB;
            FVector Toe=A+U.GetSafeNormal2D()*(S*43.),Foot=B+V.GetSafeNormal2D()*(S*43.);
            Toe.Z=D.Bed(Toe.X,Toe.Y)-.06;
            Foot.Z=D.Bed(Foot.X,Foot.Y)-.06;
            Quad(P,Q,Foot,Toe,S>0.?Pale:RGB(0x87A057));
            D.Floor(P,Q,Foot,Toe,ESurface::Gravel);
        }
        // An open access point on the seaward straight leaves a way back in.
        const bool Entry=(A.Y<3000.&&A.X>2410.&&A.X<2640.)||
            (A.Y>3510.&&A.X>2414.&&A.X<2586.);
        if(!Entry)
        {
            Quad(OuterA,OuterA+Up(1.34),OuterB+Up(1.34),OuterB,Pale);
            D.Wall((OuterA+OuterB)*.5+Up(.61),FVector(L+.45,.45,1.5),F,false);
            const FVector In=Right(F)*.045;
            Quad(OuterA+In+Up(.51),OuterA+In+Up(.88),OuterB+In+Up(.88),OuterB+In+Up(.51),
                 I%18<9 ? Red:Steel);
            if(I%5==0)
                Box(OuterA+Up(1.40),FVector(2.5,.39,.19),Cyan,EMat::Lamp,F);
        }
        if(I%20==0&&!Entry)
        {
            const FVector Root=OuterA+U.GetSafeNormal2D()*.7-Up(.5);
            Light(Root,Right(F),13.);
            Board(Root+Up(4.29),-F,4.14,1.57,*FString::Printf(TEXT("%02d"),I/20),Steel,White);
        }
    }

    for(double S:{-1.,1.})
        Solid(Start+South*(S*22.)+Up(6.),FVector(.83,.83,15.),Steel,EMat::Matte,East,false);
    Box(Start+Up(12.6),FVector(1.2,46.,1.2),Steel,EMat::Matte,East,true);
    Board(Start-East*.83+Up(12.6),-East,43.,4.1,TEXT("EMBANKMENT SPEEDWAY"),Steel,White);
    Board(Start+East*.83+Up(12.6),East,43.,4.1,TEXT("PORT AURORA"),Steel,Cyan);
    for(int32 I=-18;I<=18;++I)
        for(int32 J=0;J<2;++J)
        {
            const FVector Q=Start+South*I+East*(J-.5)+Up(.04);
            Stripe(Q-East*.5,Q+East*.5,1.,(I+J)%2?White:Steel);
        }
    // An inner staging pad for the pit entrance.
    const FVector Pit(2440.,2973.,19.962);
    Box(Pit-Up(6.5),FVector(224.,28.,13.),Steel,EMat::Road);
    D.Wall(Pit-Up(7.),FVector(223.,28.,11.),East,false);
    D.Floor(Pit-East*112.-South*14.,Pit+East*112.-South*14.,
            Pit+East*112.+South*14.,Pit-East*112.+South*14.);
    for(int32 I=-3;I<=3;++I)
    {
        const FVector Bay=Pit+East*(I*30.)+South*8.;
        Solid(Bay+Up(4.),FVector(28.,10.,8.),Pale);
        Box(Bay-South*5.19+Up(3.1),FVector(21.,.48,6.18),Steel);
        Box(Bay+Up(8.08),FVector(29.,14.,.81),I%2?Red:Cyan);
        Text(Bay-South*5.6+Up(3.),-South,*FString::Printf(TEXT("0%d"),I+4),2.7,White);
    }
}
}
