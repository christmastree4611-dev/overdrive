#include "IslandTern.h"

namespace OD::Aurora::Tern
{
namespace
{
constexpr int32 Facets=88,Steps=24;
constexpr double BowlRadius=12.5,BowlRun=19.,PitchLimit=1.361356816555577;
constexpr double FirstGate=.141,LastGate=.786;
const FVector BowlCenter(-4680.,1252.,TrackZ);
}

float ReadBowl(FGround& Hit)
{
    const FVector Delta=Hit.Point-BowlCenter;
    const double R2=Delta.SizeSquared2D();
    if(R2<18.9*18.9||R2>31.3*31.3) return 0.f;
    // The mesh consists of chords. Undo their radial shortening before
    // evaluating the continuous slope, especially at the steep lip.
    constexpr double Step=6.283185307179586/Facets;
    const double Heading=FMath::Atan2(Delta.Y,Delta.X);
    const double Offset=Heading-(FMath::FloorToInt(Heading/Step)+.5)*Step;
    const double RadiusAt=FMath::Sqrt(R2)*FMath::Cos(Offset)/FMath::Cos(Step*.5);
    if(RadiusAt<=BowlRun||RadiusAt>BowlRun+BowlRadius*FMath::Sin(PitchLimit)+.0001) return 0.f;
    const FVector Radial=Delta.GetSafeNormal2D();
    const double SinT=(RadiusAt-BowlRun)/BowlRadius,CosT=FMath::Sqrt(FMath::Max(.0001,1.-SinT*SinT));
    const double Gate=FMath::Clamp((FMath::Abs(Radial.Y)-FirstGate)/(LastGate-FirstGate),0.,1.);
    const double Aperture=Gate*Gate*(3.-2.*Gate);
    const double Derivative=6.*Gate*(1.-Gate)*Radial.X*(Radial.Y>0.?1.:-1.)/(LastGate-FirstGate);
    const double Tangential=Derivative*BowlRadius*(1.-CosT)/RadiusAt;
    Hit.Normal=(Up(1.)-Radial*(Aperture*SinT/CosT)-Right(Radial)*Tangential).GetSafeNormal();
    Hit.Tangent=(Hit.Tangent-Hit.Normal*(Hit.Tangent|Hit.Normal)).GetSafeNormal();
    return float(FMath::Min(1.,FMath::Atan2(SinT,CosT)/PitchLimit)*Aperture);
}

void Bowl(FCity& City)
{
    // A circular concrete vert ramp. Two lowered arcs along the bridge
    // axis admit riders from the paddock without jumping the rim first.
    const FVector O=BowlCenter;
    const FColor White=RGB(0xE6EFE7),Ink=RGB(0x172A46),Orange=RGB(0xE35227);
    const FColor Cyan=RGB(0x29EDCD),Ocean=RGB(0x298EAB),Slab=RGB(0xA1ADB3);
    const auto Point=[&](FVector Direction,double Width,double Rise)
    {
        const double Aperture=Ramp(FirstGate,LastGate,FMath::Abs(Direction.Y));
        return O+Direction*Width+Up(Rise*Aperture);
    };
    const double Crest=BowlRadius*(1.-FMath::Cos(PitchLimit));
    const double Edge=BowlRun+BowlRadius*FMath::Sin(PitchLimit);
    for(int32 I=0;I<Facets;++I)
    {
        const FVector F=Az(2.*PI*I/Facets),G=Az(2.*PI*(I+1)/Facets);
        FVector A=O+F*BowlRun,B=O+G*BowlRun;
        City.Tri(O,A,B,Slab);
        City.D.Face(O,A,B,ESurface::Stunt);
        const auto Span=[&](double R,double Z,FColor Color,float Grip,EMat M=EMat::Matte)
        {
            const FVector C=Point(G,R,Z),D=Point(F,R,Z);
            City.Quad(A,D,C,B,Color,M);
            City.D.Floor(A,D,C,B,ESurface::Stunt,Grip);
            A=D;
            B=C;
        };
        // Adhesion on the climbing wall only. The last strips release
        // the vehicle into a free launch, retaining speed and tangent.
        const int32 Side=I%(Facets/2);
        const int32 Runout=FMath::Abs(Side-Facets/4);
        for(int32 K=1;K<=Steps;++K)
        {
            const double T=PitchLimit*K/Steps;
            const FColor Wave=Side<22?Orange:Ocean;
            FColor Hue=K>=22?Ink:K>=19?White:Slab;
            if(K>Runout&&K<Runout+4) Hue=Wave;
            if(K>Runout+4&&K<Runout+6) Hue=White;
            if(K==Steps) Hue=Cyan;
            Span(BowlRun+BowlRadius*FMath::Sin(T),BowlRadius*(1.-FMath::Cos(T)),Hue,
                 K<Steps-2?.94f:0.f,K==Steps?EMat::Lamp:EMat::Matte);
        }
        Span(Edge+.64,Crest,White,0.f);
        Span(Edge+6.51,Crest,I%4<2?Ink:Ocean,0.f);
        Span(Edge+6.92,Crest,White,0.f);
        for(int32 K=1;K<=8;++K)
            Span(Edge+6.92+K*3.18,Crest*Ramp(8.,0.,double(K)),I%22<11?Ocean:Ink,0.f);
        const FVector C(O.X+G.X*64.,O.Y+G.Y*64.,Ground);
        const FVector D(O.X+F.X*64.,O.Y+F.Y*64.,Ground);
        City.Quad(A,D,C,B,Orange);
        City.D.Floor(A,D,C,B,ESurface::Stunt);
    }
    City.Ring(O+Up(.031),17.5,.45,White,88);
    City.Ring(O+Up(.032),14.12,.64,Ink,88);
    // Split-wing tern emblem in two interlocking colours.
    for(double S:{-1.,1.})
    {
        const FVector A=O+FVector(-1.1,0.,.037),B=O+FVector(4.21,0.,.037);
        const FVector C=O+FVector(2.01,S*6.35,.037),D=O+FVector(-5.31,S*11.91,.037);
        const FVector E=O+FVector(-.64,S*5.2,.037),F=O+FVector(-6.82,S*3.15,.037);
        City.Quad(A,B,C,E,S>0.?Orange:Ocean);
        City.Tri(C,D,E,Ink);
        City.Tri(F,A,B,Ink);
    }
    City.Paint(O+FVector(8.27,0.,.041),FVector::ForwardVector,TEXT("TERN"),2.81,Ink);
}
}
