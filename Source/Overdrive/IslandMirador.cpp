#include "IslandMirador.h"

namespace OD::Aurora::Mirador
{
namespace
{
double Profile(double S)
{
    // Separate the broad fall line from short suspension and jump features.
    const double Hill=Peak-26.*Ramp(7.,227.,S)-19.*Ramp(214.,489.,S)
        -6.*Ramp(493.,701.,S)-36.*Ramp(695.,1027.,S)-26.*Ramp(1030.,1240.,S)
        -24.*Ramp(1248.,1535.,S)-19.*Ramp(1600.,1820.,S)-12.*Ramp(1810.,2019.,S)
        -8.96*Ramp(2022.,2150.,S);
    const auto Kick=[&](double Lip,double H)
    {
        const double Rise=FMath::Clamp((S-Lip+10.8)/10.8,0.,1.);
        return H*(Rise*Rise-Ramp(Lip+3.,Lip+22.,S));
    };
    const auto Step=[&](double Lip,double H)
    {
        return H*(Ramp(Lip-35.,Lip,S)-Ramp(Lip,Lip+7.8,S));
    };
    double Whoops=0.;
    for(double Center:{289.,303.,317.,331.,1347.,1361.,1375.,1389.})
        Whoops+=.56*Ramp(7.,0.,FMath::Abs(S-Center));
    return Hill+Whoops+Kick(36.,1.81)+Kick(431.,2.01)+Kick(706.,1.94)+Kick(1818.,2.17)
           +Step(965.,2.21)+Step(1531.,2.03);
}

bool Bridge(bool Trail,double S)
{
    if(!Trail) return S>151.&&S<230.;
    return (S>389.&&S<516.)||(S>1116.&&S<1248.)||(S>1707.&&S<1814.);
}

struct FPath
{
    TArray<FVector> P,Across;
    TArray<double> Meter;
    double Half=0.;
    FPath(const TArray<FVector>& Points,bool Trail):P(Ribbon(Points,false,Trail?1.72:3.8)),Half(Trail?5.4:7.)
    {
        double S=0.;
        for(int32 I=0;I<P.Num();++I)
        {
            if(I) S+=FVector::Dist2D(P[I],P[I-1]);
            P[I].Z=Trail?Profile(S):155.+26.*Ramp(19.,237.,S);
            Meter.Add(S);
        }
        for(int32 I=0;I<P.Num();++I)
        {
            const FVector U=P[FMath::Max(0,I-4)],V=P[FMath::Min(P.Num()-1,I+4)];
            const double Curvature=2.*((P[I]-U).GetSafeNormal2D()^(V-P[I]).GetSafeNormal2D()).Z/
                                   FMath::Max(1.,FVector::Dist2D(U,V));
            const double Camber=Trail?FMath::Clamp(-1.87*Curvature,-.079,.079)*Ramp(2140.,2100.,Meter[I]):0.;
            Across.Add(Right(P[FMath::Min(P.Num()-1,I+1)]-P[FMath::Max(0,I-1)]).GetSafeNormal2D()+Up(Camber));
        }
    }
};

const FPath& Path(bool Trail)
{
    static const FPath Link({
            {10.,1210.,0.},{10.,1235.,0.},{29.,1252.,0.},{60.,1261.,0.},
            {80.,1277.,0.},{80.,1303.,0.},{52.,1318.,0.},{21.,1315.,0.},
            {-4.,1305.,0.},{-42.,1305.,0.},{-87.,1305.,0.},{-146.,1305.,0.}
    },false);
    static const FPath Slope({
            {-146.,1305.,0.},{-197.,1305.,0.},{-239.,1298.,0.},{-259.,1271.,0.},
            {-247.,1246.,0.},{-213.,1245.,0.},{-187.,1234.,0.},{-185.,1209.,0.},
            {-220.,1198.,0.},{-273.,1199.,0.},{-318.,1187.,0.},{-341.,1165.,0.},
            {-341.,1129.,0.},{-336.,1090.,0.},{-313.,1054.,0.},{-322.,1021.,0.},
            {-371.,1002.,0.},{-419.,1038.,0.},{-489.,1040.,0.},{-516.,1009.,0.},
            {-548.,987.,0.},{-585.,1005.,0.},{-605.,1053.,0.},{-616.,1104.,0.},
            {-612.,1156.,0.},{-611.,1194.,0.},{-630.,1221.,0.},{-663.,1224.,0.},
            {-691.,1186.,0.},{-689.,1147.,0.},{-657.,1104.,0.},{-657.,1058.,0.},
            {-681.,1016.,0.},{-706.,978.,0.},{-686.,944.,0.},{-644.,925.,0.},
            {-605.,884.,0.},{-619.,848.,0.},{-650.,846.,0.},{-694.,883.,0.},
            {-720.,873.,0.},{-737.,840.,0.},{-716.,805.,0.},{-672.,778.,0.},
            {-634.,759.,0.},{-593.,746.,0.},{-579.,710.,0.},{-617.,690.,0.},
            {-660.,703.,0.},{-700.,688.,0.},{-711.,655.,0.},{-710.,627.,0.},
            {-710.,600.,0.}
    },true);
    return Trail?Slope:Link;
}

bool Deck(double X,double Y)
{
    return X>= -164.&&X<= -41.&&Y>=1251.&&Y<=1354.;
}
}

bool Reserved(FVector P,double Buffer)
{
    if(P.X< -790.-Buffer||P.X>117.+Buffer||P.Y<594.-Buffer||P.Y>1370.+Buffer) return false;
    if(Deck(P.X,P.Y)) return true;
    for(bool Trail:{false,true})
    {
        const auto& Road=Path(Trail);
        const double Bound=FMath::Square(Road.Half+Buffer+3.);
        for(const FVector& V:Road.P)
            if(FVector::DistSquared2D(V,P)<Bound) return true;
    }
    return false;
}

void Earthworks(FCity& City)
{
    // A local pass follows the mountain trail without lifting Mirador Pass
    // beneath its timber flyover. Keep the sidewalks at the city exit level.
    constexpr int32 Width=49,Rows=42;
    constexpr int32 XStart=230,YStart=240;
    struct FCellInfo { double Sep=100.,Z=0.,Cap=10000.; bool Elevated=false; };
    TArray<FCellInfo> Patch;
    Patch.SetNum(Width*Rows);
    const auto Visit=[&](const FVector& P,int32 Radius,const auto& Op)
    {
        const int32 U=FMath::RoundToInt((P.X-X0)/Grid)-XStart,V=FMath::RoundToInt((P.Y-Y0)/Grid)-YStart;
        for(int32 J=FMath::Max(0,V-Radius);J<=FMath::Min(Rows-1,V+Radius);++J)
            for(int32 I=FMath::Max(0,U-Radius);I<=FMath::Min(Width-1,U+Radius);++I)
            {
                const FVector Q(X0+Grid*(XStart+I),Y0+Grid*(YStart+J),0.);
                Op(Patch[I+J*Width],FVector::Dist2D(P,Q));
            }
    };
    for(bool Trail:{false,true})
    {
        const FPath& Track=Path(Trail);
        for(int32 I=0;I<Track.P.Num();++I)
        {
            const FVector P=Track.P[I];
            const bool Free=Bridge(Trail,Track.Meter[I]);
            Visit(P,3,[&](FCellInfo& Cell,double Distance)
            {
                if(Distance<Cell.Sep)
                {
                    Cell.Sep=Distance;
                    Cell.Z=P.Z-(Trail?2.38:1.94);
                    Cell.Elevated=Free;
                }
                // Bound every grid point whose triangle can touch pavement.
                if(Distance<30.+Track.Half) Cell.Cap=FMath::Min(Cell.Cap,P.Z-.92);
            });
        }
    }
    for(const FVector& P:City.Scenic[0].Points)
        Visit(P,3,[&](FCellInfo& Cell,double Distance)
        {
            if(Distance<42.) Cell.Cap=FMath::Min(Cell.Cap,P.Z-1.06);
        });
    for(int32 J=0;J<Rows;++J)
        for(int32 I=0;I<Width;++I)
        {
            const int32 X=XStart+I,Y=YStart+J;
            const double WX=X0+Grid*X,WY=Y0+Grid*Y;
            if(WY<=620.||WX<= -760.) continue;
            const FCellInfo& Info=Patch[I+J*Width];
            if(Info.Sep>=48.&&!Deck(WX,WY)) continue;
            float& H=City.D.Height[X+Y*(NX+1)];
            const double Blend=Ramp(48.,17.,Info.Sep);
            const double Base=Info.Elevated?double(H):FMath::Lerp(double(H),Info.Z,Blend);
            const double Upper=Deck(WX,WY)?175.:260.;
            H=float(FMath::Min3(Base,Upper,Info.Cap));
        }
}

void FHill::Rail(FVector A,FVector B,bool Wood,bool Reflector)
{
    const FVector F=(B-A).GetSafeNormal2D();
    const double L=FVector::Dist2D(A,B);
    City.Quad(A-Up(.42),B-Up(.42),B+Up(.31),A+Up(.31),Wood?Timber:Steel);
    City.Pole(A+Up(1.08),B+Up(1.08),.13,.13,Wood?Birch:Steel,5);
    City.Box(A+Up(.64),FVector(.22,.22,1.29),Wood?Loam:Navy,EMat::Matte,F);
    Data.Wall((A+B)*.5+Up(.56),FVector(L+.24,.41,1.68),F,false);
    if(Reflector) City.Box(A+Up(1.21),FVector(.28,.32,.154),Sun,EMat::Lamp,F);
}

void FHill::Pave(bool Trail)
{
    const FPath& Track=Path(Trail);
    City.Map.Roads.Add(Track.P);
    City.Map.RoadWidths.Add(float(Track.Half*2.));
    for(int32 I=1;I<Track.P.Num();++I)
    {
        const FVector A=Track.P[I-1],B=Track.P[I],F=(B-A).GetSafeNormal2D();
        const FVector U=Track.Across[I-1],V=Track.Across[I];
        const FVector L=A-U*Track.Half,G=B-V*Track.Half,H=B+V*Track.Half,R=A+U*Track.Half;
        const double S=(Track.Meter[I]+Track.Meter[I-1])*.5;
        const bool Span=Bridge(Trail,S);
        const bool Wood=Span&&Trail;
        const bool Plaza=!Trail&&S>270.;
        const bool RoadExit=Trail&&S>2160.;
        const ESurface Surface=!Trail||RoadExit?ESurface::Asphalt:Wood?ESurface::Gravel:ESurface::Dirt;
        const FVector Lift=Up(.033);
        if(Wood)
        {
            City.Quad(L+Lift,G+Lift,H+Lift,R+Lift,I%3?Timber:Birch);
            for(int32 J=0;J<4;++J)
                City.Stripe(FMath::Lerp(L,G,J*.25)+Up(.044),FMath::Lerp(R,H,J*.25)+Up(.044),.043,Loam);
        }
        else
        {
            City.Quad(L+Lift,G+Lift,H+Lift,R+Lift,Trail&&!RoadExit?Clay:Asphalt,EMat::Road);
            City.RoadMask(L+Lift,Trail?Track.Half:1.2,Trail?-1.:1.,Trail?-1.:1.);
        }
        Data.BankedFloor(L,G,H,R,Surface);
        if(Span)
        {
            const FVector Drop=Up(.83);
            City.Quad(R-Drop,H-Drop,G-Drop,L-Drop,Dark);
            if(I%(Trail?16:7)==0&&City.Open(A,9.,29,29))
            {
                const double Tall=A.Z-Data.Bed(A.X,A.Y);
                if(Tall>1.5)
                {
                    City.Solid(A-Up(Tall*.5+.94),FVector(1.72,4.63,Tall),Steel,EMat::Matte,F,false);
                    City.Box(A-Up(1.52),FVector(2.41,Track.Half*2.+1.2,1.62),Navy,EMat::Metal,F,true);
                }
            }
        }
        for(double Side:{-1.,1.})
        {
            const FVector Q=A+U*(Side*Track.Half),T=B+V*(Side*Track.Half);
            if(!Trail&&!Plaza&&S>14.)
                City.RoadLine(Q-U*(Side*.51)+Up(.067),T-V*(Side*.51)+Up(.067),.19,Milk);
            if(Span)
            {
                City.Quad(Q-Up(.83),T-Up(.83),T,Q,Wood?Loam:Steel);
                Rail(Q,T,Wood,I%5==0);
                continue;
            }
            if(Plaza||RoadExit||(!Trail&&S<13.)) continue;
            const FVector Shoulder=Q+U*(Side*1.61),Next=T+V*(Side*1.61);
            const FVector P=Shoulder+U*(Side*6.92),M=Next+V*(Side*6.92);
            const FVector End(P.X,P.Y,Data.Bed(P.X,P.Y)-.11),Foot(M.X,M.Y,Data.Bed(M.X,M.Y)-.11);
            const FColor Rim=Trail?Loam:Shale;
            if(Side>0.)
            {
                City.Quad(Q,T,Next,Shoulder,Rim);
                City.Quad(Shoulder,Next,Foot,End,Shale);
            }
            else
            {
                City.Quad(T,Q,Shoulder,Next,Rim);
                City.Quad(Next,Shoulder,End,Foot,Shale);
            }
            Data.Floor(Q,T,Next,Shoulder,ESurface::Gravel);
            Data.Floor(Shoulder,Next,Foot,End,ESurface::Gravel);
            if((Q.Z-End.Z)>7.8&&S>14.)
                Rail(Shoulder,Next,Trail,I%6==0);
        }
    }
}

void Lookout(FHill& Hill);
void TrailArt(FHill& Hill,const TArray<FVector>& Across,const TArray<double>& Meter);

void Build(FCity& City)
{
    FHill Hill{City,City.D};
    Hill.Pave(false);
    Hill.Pave(true);
    City.Slab(FVector(-99.,1305.,180.08),FVector(106.,84.,1.78),RGB(0x686E70));
    Lookout(Hill);
    TrailArt(Hill,Path(true).Across,Path(true).Meter);
}
}
