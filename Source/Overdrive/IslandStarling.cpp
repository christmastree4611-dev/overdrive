#include "IslandStarling.h"
#include "IslandStarlingPrivate.h"

namespace OD::Aurora::Starling
{
namespace
{
TArray<FVector> GrandPrix()
{
    TArray<FVector> Path=Ribbon({
        {4780.,-4010.,0.},{4880.,-4010.,0.},{5000.,-3997.,0.},{5075.,-3946.,0.},
        {5090.,-3864.,0.},{5042.,-3790.,0.},{4977.,-3751.,0.},{4946.,-3683.,0.},
        {4981.,-3623.,0.},{5057.,-3584.,0.},{5126.,-3492.,0.},{5113.,-3384.,0.},
        {5016.,-3331.,0.},{4903.,-3346.,0.},{4803.,-3319.,0.},{4772.,-3220.,0.},
        {4716.,-3126.,0.},{4600.,-3088.,0.},{4510.,-3088.,0.},{4432.,-3088.,0.},
        {4267.,-3121.,0.},{4160.,-3229.,0.},{4155.,-3360.,0.},{4211.,-3454.,0.},
        {4285.,-3511.,0.},{4291.,-3589.,0.},{4230.,-3636.,0.},{4144.,-3615.,0.},
        {4014.,-3524.,0.},{3850.,-3501.,0.},{3784.,-3525.,0.},{3725.,-3581.,0.},
        {3676.,-3749.,0.},{3718.,-3906.,0.},{3838.,-3997.,0.},{3970.,-4010.,0.},
        {4010.,-4010.,0.},{4090.,-4010.,0.},{4250.,-4010.,0.},{4490.,-4010.,0.},
        {4600.,-4010.,0.},{4690.,-4010.,0.}
    },true,5.);
    double S=0.;
    for(int32 I=0;I<Path.Num();++I)
    {
        if(I) S+=FVector::Dist2D(Path[I],Path[I-1]);
        Path[I].Z=22.+27.*Ramp(108.,698.,S)-35.*Ramp(751.,1405.,S)+27.*Ramp(1315.,1675.,S)
                    +22.*Ramp(1964.,2467.,S)-41.*Ramp(2632.,3571.,S);
    }
    return Path;
}

struct FLane
{
    TArray<FVector> Path;
    TArray<double> Distance;
    FLane()
    {
        double S=0.;
        for(int32 I=0;I<=295;++I)
        {
            const double X=FStarling::EntryX+2.*I;
            const double Y=FStarling::MainY+46.*(Ramp(4010.,4158.,X)-Ramp(4452.,4600.,X));
            const FVector P(X,Y,FStarling::GradeZ);
            if(I) S+=FVector::Dist(P,Path.Last());
            Path.Add(P);
            Distance.Add(S);
        }
    }
};

const FLane& FastLane()
{
    static const FLane Result;
    return Result;
}
}

double Bank(const TArray<FVector>& Path,int32 I)
{
    const int32 N=Path.Num()-1;
    const FVector M=Path[I],A=Path[(I+N-5)%N],B=Path[(I+5)%N];
    const double Curve=2.*((M-A).GetSafeNormal2D()^(B-M).GetSafeNormal2D()).Z/
                       FMath::Max(1.,FVector::Dist2D(A,B));
    const double Start=Ramp(-3998.,-3924.,M.Y);
    const double Fork=Ramp(121.,195.,FVector::Dist2D(M,FVector(4510.,-3088.,41.)));
    return -.091*FMath::Clamp(Curve*69.,-1.,1.)*Start*Fork;
}

void Earthworks(FCity& City)
{
    const TArray<FVector> Track=GrandPrix();
    for(int32 J=0;J<=NY;++J)
    {
        const double Y=Y0+Grid*J;
        if(Y< -4199.||Y> -2880.) continue;
        for(int32 I=0;I<=NX;++I)
        {
            const double X=X0+Grid*I;
            if(X<3440.||X>5360.) continue;
            const double DX=FMath::Max(0.,FMath::Abs(X-4400.)-646.);
            const double DY=FMath::Max(0.,FMath::Abs(Y+3546.)-365.);
            const double Noise=6.*FMath::Sin(.029*Y)+7.*FMath::Cos(.032*X-.013*Y);
            const double Border=FMath::Sqrt(DX*DX+DY*DY)-202.+Noise;
            if(Border>64.) continue;
            // Blend the island between adjacent stretches of the track.
            // A local upper bound leaves room for each bank and drain.
            const FVector P(X,Y,0.);
            double Sum=0.,Weight=0.,Ceiling=125.;
            for(int32 K=0;K<Track.Num();K+=3)
            {
                const FVector D=Track[K]-P;
                const double R2=D.SizeSquared2D();
                if(R2>610.*610.) continue;
                const double W=1./FMath::Square(2200.+R2);
                Sum+=D.Z*W;
                Weight+=W;
                if(R2<149.*149.)
                    Ceiling=FMath::Min(Ceiling,D.Z-3.24+.34*FMath::Max(0.,FMath::Sqrt(R2)-26.));
            }
            const double H=Weight>0.?Sum/Weight:21.;
            const double Wave=3.8*FMath::Sin(.018*X+.007*Y)*FMath::Cos(.014*Y);
            double Z=FMath::Clamp(FMath::Min(Ceiling,H-3.72+Wave),8.,89.);
            if(X>3880.&&X<4740.&&Y< -3870.) Z=FMath::Lerp(Z,21.05,Ramp(-3870.,-3940.,Y));
            const double Shore=Z*Ramp(28.,-34.,Border)-60.*Ramp(28.,64.,Border);
            float& Bed=City.D.Height[J*(NX+1)+I];
            Bed=FMath::Max(Bed,float(Shore));
        }
    }
}

void Build(FCity& City)
{
    FVenue Venue{City,City.D};
    Venue.Approach();
    City.Map.Roads.Add(GrandPrix());
    City.Map.RoadWidths.Add(float(2.*Half));
    City.Map.Roads.Add(FastLane().Path);
    City.Map.RoadWidths.Add(float(2.*PitHalf));
    Venue.Circuit();
    Venue.Lane();
    Venue.PitComplex();
    Venue.Stadium();
    Venue.Mechanics();
    if(City.Owner) Venue.Lighting();
}
}

namespace OD
{
FVector FStarling::PitAt(double Arc)
{
    if(Arc<=0.) return Entry();
    if(Arc>=PitLength) return Exit();
    const auto& Lane=Aurora::Starling::FastLane();
    int32 Low=0,High=Lane.Distance.Num()-1;
    while(High>Low+1)
    {
        const int32 I=(Low+High)/2;
        if(Lane.Distance[I]<Arc) Low=I;
        else High=I;
    }
    const double T=(Arc-Lane.Distance[Low])/(Lane.Distance[High]-Lane.Distance[Low]);
    return FMath::Lerp(Lane.Path[Low],Lane.Path[High],T);
}
}

#if !UE_BUILD_SHIPPING
namespace OD::Aurora::Starling
{
void Audit(FIsland& Island)
{
    using T=FStarling;
    const TArray<FVector>& Route=Island.Roads[T::GP];
    int32 Failures=0;
    double S=0.,On=0.,Off=0.;
    for(int32 I=1;I<Route.Num();++I)
    {
        S+=FVector::Dist(Route[I],Route[I-1]);
        if(FVector::Dist(Route[I],T::Entry())<.001) On=S;
        if(FVector::Dist(Route[I],T::Exit())<.001) Off=S;
    }
    if(FMath::Abs(S-T::Length)>.01||FMath::Abs(On-T::On)>.01||FMath::Abs(Off-T::Off)>.01) ++Failures;
    for(int32 Slot=0;Slot<T::Count;++Slot)
    {
        const FVector Center=T::Box(Slot);
        if(FVector::Dist(Center-FVector(0.,8.,0.),T::PitAt(T::BoxArc(Slot)))>.01) ++Failures;
        for(double X:{-4.,0.,4.})
            for(double Y:{-5.,-2.,0.,2.})
            {
                const FVector P=Center+FVector(X,Y,0.);
                const FGround G=Island.Probe(P+Up(2.),FVector::DownVector,4.f);
                FVector Car=P+Up(.09),Vel=FVector::ZeroVector;
                if(!G.Hit||FMath::Abs(G.Point.Z-P.Z)>.012||Island.Resolve(Car,Vel,1.25f,2.14f)) ++Failures;
            }
    }
    UE_LOG(LogTemp,Display,TEXT("OD_STARLING lap=%.4f on=%.4f off=%.4f boxes=%d errors=%d"),S,On,Off,T::Count,Failures);
}
}
#endif
