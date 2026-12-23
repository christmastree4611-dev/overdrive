#include "IslandBelvedere.h"
#include "IslandBelvederePrivate.h"

namespace OD::Aurora::Belvedere
{
FLayout::FLayout()
{
    const TArray<FVector> Knots=Ribbon({
        {6910.,980.,0.},{7000.,980.,0.},{7090.,980.,0.},{7230.,965.,0.},
        {7390.,881.,0.},{7490.,742.,0.},{7510.,581.,0.},{7440.,413.,0.},
        {7240.,247.,0.},{7132.,98.,0.},{7122.,-28.,0.},{7174.,-157.,0.},
        {7318.,-277.,0.},{7430.,-430.,0.},{7480.,-620.,0.},{7414.,-820.,0.},
        {7240.,-940.,0.},{7025.,-989.,0.},{6700.,-973.,0.},{6514.,-901.,0.},
        {6400.,-716.,0.},{6237.,-606.,0.},{6040.,-582.,0.},{5870.,-535.,0.},
        {5750.,-391.,0.},{5740.,-194.,0.},{5830.,-34.,0.},{5940.,126.,0.},
        {5964.,274.,0.},{5905.,441.,0.},{5820.,614.,0.},{5793.,755.,0.},
        {5844.,898.,0.},{5952.,968.,0.},{6035.,980.,0.},{6090.,980.,0.},
        {6140.,980.,0.},{6210.,980.,0.},{6370.,980.,0.},{6500.,980.,0.},
        {6640.,980.,0.},{6730.,980.,0.},{6810.,980.,0.}
    },true,5.);
    P=Knots;
    const int32 N=P.Num()-1;
    for(int32 Pass=0;Pass<4;++Pass)
    {
        const auto Last=P;
        for(int32 I=0;I<N;++I)
        {
            FVector Sum=FVector::ZeroVector;
            for(int32 K=-10;K<=10;++K)
                Sum+=Last[(I+K+N)%N]*(11-FMath::Abs(K));
            P[I]=Sum/121.;
        }
        P[N]=P[0];
    }
    double Along=0.;
    for(int32 I=0;I<=N;++I)
    {
        const FVector K=Knots[I];
        if(FMath::Abs(K.Y-980.)<.0001&&K.X>=6090.&&K.X<=7000.) P[I]=K;
        if(I) Along+=FVector::Dist2D(P[I-1],P[I]);
        S.Add(Along);
        P[I].Z=32.+28.*Ramp(62.,740.,Along)-42.*Ramp(707.,1381.,Along)
            +66.*Ramp(1368.,2381.,Along)-59.*Ramp(2310.,3320.,Along)
            +34.*Ramp(3460.,4000.,Along)+23.*Ramp(4010.,4640.,Along)
            -61.*Ramp(4540.,5350.,Along)+11.*Ramp(5430.,5960.,Along);
    }
    TArray<double> Crossfall;
    for(int32 I=0;I<N;++I)
    {
        const FVector A=P[(I+N-5)%N],B=P[I],C=P[(I+5)%N];
        const double K=2.*((B-A).GetSafeNormal2D()^(C-B).GetSafeNormal2D()).Z/
                       FMath::Max(1.,FVector::Dist2D(A,C));
        // The old concrete outer banks carry a higher line than the
        // winding park section. Ease both onto a level pit straight.
        const double Run=Ramp(140.,300.,S[I])*Ramp(1220.,1000.,S[I]);
        const double North=Ramp(1930.,2360.,S[I])*Ramp(3040.,2610.,S[I]);
        const double Tilt=FMath::Clamp(-K*(35.+48.*Run+25.*North),-.194,.267);
        Crossfall.Add(Tilt);
    }
    for(int32 I=0;I<=N;++I)
    {
        double Tilt=0.;
        for(int32 K=-16;K<=16;++K)
            Tilt+=Crossfall[(I+K+N)%N]*(17-FMath::Abs(K))/289.;
        const FVector F=P[(I+1)%N]-P[(I+N-1)%N];
        Across.Add(Right(F).GetSafeNormal2D()+Up(Tilt*Ramp(104.,224.,S[I])*Ramp(6060.,5880.,S[I])));
    }
}

const FLayout& Lap()
{
    static const FLayout Path;
    return Path;
}

void Earthworks(FCity& City)
{
    // Elevation-dependent rolling pasture between the upper and lower
    // strands of the raceway. Sample only this island's terrain window.
    const FLayout& Road=Lap();
    for(int32 J=144;J<=286;++J)
        for(int32 I=543;I<=NX;++I)
        {
            const double X=X0+Grid*I,Y=Y0+Grid*J;
            const double U=(X-6635.)/1085.,V=(Y-58.)/1328.;
            const double Crest=FMath::Sin(.011*X+.007*Y)*FMath::Cos(.014*Y-.004*X);
            const double Detail=FMath::Sin(.047*X+.017*Y)*FMath::Sin(.018*X-.035*Y);
            const double R=FMath::Sqrt(FMath::Sqrt(U*U*U*U+V*V*V*V))+.017*Crest+.006*Detail;
            if(R>1.065) continue;
            double Ground=0.,Weight=0.,Cap=155.;
            for(int32 K=0;K<Road.P.Num();K+=4)
            {
                const FVector& P=Road.P[K];
                if(FMath::Abs(P.X-X)>610.||FMath::Abs(P.Y-Y)>610.) continue;
                const double Dx=P.X-X,Dy=P.Y-Y,D2=Dx*Dx+Dy*Dy;
                const double W=1./FMath::Square(D2+9400.);
                Ground+=W*P.Z;
                Weight+=W;
                if(D2>220.*220.) continue;
                const FVector Side=Road.Across[K];
                const double Cross=-Dx*Side.X-Dy*Side.Y;
                const double H=P.Z+FMath::Clamp(Cross,-28.,28.)*Side.Z;
                Cap=FMath::Min(Cap,H-3.94+.421*FMath::Max(0.,FMath::Sqrt(D2)-33.));
            }
            const double Meadow=Weight>0.?Ground/Weight:56.;
            const double Park=24.*FMath::Cos(.0061*X+.0032*Y)*FMath::Sin(.004*X-.006*Y);
            double Z=FMath::Clamp(FMath::Min(Cap,Meadow+Park+11.*Crest+4.82*Detail),5.,148.);
            const double Court=Ramp(5900.,5990.,X)*Ramp(7070.,6910.,X)*Ramp(832.,929.,Y)*Ramp(1400.,1280.,Y);
            Z=FMath::Lerp(Z,30.78,Court);
            Z=Z*Ramp(1.005,.881,R)-60.*Ramp(1.,1.065,R);
            float& Bed=City.D.Height[J*(NX+1)+I];
            Bed=FMath::Max(Bed,float(Z));
        }
    EstateTerrain(City);
}

void Clubhouse(FDowns& Venue);
void Grandstands(FDowns& Venue);
void Estate(FDowns& Venue);
void Parkland(FDowns& Venue);
void Wayfinding(FDowns& Venue);
void Support(FDowns& Venue);

void Build(FCity& City)
{
    FDowns Venue{City,City.D};
    Venue.Viaduct();
    City.Map.Roads.Add(Lap().P);
    City.Map.RoadWidths.Add(float(2.*Half));
    TArray<FVector> Pit=City.Map.Roads[FStarling::PitLane];
    for(FVector& P:Pit) P+=FBelvedere::Shift();
    City.Map.Roads.Add(MoveTemp(Pit));
    City.Map.RoadWidths.Add(13.f);
    Venue.Circuit();
    Venue.Lane();
    Clubhouse(Venue);
    Grandstands(Venue);
    Estate(Venue);
    Parkland(Venue);
    Wayfinding(Venue);
    Support(Venue);
}
}

#if !UE_BUILD_SHIPPING
namespace OD::Aurora::Belvedere
{
void Audit(FIsland& Island)
{
    using T=FBelvedere;
    const TArray<FVector>& Track=Island.Roads[T::GP];
    int32 Failures=0;
    double S=0.,On=0.,Off=0.,Bank=0.;
    for(int32 I=1;I<Track.Num();++I)
    {
        S+=FVector::Dist(Track[I-1],Track[I]);
        if(FVector::Dist(Track[I],T::Entry())<.001) On=S;
        if(FVector::Dist(Track[I],T::Exit())<.001) Off=S;
        Bank=FMath::Max(Bank,FMath::Abs(Lap().Across[I].Z));
    }
    if(FMath::Abs(S-T::Length)>.01||FMath::Abs(On-T::On)>.01||FMath::Abs(Off-T::Off)>.01) ++Failures;
    for(int32 Slot=0;Slot<T::Count;++Slot)
    {
        const FVector B=T::Box(Slot);
        if(FVector::Dist(B-FVector(0.,8.,0.),T::PitAt(T::BoxArc(Slot)))>.01) ++Failures;
        for(double X:{-4.,0.,4.})
            for(double Y:{-5.,-2.,0.,2.})
            {
                const FVector P=B+FVector(X,Y,0.);
                const FGround G=Island.Probe(P+Up(2.),FVector::DownVector,4.f);
                FVector Car=P+Up(.09),Vel=FVector::ZeroVector;
                if(!G.Hit||FMath::Abs(G.Point.Z-P.Z)>.012||Island.Resolve(Car,Vel,1.25f,2.14f)) ++Failures;
            }
    }
    UE_LOG(LogTemp,Display,TEXT("OD_BELVEDERE lap=%.5f on=%.5f off=%.5f bank=%.4f boxes=%d errors=%d"),S,On,Off,Bank,T::Count,Failures);
}
}
#endif
