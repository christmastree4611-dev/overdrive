#include "IslandSakura.h"
#include "IslandBelvedere.h"

namespace OD::Aurora::Sakura
{
namespace
{
constexpr double Half=11.;
TArray<FVector> BuildCircuit()
{
    TArray<FVector> Samples=Ribbon({
        {6420.,2550.,28.08},{6600.,2550.,28.08},{6780.,2550.,28.08},{6860.,2550.,28.08},
        {6940.,2536.,28.50},{7000.,2460.,31.},{6980.,2360.,38.},{6850.,2280.,48.},{6650.,2230.,59.},
        {6500.,2110.,59.},{6470.,1980.,47.},{6470.,1880.,44.},{6470.,1780.,44.},
        {6520.,1690.,44.},{6650.,1660.,47.},{6820.,1700.,58.},{6970.,1840.,78.},
        {7150.,1880.,92.},{7310.,1830.,94.},{7460.,1890.,82.},{7550.,2030.,65.},
        {7540.,2200.,52.},{7420.,2380.,44.},{7380.,2510.,48.},{7450.,2660.,52.},
        {7560.,2840.,46.},{7580.,3060.,27.},{7500.,3200.,18.},{7350.,3270.,12.},
        {7210.,3230.,11.},{7080.,3180.,15.},{6970.,3200.,20.},{6920.,3320.,21.},
        {6990.,3470.,18.},{7150.,3610.,12.},{7180.,3730.,13.},{7090.,3840.,18.},
        {6930.,3890.,24.},{6710.,3890.,32.},{6520.,3840.,46.},{6410.,3720.,55.},
        {6320.,3480.,68.},{6220.,3340.,70.},{6100.,3260.,62.},{6040.,3140.,57.},
        {6100.,3000.,51.},{6210.,2890.,49.},{6230.,2790.,41.},{6200.,2660.,33.},
        {6240.,2587.,29.3},{6300.,2555.,28.54},{6370.,2550.,28.08}
    },true,5.);
    // Level the junction with the eastbound Pacific viaduct.
    for(FVector& P:Samples)
        if(P.X>7460.&&FMath::Abs(P.Y-2030.)<80.)
            P.Z=FMath::Lerp(65.,P.Z,Ramp(17.,80.,FMath::Abs(P.Y-2030.)));
    return Samples;
}

const TArray<FVector>& Circuit()
{
    static const TArray<FVector> Path=BuildCircuit();
    return Path;
}

TArray<FVector> Crossing(const FCity& City)
{
    const auto& Spine=City.Map.Roads[FBelvedere::Access];
    FVector P=Spine[0];
    for(const FVector& Q:Spine)
        if(FMath::Abs(Q.Y-1880.)<FMath::Abs(P.Y-1880.)) P=Q;
    P.Y=1880.;
    TArray<FVector> Road=Ribbon({P,{6280.,1880.,0.},{6380.,1880.,0.},{6470.,1880.,44.}},false,5.);
    for(FVector& Q:Road) Q.Z=FMath::Lerp(P.Z,44.,Ramp(P.X+21.,6440.,Q.X));
    return Road;
}

void Raceway(FCity& City,const TArray<FVector>& Path,bool Link)
{
    City.Map.Roads.Add(Path);
    City.Map.RoadWidths.Add(float(2.*Half));
    const int32 N=Path.Num()-1;
    TArray<FVector> Sides;
    for(int32 I=0;I<=N;++I)
        Sides.Add(Link?FVector::RightVector:Right(Path[(I+1)%N]-Path[(I+N-1)%N]).GetSafeNormal2D());
    const FColor Ivory=RGB(0xFEF3DA),Gold=RGB(0xF3AE45),Red=RGB(0xBE3920),Ink=RGB(0x322B33);
    const FVector Paint=Up(.052);
    for(int32 I=0;I<N;++I)
    {
        const FVector A=Path[I],B=Path[I+1],F=(B-A).GetSafeNormal2D(),P=(A+B)*.5;
        const FVector L=A-Sides[I]*Half,R=A+Sides[I]*Half,Q=B-Sides[I+1]*Half,T=B+Sides[I+1]*Half;
        City.D.BankedFloor(L,Q,T,R);
        const bool Open=Link?(I<4||I>N-5):(FMath::Abs(P.Y-1880.)<19.&&P.X<6500.);
        const bool Court=!Link&&P.X>6310.&&P.X<6885.&&FMath::Abs(P.Y-2550.)<1.;
        const FVector Lift=Up(Link?.028:.012);
        City.Quad(L+Lift,Q+Lift,T+Lift,R+Lift,RGB(0x46434A),EMat::Road);
        City.RoadMask(L+Lift,1.56,1.,1.);
        if(!Open)
        {
            City.RoadLine(A+Sides[I]*.19+Paint,B+Sides[I+1]*.19+Paint,.133,Gold);
            City.RoadLine(A-Sides[I]*.19+Paint,B-Sides[I+1]*.19+Paint,.133,Gold);
        }
        if(Link)
        {
            City.Quad(L-Up(1.7),R-Up(1.7),T-Up(1.7),Q-Up(1.7),Ink);
            if(I%9==5&&I+5<N)
            {
                for(double S:{-1.,1.})
                {
                    const FVector Base=A+Sides[I]*(8.*S);
                    City.Pole(Base-Up(43.),Base-Up(2.),1.69,1.08,Red,8,EMat::Timber);
                    City.Pole(Base-Up(13.),Base-Up(3.)+F*14.,.69,.79,Red,5);
                    City.Pole(Base-Up(13.),Base-Up(3.)-F*14.,.69,.79,Red,5);
                }
                City.Box(A-Up(2.3),FVector(2.4,23.,1.85),Ink);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector U=Sides[I]*S,V=Sides[I+1]*S,C=A+U*Half,D=B+V*Half;
            if(!Open)
            {
                City.RoadLine(C-U*.59+Paint,D-V*.59+Paint,.2,Ivory);
                if(I%3==0)
                    City.RoadLine(A+U*5.5+Paint,B+V*5.5+Paint,.13,Ivory);
            }
            if(Court) continue;
            if(!Link)
            {
                // Graded shoulders extend under the turf instead of leaving
                // an exposed void between the fine spline and the 20m grid.
                const FVector E=C+U*7.,G=D+V*7.;
                const FVector H(E.X,E.Y,City.D.Bed(E.X,E.Y)-.24);
                const FVector K(G.X,G.Y,City.D.Bed(G.X,G.Y)-.24);
                if(S>0.) City.Quad(C,D,K,H,RGB(0x727460));
                else City.Quad(D,C,H,K,RGB(0x727460));
                City.D.Floor(C,D,K,H,ESurface::Gravel);
            }
            else City.Quad(C,D,D-Up(1.7),C-Up(1.7),Red,EMat::Timber);
            if(Open&&(Link||S<0.)) continue;
            // Opening on the seaward verge for the Pacific viaduct.
            if(!Link&&S<0.&&P.X>7480.&&FMath::Abs(P.Y-2030.)<17.) continue;
            const bool Rail=Link||P.X>7240.||P.Y>3450.||P.X<6160.||P.Y<1770.;
            if(!Rail)
            {
                if(I%7==0)
                {
                    City.Box(C+U*.26+Up(.5),FVector(.17,.24,1.26),Ink,EMat::Matte,F);
                    City.Box(C+U*.26+Up(1.02),FVector(.2,.27,.16),Gold,EMat::Lamp,F);
                }
                continue;
            }
            City.D.Wall((C+D)*.5+Up(.55),FVector(FVector::Dist2D(C,D)+.24,.46,1.46),F,false);
            City.Pole(C+Up(.18),D+Up(.18),.27,.27,Ink,4);
            City.Pole(C+Up(.65),D+Up(.65),.102,.102,Red,4);
            City.Pole(C+Up(1.09),D+Up(1.09),.147,.147,Red,5);
            City.Pole(C-Up(.12),C+Up(1.3),.155,.155,Red,5);
            City.Pole(C+Up(1.28),C+Up(1.47),.198,.03,Gold,6,EMat::Metal);
            if(I%9==0)
            {
                City.Pole(C+Up(1.),C+Up(3.18),.124,.088,Ink,5);
                Lantern(City,C+Up(3.6),.44,true);
            }
        }
    }
}
}

void Earthworks(FCity& City)
{
    const auto& Road=Circuit();
    for(int32 J=286;J<NY;++J)
        for(int32 I=565;I<NX;++I)
        {
            const double X=X0+I*Grid,Y=Y0+J*Grid;
            // Pull the west headland back where Belvedere's viaduct sweeps past.
            const double West=6290.-360.*Ramp(2110.,3080.,Y);
            const double Chop=13.*FMath::Sin(.052*Y+.009*X)+18.*FMath::Cos(.028*X-.018*Y);
            const double Shore=FMath::Min(FMath::Min(X-West,7730.-X),FMath::Min(Y-1540.,4060.-Y))+Chop;
            if(Shore< -48.) continue;
            double Min=1.e12,RoadZ=35.;
            for(int32 K=0;K<Road.Num();K+=3)
            {
                const double D2=FVector::DistSquared2D(Road[K],FVector(X,Y,0.));
                if(D2<Min) { Min=D2; RoadZ=Road[K].Z; }
            }
            const double Range=FMath::Sqrt(Min);
            const double Rolls=FMath::Sin(.011*X+.006*Y)*FMath::Cos(.014*Y-.004*X);
            const double Peak=122.*FMath::Exp(-FMath::Square((X-6650.)/216.)-FMath::Square((Y-3070.)/325.));
            const double Hills=51.+24.*Rolls+.37*Chop+Peak;
            double Z=FMath::Lerp(RoadZ-3.42,Hills,Ramp(36.,225.,Range));
            const double Plaza=Ramp(6230.,6300.,X)*Ramp(6960.,6920.,X)*Ramp(2330.,2400.,Y)*Ramp(2720.,2650.,Y);
            Z=FMath::Lerp(Z,28.,Plaza);
            if(X<6480.&&Y>1780.&&Y<1980.)
                Z=FMath::Min(Z,28.+12.*Ramp(6240.,6440.,X)+.29*FMath::Max(0.,FMath::Abs(Y-1880.)-27.));
            Z=Z*Ramp(4.,119.,Shore)-60.*Ramp(4.,-48.,Shore);
            float& Bed=City.D.Height[J*(NX+1)+I];
            Bed=FMath::Max(Bed,float(Z));
        }
}

void Build(FCity& City)
{
    Raceway(City,Circuit(),false);
    Raceway(City,Crossing(City),true);
    const auto& Link=City.Map.Roads.Last();
    Gate(City,Link[Link.Num()/2],FVector::ForwardVector,11.54);
    if(City.Owner)
    {
        const FVector Sign(6486.,1880.,44.);
        for(double S:{-1.,1.})
            City.Pole(Sign+FVector(0.,S*5.,-6.),Sign+FVector(0.,S*5.,5.4),.21,.18,RGB(0xB23321),7,EMat::Timber);
        City.Board(Sign+Up(4.7),-FVector::ForwardVector,11.6,2.,TEXT("SAKURA  ISLE"),RGB(0x802525),RGB(0xFFF4DD));
        City.Board(Sign+Up(2.88),-FVector::ForwardVector,11.6,1.58,TEXT("GARDENS  RIGHT"),RGB(0x233D43),RGB(0xFFCD76));
    }
    Gate(City,{6360.,2550.,28.},FVector::ForwardVector,12.6);
    Gate(City,{6660.,2550.,28.},FVector::ForwardVector,12.6);
    Gate(City,{6840.,2550.,28.},FVector::ForwardVector,12.6);
    BuildCourt(City);
    BuildCanopy(City,Circuit());
}
}
