#include "IslandWhitepine.h"

namespace OD::Aurora::Whitepine
{
namespace
{
// Integrate a trapezoidal slope instead of easing heights directly. A long
// pass holds a steady grade between the rounded foot and crest transitions.
double Climb(double S,double Start,double End,double Shoulder)
{
    const double L=End-Start,T=FMath::Clamp(S-Start,0.,L);
    if(T<Shoulder) return .5*T*T/Shoulder/(L-Shoulder);
    if(T>L-Shoulder) return 1.-.5*(L-T)*(L-T)/Shoulder/(L-Shoulder);
    return (T-.5*Shoulder)/(L-Shoulder);
}

double Profile(int32 ID,double S,FVector P)
{
    switch(ID)
    {
        case 0: return 12.+109.*Climb(S,40.,1140.,198.);
        case 1: return ValleyZ+434.*Climb(S,304.,6460.,390.);
        case 2: return ValleyZ+27.*(Climb(S,326.,655.,91.)-Climb(S,955.,1300.,128.))
                        +17.*(Climb(S,1320.,1570.,65.)-Climb(S,1760.,1980.,72.));
        case 3: return IceZ;
        default: return ValleyZ-3.*Ramp(-3430.,-3510.,P.Y);
    }
}

struct FGrade
{
    double Distance=170.,Altitude=0.,Chainage=0.;
    int32 Road=INDEX_NONE;
};

// Continue the high terminal shelf as a tapering divide along the
// seaward side of the frozen lake circuit. The old squared-off shelf
// dropped almost 400 metres immediately beyond the lookout.
double Divide(double Z,double X,double Y,double Wave,double Rock,double Distance)
{
    if(X< -4335.||X> -3604.||Y> -3850.||Distance<35.) return Z;
    const double T=FMath::Max(0.,X+4298.);
    const double Spine=-4066.+9.*FMath::Sin(.013*T)-5.*FMath::Sin(.049*T);
    const double Width=132.-24.*Ramp(138.,510.,T);
    const double Peak=552.-.642*T+25.*Wave+18.*Rock
        +84.*Ramp(111.,0.,FMath::Abs(T-131.))
        +57.*Ramp(86.,0.,FMath::Abs(T-341.))
        +39.*Ramp(89.,0.,FMath::Abs(T-506.));
    const double Shoulder=FMath::Lerp(127.,Peak,Ramp(Width,0.,Y-Spine));
    const double Crest=FMath::Lerp(-60.,Shoulder,Ramp(-4171.,-4061.,Y));
    const double Blend=Ramp(-4335.,-4282.,X)*Ramp(-3850.,-3994.,Y)
                      *Ramp(-3604.,-3771.,X)*Ramp(35.,92.,Distance);
    return FMath::Lerp(Z,FMath::Max(Z,Crest),Blend);
}
}

double Shore(double X,double Y)
{
    const double West=FMath::Square((X+3966.)/210.)+FMath::Square((Y+3686.)/166.);
    const double East=FMath::Square((X+3640.)/176.)+FMath::Square((Y+3671.)/134.);
    return FMath::Sqrt(FMath::Min(West,East));
}

double Bank(const TArray<FVector>& Route,int32 I,int32 ID)
{
    if(ID>=3) return 0.;
    const int32 N=Route.Num()-1;
    const FVector A=Route[FMath::Max(0,I-6)],P=Route[I],B=Route[FMath::Min(N,I+6)];
    const double Turn=2.*((P-A).GetSafeNormal2D()^(B-P).GetSafeNormal2D()).Z/
                       FMath::Max(1.,FVector::Dist2D(A,B));
    const double Edge=ID==2?Ramp(54.,74.,I)*Ramp(N-57.,N-75.,I):
                      ID==1?Ramp(48.,67.,I)*Ramp(N-35.,N-65.,I):
                             Ramp(10.,32.,I)*Ramp(N-64.,N-88.,I);
    const double Limit=ID==2?.094:.151;
    return FMath::Clamp(-Turn*(ID==2?11.:14.4),-Limit,Limit)*Edge;
}

FNetwork::FNetwork()
{
    const auto Make=[&](int32 ID,bool Loop,double Half,ESurface Surface,const TArray<FVector>& Control)
    {
        FPass& R=Roads[ID];
        R.Material=Surface;
        R.Half=Half;
        R.Path=Ribbon(Control,Loop,6.);
        const int32 N=R.Path.Num()-1;
        for(int32 Iteration=0;Iteration<4;++Iteration)
        {
            const TArray<FVector> Previous=R.Path;
            for(int32 J=Loop?0:1;J<N;++J)
            {
                const int32 Reach=Loop?5:FMath::Min3(J,N-J,5);
                FVector Sum=FVector::ZeroVector;
                for(int32 K=-Reach;K<=Reach;++K)
                    Sum+=Previous[Loop?(J+K+N)%N:J+K]*(Reach+1-FMath::Abs(K));
                R.Path[J]=Sum/double((Reach+1)*(Reach+1));
            }
            if(Loop) R.Path[N]=R.Path[0];
        }
        double Along=0.;
        for(int32 J=0;J<=N;++J)
        {
            if(J) Along+=FVector::Dist2D(R.Path[J-1],R.Path[J]);
            Length[ID].Add(Along);
            R.Path[J].Z=Profile(ID,Along,R.Path[J]);
        }
        for(int32 J=0;J<=N;++J)
        {
            const FVector F=R.Path[J<N?J+1:Loop?1:N]-R.Path[J?J-1:Loop?N-1:0];
            R.RightEdge.Add(Right(F.GetSafeNormal2D())+Up(Bank(R.Path,J,ID)));
        }
    };
    Make(0,false,11,ESurface::Asphalt,{
        {-3814.,-2401.,0.},{-3814.,-2458.,0.},{-3765.,-2550.,0.},{-3654.,-2647.,0.},
        {-3533.,-2760.,0.},{-3460.,-2930.,0.},{-3450.,-3080.,0.},{-3500.,-3240.,0.},
        {-3600.,-3340.,0.},{-3680.,-3370.,0.},{-3800.,-3370.,0.},{-4030.,-3370.,0.}
    });
    Make(1,false,10.5,ESurface::Asphalt,{
        {-3840.,-3370.,0.},{-4000.,-3370.,0.},{-4120.,-3370.,0.},{-4230.,-3300.,0.},
        {-4274.,-3190.,0.},{-4210.,-3090.,0.},{-4050.,-3030.,0.},{-3910.,-3020.,0.},
        {-3770.,-2970.,0.},{-3780.,-2880.,0.},{-3930.,-2830.,0.},{-4180.,-2830.,0.},
        {-4470.,-2855.,0.},{-4680.,-2870.,0.},{-4920.,-2940.,0.},{-5070.,-3020.,0.},
        {-5060.,-3130.,0.},{-4950.,-3180.,0.},{-4800.,-3120.,0.},{-4610.,-3040.,0.},
        {-4480.,-3045.,0.},{-4420.,-3140.,0.},{-4470.,-3230.,0.},{-4630.,-3300.,0.},
        {-4810.,-3330.,0.},{-4980.,-3370.,0.},{-5110.,-3410.,0.},{-5140.,-3530.,0.},
        {-5070.,-3610.,0.},{-4910.,-3590.,0.},{-4750.,-3500.,0.},{-4570.,-3450.,0.},
        {-4430.,-3490.,0.},{-4390.,-3600.,0.},{-4440.,-3710.,0.},{-4590.,-3780.,0.},
        {-4770.,-3780.,0.},{-4920.,-3790.,0.},{-5040.,-3840.,0.},{-5020.,-3930.,0.},
        {-4950.,-3980.,0.},{-4810.,-3980.,0.},{-4670.,-3920.,0.},{-4500.,-3930.,0.},
        {-4430.,-3980.,0.}
    });
    Make(2,true,11.5,ESurface::Snow,{
        {-3910.,-3370.,0.},{-4080.,-3370.,0.},{-4160.,-3390.,0.},{-4220.,-3463.,0.},
        {-4240.,-3560.,0.},{-4240.,-3680.,0.},{-4200.,-3830.,0.},{-4070.,-3940.,0.},
        {-3910.,-3960.,0.},{-3780.,-3910.,0.},{-3670.,-3910.,0.},{-3530.,-3880.,0.},
        {-3430.,-3790.,0.},{-3420.,-3630.,0.},{-3460.,-3510.,0.},{-3570.,-3400.,0.},
        {-3690.,-3370.,0.}
    });
    Make(3,true,12.5,ESurface::Ice,{
        {-3970.,-3560.,0.},{-4100.,-3610.,0.},{-4120.,-3680.,0.},{-4090.,-3790.,0.},
        {-3970.,-3820.,0.},{-3850.,-3780.,0.},{-3750.,-3700.,0.},{-3650.,-3730.,0.},
        {-3560.,-3770.,0.},{-3500.,-3720.,0.},{-3530.,-3615.,0.},{-3660.,-3580.,0.},
        {-3785.,-3645.,0.},{-3900.,-3600.,0.}
    });
    Make(4,false,9,ESurface::Snow,{
        {-3970.,-3370.,0.},{-3970.,-3440.,0.},{-3970.,-3565.,0.}
    });
}

double FNetwork::Nearest(FVector P,int32 ID) const
{
    double Sq=1.e12;
    for(const FVector& Q:Roads[ID].Path) Sq=FMath::Min(Sq,FVector::DistSquared2D(P,Q));
    return FMath::Sqrt(Sq);
}

bool FNetwork::Near(FVector P,double Margin,int32 Skip) const
{
    for(int32 ID=0;ID<RoadCount;++ID)
    {
        if(ID==Skip) continue;
        const double Threshold=FMath::Square(Roads[ID].Half+Margin);
        for(const FVector& Q:Roads[ID].Path)
            if(FVector::DistSquared2D(P,Q)<Threshold) return true;
    }
    return false;
}

void Earthworks(FCity& City)
{
    const FNetwork Network;
    // Rasterize road profiles onto a small working set in the northwest.
    // Seven extra grid cells cover the outer shoulders and graded rock cuts.
    constexpr int32 Cols=111,Rows=93;
    TArray<FGrade> Grades;
    Grades.SetNum(Cols*Rows);
    for(int32 ID=0;ID<RoadCount;++ID)
    {
        if(ID==3) continue;
        const FPass& Road=Network.Roads[ID];
        for(int32 I=1;I<Road.Path.Num();++I)
        {
            const FVector A=Road.Path[I-1],V=Road.Path[I]-A;
            const double S=Network.Length[ID][I];
            if(ID==2&&S>420.&&S<710.) continue;
            const int32 X=FMath::RoundToInt((A.X-X0)/Grid),Y=FMath::RoundToInt((A.Y-Y0)/Grid);
            for(int32 J=FMath::Max(0,Y-7);J<=FMath::Min(Rows-1,Y+7);++J)
                for(int32 K=FMath::Max(0,X-7);K<=FMath::Min(Cols-1,X+7);++K)
                {
                    const FVector Q(X0+Grid*K,Y0+Grid*J,0.);
                    FGrade& Cut=Grades[J*Cols+K];
                    const double T=FMath::Clamp(((Q.X-A.X)*V.X+(Q.Y-A.Y)*V.Y)/V.SizeSquared2D(),0.,1.);
                    const FVector C=A+T*V;
                    const double R=FVector::Dist2D(C,Q);
                    if(R>=Cut.Distance) continue;
                    const FVector Side=FMath::Lerp(Road.RightEdge[I-1],Road.RightEdge[I],T);
                    const double Cross=(Q-C)|Side.GetSafeNormal2D();
                    Cut.Distance=R;
                    Cut.Altitude=C.Z+FMath::Clamp(Cross,-17.,17.)*Side.Z-1.24;
                    Cut.Chainage=S;
                    Cut.Road=ID;
                }
        }
    }

    for(int32 J=0;J<Rows;++J)
        for(int32 I=0;I<Cols;++I)
        {
            const FGrade& Cut=Grades[I+J*Cols];
            const double X=X0+I*Grid,Y=Y0+J*Grid;
            float& Height=City.D.Height[I+J*(NX+1)];
            if(Y> -2720.)
            {
                if(Cut.Road==0&&Cut.Chainage<120.&&Cut.Distance<38.)
                    Height=FMath::Min(Height,float(Cut.Altitude));
                continue;
            }
            const double Wave=FMath::Cos(.016*X-.005*Y)*FMath::Sin(.025*Y+.006*X);
            const double Rock=.48*FMath::Cos(.041*X-.021*Y)+.52*FMath::Sin(.097*X+.034*Y);
            const double Border=FMath::Min(FMath::Min(X+5350.,-3290.-X),FMath::Min(Y+4174.,-2718.-Y));
            const double Coast=Ramp(24.,184.,Border+21.*Wave);
            const double Crown=Ramp(-4180.,-4470.,X);
            const double Cliffs=238.+(-Y-2810.)*.299+51.*Wave+24.*Rock;
            const double Low=136.+23.*Wave+10.*Rock;
            double Z=FMath::Lerp(-60.,FMath::Lerp(Low,Cliffs,Crown),Coast);
            // The alpine shelf stops above the slot-racer's coastal approach.
            if(Y> -2788.) Z=FMath::Min(Z,FMath::Lerp(52.,187.,Ramp(-2720.,-2788.,Y)));
            const double Lake=Shore(X,Y);
            Z=FMath::Lerp(IceZ,Z,Ramp(1.07,1.55,Lake));
            // A deep-cut glacial stream passes beneath the timber viaduct.
            const double Gorge=Ramp(-3450.,-3570.,Y)*Ramp(-3860.,-3730.,Y)
                             *Ramp(-4430.,-4290.,X)*Ramp(-4165.,-4220.,X);
            Z=FMath::Lerp(Z,61.+7.*Wave,Gorge);
            const double Plaza=FMath::Max(FMath::Abs(X+3885.)/232.,FMath::Abs(Y+3370.)/99.);
            Z=FMath::Lerp(120.79,Z,Ramp(.94,1.48,Plaza));
            if(Cut.Road!=INDEX_NONE)
            {
                const double Range=Cut.Road==2?83.:128.;
                double Target=Cut.Altitude;
                if(Cut.Road==0&&Cut.Chainage<645.)
                    Target=FMath::Lerp(FMath::Min(Z,Target-1.4),Target,Ramp(553.,645.,Cut.Chainage));
                Z=FMath::Lerp(Target,Z,Ramp(40.,Range,Cut.Distance));
            }
            // The two basins share a single level. Keep the full track,
            // including its snow exits, free of accidental wave displacement.
            Z=FMath::Lerp(IceZ,Z,Ramp(1.04,1.16,Lake));
            const double Shelf=FMath::Max(FMath::Abs(X+4420.)/111.,FMath::Abs(Y+3984.)/87.5);
            Z=FMath::Lerp(554.39,Z,Ramp(1.12,1.64,Shelf));
            const double Lot=FMath::Max(FMath::Abs(X+4032.)/55.,FMath::Abs(Y+3306.)/56.);
            Z=FMath::Lerp(120.42,Z,Ramp(1.2,1.77,Lot));
            // Keep the snowbanks below a single footstep at shop entrances.
            // The separate skating access descends outside this level strip.
            const double Lane=Ramp(-4140.,-4100.,X)*Ramp(-3612.,-3660.,X)
                             *Ramp(-3430.,-3400.,Y)*Ramp(-3300.,-3330.,Y);
            Z=FMath::Lerp(Z,120.948,Lane);
            Z=Divide(Z,X,Y,Wave,Rock,Cut.Distance);
            Height=float(FMath::Max(Z,double(Height)));
        }
}

void Build(FCity& City)
{
    const FNetwork Network;
    for(const FPass& Road:Network.Roads)
    {
        City.Map.Roads.Add(Road.Path);
        City.Map.RoadWidths.Add(float(Road.Half*2.));
    }
    Roads(City,Network);
    Lift(City);
    Village(City,Network);
    Timberline(City,Network);
}
}
