#include "IslandBelvederePrivate.h"

namespace OD::Aurora::Belvedere
{
namespace
{
double GradeChange(double S,double A,double B)
{
    constexpr double E=.175;
    const double X=FMath::Clamp((S-A)/(B-A),0.,1.);
    if(X<E) return .5*X*X/E/(1.-E);
    if(X>1.-E) return 1.-.5*(1.-X)*(1.-X)/E/(1.-E);
    return (X-.5*E)/(1.-E);
}

double Elevation(double S)
{
    return 36.-14.*GradeChange(S,28.,243.)+40.*GradeChange(S,241.,696.)
        -41.*GradeChange(S,696.,1214.)+26.*GradeChange(S,1220.,1620.)
        +32.*GradeChange(S,1620.,2190.)-60.*GradeChange(S,2590.,3192.)
        +30.*GradeChange(S,3193.,3700.)-19.*GradeChange(S,3700.,4065.)
        -12.*GradeChange(S,4220.,4650.)+14.*GradeChange(S,4650.,5000.)
        -6.*GradeChange(S,5000.,5340.)+10.*GradeChange(S,5630.,5890.);
}

struct FLane
{
    TArray<FVector> P,Side;
    TArray<double> S;
    explicit FLane(bool Loop)
    {
        if(Loop)
            P=Ribbon({
            {6970.,140.,0.},{6970.,26.,0.},{6920.,-127.,0.},{6990.,-330.,0.},
            {7060.,-472.,0.},{7020.,-606.,0.},{6860.,-717.,0.},{6650.,-700.,0.},
            {6570.,-592.,0.},{6560.,-458.,0.},{6460.,-388.,0.},{6300.,-418.,0.},
            {6130.,-451.,0.},{6038.,-391.,0.},{6060.,-308.,0.},{6170.,-265.,0.},
            {6300.,-264.,0.},{6400.,-228.,0.},{6392.,-152.,0.},{6260.,-83.,0.},
            {6130.,-63.,0.},{6060.,55.,0.},{6110.,167.,0.},{6220.,189.,0.},
            {6350.,106.,0.},{6450.,132.,0.},{6480.,258.,0.},{6450.,428.,0.},
            {6300.,507.,0.},{6150.,485.,0.},{6040.,548.,0.},{6012.,681.,0.},
            {6100.,751.,0.},{6240.,756.,0.},{6440.,696.,0.},{6610.,666.,0.},
            {6770.,715.,0.},{6920.,737.,0.},{7010.,662.,0.},{7010.,512.,0.},
            {6970.,405.,0.},{6970.,273.,0.}
            },true,4.);
        else
            P=Ribbon({
                {6090.,1140.,0.},{6320.,1140.,0.},{6640.,1140.,0.},{6787.,1140.,0.},
                {6910.,1140.,0.},{7050.,1140.,0.},{7140.,1100.,0.},{7190.,1010.,0.},
                {7190.,930.,0.},{7190.,771.,0.},{7150.,655.,0.},{7060.,609.,0.},{7019.,609.,0.}
            },false,5.);
        const int32 N=P.Num()-1;
        const auto Wrap=[&](int32 I)
        {
            return Loop?(I+N)%N:FMath::Clamp(I,0,N);
        };
        for(int32 Pass=0;Pass<(Loop?3:2);++Pass)
        {
            const auto Prev=P;
            for(int32 I=Loop?0:1;I<N;++I)
            {
                const int32 Reach=Loop?6:FMath::Min3(6,I,N-I);
                FVector Sum=FVector::ZeroVector;
                for(int32 K=-Reach;K<=Reach;++K) Sum+=Prev[Wrap(I+K)]*(Reach+1-FMath::Abs(K));
                P[I]=Sum/double((Reach+1)*(Reach+1));
            }
            if(Loop) P[N]=P[0];
        }
        double Along=0.;
        for(int32 I=0;I<=N;++I)
        {
            if(I) Along+=FVector::Dist2D(P[I-1],P[I]);
            S.Add(Along);
            P[I].Z=Loop?Elevation(Along):32.-16.*Ramp(708.,970.,Along)+10.*Ramp(1260.,1570.,Along);
        }
        for(int32 I=0;I<=N;++I)
        {
            const FVector A=P[Wrap(I-4)],B=P[I],C=P[Wrap(I+4)];
            const double K=2.*((B-A).GetSafeNormal2D()^(C-B).GetSafeNormal2D()).Z/FMath::Max(1.,FVector::Dist2D(A,C));
            const double Gate=Ramp(33.,91.,FMath::Abs(S[I]-5513.))*Ramp(109.,195.,FMath::Abs(S[I]-2310.));
            const double Tilt=Loop?FMath::Clamp(-9.1*K,-.103,.103)*Gate:0.;
            Side.Add(Right(P[Wrap(I+1)]-P[Wrap(I-1)]).GetSafeNormal2D()+Up(Tilt));
        }
    }
};

const FLane& Drive(bool Loop)
{
    static const FLane Feeder(false),Rally(true);
    return Loop?Rally:Feeder;
}

void Pave(FDowns& Downs,bool Loop)
{
    FCity& City=Downs.City;
    FIslandData& Land=Downs.Land;
    const auto& R=Drive(Loop);
    const double Width=Loop?8.25:7.;
    City.Map.Roads.Add(R.P);
    City.Map.RoadWidths.Add(float(2.*Width));

    const FColor Tarmac=RGB(0x535252),Pale=RGB(0xB49E76),Ochre=RGB(0xA97F43);
    const FVector Lift=Up(.043),Mark=Up(.084);
    for(int32 I=1;I<R.P.Num();++I)
    {
        const FVector A=R.P[I-1],B=R.P[I],U=R.Side[I-1],V=R.Side[I],P=(A+B)*.5;
        const double S=(R.S[I-1]+R.S[I])*.5;
        if(!Loop&&B.X<6787.) continue;
        const FVector L=A-U*Width,G=B-V*Width,H=B+V*Width,Q=A+U*Width;
        Land.BankedFloor(L,G,H,Q);
        const bool Junction=Loop?FMath::Abs(S-5513.)<19.:S>1654.;
        const FVector Rise=Loop?Lift:Up(.018);
        City.Quad(L+Rise,G+Rise,H+Rise,Q+Rise,Tarmac,EMat::Road);
        City.RoadMask(L+Rise,1.38,1.,1.);
        if(!Junction&&I%3) City.RoadLine(A+Mark,B+Mark,.141,Downs.Cream);
        const bool Gallery=Loop&&P.X>6160.&&P.X<6320.&&P.Y< -258.&&P.Y> -278.;
        const bool Arch=!Loop&&P.X>7160.&&P.Y>927.&&P.Y<1013.;
        for(double Sign:{-1.,1.})
        {
            if((Junction&&(!Loop||Sign>0.))||(Gallery&&Sign>0.)) continue;
            const FVector Start=A+U*(Width*Sign),End=B+V*(Width*Sign);
            const FVector Edge=Start+U*(Sign*1.82),Next=End+V*(Sign*1.82);
            const FVector Far=Edge+U*(Sign*9.32),Last=Next+V*(Sign*9.32);
            const FVector Foot(Far.X,Far.Y,Land.Bed(Far.X,Far.Y)-.124),Toe(Last.X,Last.Y,Land.Bed(Last.X,Last.Y)-.124);
            const bool Cliff=Edge.Z-Foot.Z>4.8;
            City.RoadLine(Start-U*(Sign*.37)+Mark,End-V*(Sign*.37)+Mark,.185,Downs.White);
            if(Sign>0.)
            {
                City.Quad(Start,End,Next,Edge,Pale);
                City.Quad(Edge,Next,Toe,Foot,Downs.Lawn);
            }
            else
            {
                City.Quad(End,Start,Edge,Next,Pale);
                City.Quad(Next,Edge,Foot,Toe,Downs.Lawn);
            }
            Land.BankedFloor(Start,End,Next,Edge,ESurface::Gravel);
            Land.Floor(Edge,Next,Toe,Foot,ESurface::Gravel);
            if(!Loop||Cliff||FMath::Abs(U.Z)>.087)
            {
                Downs.Rail(Edge,Next,Arch||I%7?Downs.Stone:Ochre);
                if(I%4==0) City.Box(Edge+Up(1.02),FVector(.29,.29,.17),Downs.Gold,EMat::Lamp);
            }
        }
    }
}

void Underpass(FDowns& V)
{
    FCity& City=V.City;
    const FVector C(7192.,970.,16.),F=V.East,R=V.South;
    // Retaining walls carry the high bank across the old service lane.
    // Keep an open central tunnel and light both directions.
    for(double S:{-1.,1.})
    {
        const FVector Side=C+F*(13.47*S);
        City.bMasonry=true;
        City.Solid(Side+Up(7.18),FVector(5.81,61.6,20.68),V.Brick,EMat::Matte,F,false);
        City.bMasonry=false;
        City.Box(Side-F*(S*2.99)+Up(1.33),FVector(.34,62.3,2.71),V.Stone);
        City.Box(Side-F*(S*3.16)+Up(2.76),FVector(.16,62.4,.184),V.Gold,EMat::Lamp);
        for(int32 J=-3;J<=3;++J)
        {
            const FVector Lamp=Side-F*(S*3.61)+R*(J*8.94)+Up(7.38);
            City.Box(Lamp,FVector(.62,2.63,.39),V.Cream,EMat::Lamp,F,true);
        }
        const FVector Portal=C+R*(S*30.83);
        for(double T:{-1.,1.})
        {
            const FVector Pier=Portal+F*(T*17.17);
            City.Solid(Pier+Up(7.44),FVector(12.,3.11,19.37),V.Stone,EMat::Matte,F,false);
            for(int32 K=0;K<5;++K)
                City.Box(Pier+Up(1.92+3.24*K),FVector(12.54,3.55,.32),V.Cream);
        }
        City.Board(Portal+R*(S*.51)+Up(14.79),R*S,21.66,2.24,S>0.?TEXT("BELVEDERE  ESTATE"):TEXT("PADDOCK"),V.Emerald,V.Cream);
    }
    City.Solid(C+Up(14.58),FVector(30.76,61.46,2.84),V.Slate,EMat::Matte,F,false);
    for(int32 I=0;I<18;++I)
    {
        const auto Point=[&](int32 K)
        {
            const double T=K*PI/18.;
            return C+F*(10.68*FMath::Cos(T))+Up(6.86+6.46*FMath::Sin(T));
        };
        const FVector A=Point(I),B=Point(I+1);
        City.Quad(A-R*30.88,B-R*30.88,B+R*30.88,A+R*30.88,V.Stone);
        for(double S:{-1.,1.})
        {
            const FVector L=A+R*(S*30.88),M=B+R*(S*30.88);
            City.Quad(L,M,FVector(M.X,M.Y,29.46),FVector(L.X,L.Y,29.46),I%2?V.Cream:V.Stone);
            City.Pole(L,M,.23,.23,V.Cream,5);
        }
    }
    for(int32 J=-2;J<=2;++J)
    {
        const FVector Center=C+R*(J*12.29)+Up(12.96);
        City.Box(Center,FVector(4.13,.37,.31),V.Cream,EMat::Lamp,F,true);
        if(City.Owner) V.Land.StreetLight(Center-Up(.31),V.Cream,1511.f,28.f);
    }
}
}

double EstateTilt(int32 I)
{
    return Drive(true).Side[I].Z;
}

void Museum(FDowns& V);

void Estate(FDowns& V)
{
    Pave(V,false);
    Pave(V,true);
    Underpass(V);
    // The gravel forecourt is reached from the flat upper bend.
    V.City.Slab(FVector(6240.,-217.,78.37),FVector(160.,90.,1.26),V.Gravel);
    Museum(V);
}

void EstateTerrain(FCity& City)
{
    constexpr int32 XStart=564,YStart=166,Cols=76,Rows=112;
    struct FNearest { double Distance=120.,Z=0.; };
    TArray<FNearest> Field;
    Field.SetNum(Cols*Rows);
    for(bool Loop:{false,true})
    {
        const auto& R=Drive(Loop);
        for(int32 K=0;K<R.P.Num();++K)
        {
            const FVector& P=R.P[K];
            if(!Loop&&P.X<6760.) continue;
            const int32 X=FMath::RoundToInt((P.X-X0)/Grid)-XStart,Y=FMath::RoundToInt((P.Y-Y0)/Grid)-YStart;
            for(int32 J=FMath::Max(0,Y-5);J<=FMath::Min(Y+5,Rows-1);++J)
                for(int32 I=FMath::Max(0,X-5);I<=FMath::Min(X+5,Cols-1);++I)
                {
                    const FVector Delta(X0+(XStart+I)*Grid-P.X,Y0+(YStart+J)*Grid-P.Y,0.);
                    const double Dist=Delta.Size2D();
                    auto& Info=Field[I+Cols*J];
                    if(Dist>=Info.Distance) continue;
                    Info.Distance=Dist;
                    Info.Z=P.Z-2.59+FMath::Clamp(Delta|R.Side[K],-13.,13.)*R.Side[K].Z;
                }
        }
    }
    for(int32 J=0;J<Rows;++J)
        for(int32 I=0;I<Cols;++I)
        {
            const auto& Info=Field[I+Cols*J];
            if(Info.Distance>95.) continue;
            const int32 X=I+XStart,Y=J+YStart;
            float& Height=City.D.Height[X+Y*(NX+1)];
            const double U=X0+X*Grid,V=Y0+Y*Grid;
            const double Court=Ramp(6130.,6160.,U)*Ramp(6350.,6320.,U)
                               *Ramp(-316.,-272.,V)*Ramp(-133.,-173.,V);
            const double Z=FMath::Lerp(double(Height),Info.Z,Ramp(92.,29.,Info.Distance));
            Height=float(FMath::Lerp(Z,77.38,Court));
        }
}

#if !UE_BUILD_SHIPPING
void EstateAudit(FIsland& Island)
{
    const auto& Loop=Drive(true);
    double Length=0.;
    for(int32 I=1;I<Loop.P.Num();++I)
        Length+=FVector::Dist(Loop.P[I-1],Loop.P[I]);
    int32 Stalls=0;
    for(int32 K=0;K<10;++K)
    {
        FVector P(6400.+10.*(K%5),K<5?1124.:1156.,32.09),Velocity=FVector::ZeroVector;
        const auto Floor=Island.Probe(P+Up(1.),FVector::DownVector,1.5f);
        if(Floor.Hit&&FMath::Abs(Floor.Point.Z-32.)<.03&&!Island.Resolve(P,Velocity,1.25f,2.41f)) ++Stalls;
    }
    const FVector Center(7192.,970.,0.);
    const auto Base=Island.Probe(Center+Up(18.),FVector::DownVector,4.f);
    const auto Road=Island.Probe(Center+Up(65.),FVector::DownVector,33.f);
    const bool Tunnel=Base.Hit&&Road.Hit&&FMath::Abs(Base.Point.Z-16.)<.1&&Road.Point.Z>36.;
    UE_LOG(LogTemp,Display,TEXT("OD_ESTATE lap=%.4f stands=%d/10 tunnel=%d levels=%.2f/%.2f"),Length,Stalls,Tunnel,
           Base.Point.Z,Road.Point.Z);
}
#endif
}
