#include "IslandLumen.h"

namespace OD::Aurora::Lumen
{
namespace
{
// Constant climb through the switchbacks. Quadratic eases at either end
// remove slope discontinuities and leave a flat summit for the coast fork.
double Climb(double Start,double End,double Along)
{
    constexpr double Ease=318.;
    const double L=End-Start;
    const double T=FMath::Clamp(Along-Start,0.,L);
    if(T<Ease) return .5*T*T/Ease/(L-Ease);
    if(T>L-Ease) return 1.-.5*(L-T)*(L-T)/Ease/(L-Ease);
    return (T-Ease*.5)/(L-Ease);
}

double Level(FVector P,int32 ID,double S)
{
    if(ID==0) return 20.+21.*Ramp(2660.,3080.,P.X)-27.*Ramp(3160.,3720.,P.X);
    if(ID==1) return 14.+152.*(Climb(455.,2460.,S)-Climb(2710.,4650.,S));
    if(ID==3) return 166.-152.*Climb(109.,1630.,S);
    if(ID==8) return 14.-16.7*Ramp(3780.,3590.,P.X);
    return 14.;
}

double IslandTop(double X,double Y)
{
    const double DX=(X-4470.)/826.,DY=(Y-3130.)/763.;
    const double Wave=FMath::Sin(.009*X+.006*Y)*FMath::Sin(.018*Y-.004*X);
    const double Fine=FMath::Cos(.039*X+.029*Y);
    const double Radius=FMath::Sqrt(FMath::Sqrt(DX*DX*DX*DX+DY*DY*DY*DY))+.024*Wave+.008*Fine;
    const double Bench=13.82*Ramp(1.,.91,Radius)-60.*Ramp(1.,1.15,Radius);
    const double Rise=Ramp(4330.,4840.,X)*Ramp(2400.,2860.,Y)*Ramp(3860.,3410.,Y);
    const double Hill=Rise*(151.+25.*Wave+6.6*Fine)*Ramp(1.,.88,Radius);
    return Bench+Hill;
}
}

double Bank(const TArray<FVector>& Route,int32 I,int32 ID)
{
    if(ID!=1&&ID!=3) return 0.;
    const FVector B=Route[I];
    const FVector A=Route[FMath::Max(0,I-4)],C=Route[FMath::Min(Route.Num()-1,I+4)];
    const double K=2.*((B-A).GetSafeNormal2D()^(C-B).GetSafeNormal2D()).Z/
                        FMath::Max(1.,FVector::Dist2D(A,C));
    const double Gate=Ramp(14.5,24.,B.Z)*Ramp(54.,166.,FVector::Dist2D(B,FVector(5100.,3080.,166.)));
    return FMath::Clamp(-K*13.,-.116,.116)*Gate;
}

FNetwork::FNetwork()
{
    const auto Route=[&](int32 ID,double Half,const TArray<FVector>& Control)
    {
        FPass& Road=Roads[ID];
        Road.Half=Half;
        Road.Material=ESurface::Asphalt;
        const bool Loop=ID==1||ID==2;
        auto& P=Road.Path;
        P=Ribbon(Control,Loop,6.);
        const int32 N=P.Num()-1;
        const auto Wrap=[&](int32 I)
        {
            return Loop?(I+N)%N:FMath::Clamp(I,0,N);
        };
        for(int32 Iter=0;Iter<4;++Iter)
        {
            const auto Old=P;
            for(int32 I=Loop?0:1;I<N;++I)
            {
                const int32 K=Loop?5:FMath::Min3(I,5,N-I);
                FVector Sum=FVector::ZeroVector;
                for(int32 J=-K;J<=K;++J) Sum+=Old[Wrap(I+J)]*(K+1-FMath::Abs(J));
                P[I]=Sum/double((K+1)*(K+1));
            }
            if(Loop) P[N]=P[0];
        }
        double Along=0.;
        for(int32 I=0;I<=N;++I)
        {
            if(I) Along+=FVector::Dist2D(P[I-1],P[I]);
            P[I].Z=Level(P[I],ID,Along);
        }
        for(int32 I=0;I<=N;++I)
        {
            const FVector F=(P[Wrap(I+1)]-P[Wrap(I-1)]).GetSafeNormal2D();
            Road.RightEdge.Add(Right(F)+Up(Bank(P,I,ID)));
        }
    };
    // 79. Prism Link
    Route(0,13.6,{
        {2540.,2942.,0.},{2588.,2928.,0.},{2692.,2856.,0.},{2820.,2810.,0.},
        {3000.,2800.,0.},{3170.,2825.,0.},{3460.,2970.,0.},{3670.,3025.,0.},
        {3820.,3030.,0.},{3950.,3030.,0.}
    });
    // 80. Lumen Heights
    Route(1,12.4,{
        {3950.,3030.,0.},{4170.,3030.,0.},{4385.,3030.,0.},{4510.,3030.,0.},
        {4650.,3000.,0.},{4690.,2910.,0.},{4610.,2820.,0.},{4500.,2790.,0.},
        {4430.,2690.,0.},{4500.,2580.,0.},{4680.,2540.,0.},{4860.,2530.,0.},
        {4990.,2580.,0.},{5030.,2680.,0.},{4960.,2775.,0.},{4840.,2805.,0.},
        {4800.,2860.,0.},{4850.,2931.,0.},{5040.,2980.,0.},{5100.,3080.,0.},
        {5000.,3180.,0.},{4720.,3200.,0.},{4660.,3285.,0.},{4760.,3380.,0.},
        {4960.,3395.,0.},{5020.,3500.,0.},{4900.,3610.,0.},{4730.,3650.,0.},
        {4500.,3610.,0.},{4452.,3574.,0.},{4420.,3508.,0.},{4472.,3448.,0.},
        {4520.,3430.,0.},{4510.,3320.,0.},{4410.,3250.,0.},{4230.,3250.,0.},
        {4050.,3250.,0.},{3930.,3250.,0.},{3850.,3200.,0.},{3830.,3120.,0.},
        {3870.,3050.,0.}
    });
    // 81. Neon Harbor
    Route(2,12.9,{
        {4060.,2870.,0.},{4060.,3060.,0.},{4060.,3250.,0.},{4060.,3340.,0.},
        {3990.,3400.,0.},{3910.,3410.,0.},{3850.,3490.,0.},{3910.,3570.,0.},
        {4040.,3610.,0.},{4220.,3600.,0.},{4320.,3530.,0.},{4330.,3400.,0.},
        {4260.,3310.,0.},{4250.,3060.,0.},{4250.,2840.,0.},{4280.,2690.,0.},
        {4210.,2590.,0.},{4060.,2550.,0.},{3910.,2590.,0.},{3840.,2690.,0.},
        {3900.,2780.,0.},{4020.,2800.,0.}
    });
    // 82. Cutwater
    Route(3,11.9,{
        {5100.,3080.,0.},{5130.,3210.,0.},{5170.,3350.,0.},{5160.,3500.,0.},
        {5110.,3640.,0.},{4990.,3740.,0.},{4770.,3810.,0.},{4540.,3830.,0.},
        {4355.,3800.,0.},{4220.,3730.,0.},{4140.,3640.,0.},{4040.,3610.,0.}
    });
    // 83. Lantern Walk
    Route(4,10.3,{
        {4020.,2800.,0.},{4250.,2800.,0.},{4340.,2800.,0.}
    });
    // 84. South Market
    Route(5,10.3,{
        {3990.,3400.,0.},{4160.,3400.,0.},{4330.,3400.,0.}
    });
    // 85. Mariner Quay
    Route(6,10.5,{
        {3840.,2690.,0.},{3810.,2780.,0.},{3810.,2990.,0.},{3830.,3120.,0.}
    });
    // 86. Cable Street
    Route(7,10.5,{
        {4340.,2800.,0.},{4340.,3030.,0.},{4340.,3250.,0.},{4330.,3400.,0.}
    });
    // 87. A straight extension of the westbound strip through the tide line.
    Route(8,14.7,{
        {3930.,3248.,0.},{3780.,3248.,0.},{3590.,3248.,0.}
    });
}

bool FNetwork::Near(FVector P,double Margin,int32 Skip) const
{
    for(int32 ID=0;ID<RoadCount;++ID)
    {
        if(ID==Skip) continue;
        const FPass& R=Roads[ID];
        const double Width=R.Half+Margin;
        for(int32 I=0;I<R.Path.Num()-1;I+=3)
        {
            const FVector A=R.Path[I],B=R.Path[FMath::Min(I+3,R.Path.Num()-1)];
            if(P.X<FMath::Min(A.X,B.X)-Width||P.X>FMath::Max(A.X,B.X)+Width||
               P.Y<FMath::Min(A.Y,B.Y)-Width||P.Y>FMath::Max(A.Y,B.Y)+Width) continue;
            const FVector F=B-A;
            const double S=FMath::Clamp(((P.X-A.X)*F.X+(P.Y-A.Y)*F.Y)/F.SizeSquared2D(),0.,1.);
            const FVector Hit=A+S*F;
            if(FVector::DistSquared2D(Hit,P)<Width*Width&&
                (Skip==INDEX_NONE||FMath::Abs(P.Z-Hit.Z)<2.13)) return true;
        }
    }
    return false;
}

void Earthworks(FCity& City)
{
    const FNetwork Plan;
    auto& Data=City.D;
    constexpr int32 FirstX=448,FirstY=320,Pitch=NX+1-FirstX;
    constexpr int32 Size=Pitch*(NY+1-FirstY);
    TArray<float> Best,Target;
    Best.Init(1.e7f,Size);
    Target.Init(0.f,Size);

    // Preserve continuous crossfall when cutting the graded shoulders. Avoid
    // a full-world nearest-neighbour pass by visiting only the local squares.
    for(const FPass& Road:Plan.Roads)
    {
        for(int32 K=1;K<Road.Path.Num();++K)
        {
            const FVector A=Road.Path[K-1],V=Road.Path[K]-A,R=Right(V.GetSafeNormal2D());
            if(A.X<3730.) continue;
            const int32 CX=FMath::RoundToInt((A.X-X0)/Grid),CY=FMath::RoundToInt((A.Y-Y0)/Grid);
            for(int32 J=FMath::Max(FirstY,CY-7);J<=FMath::Min(NY,CY+7);++J)
                for(int32 I=FMath::Max(FirstX,CX-7);I<=FMath::Min(NX,CX+7);++I)
                {
                    const FVector Delta=FVector(X0+I*Grid,Y0+J*Grid,0.)-A;
                    const double T=FMath::Clamp(((Delta.X*V.X+Delta.Y*V.Y)/V.SizeSquared2D()),0.,1.);
                    const FVector Offset=Delta-V*T;
                    const double Distance=Offset.Size2D();
                    const int32 Key=(J-FirstY)*Pitch+I-FirstX;
                    if(Distance>=Best[Key]) continue;
                    const double Cross=FMath::Lerp(Road.RightEdge[K-1].Z,Road.RightEdge[K].Z,T);
                    const double Z=A.Z+V.Z*T+Cross*FMath::Clamp(Offset|R,-21.,21.);
                    const double Cut=FMath::Lerp(.18,1.83,Ramp(14.,21.,A.Z));
                    Best[Key]=float(Distance);
                    Target[Key]=float(Z-Cut);
                }
        }
    }
    for(int32 J=FirstY;J<=NY;++J)
        for(int32 I=FirstX;I<=NX;++I)
        {
            const double X=X0+I*Grid,Y=Y0+J*Grid;
            const int32 Key=(J-FirstY)*Pitch+I-FirstX;
            const double Weight=Ramp(126.,43.,Best[Key])*Ramp(3635.,3730.,X);
            double Height=FMath::Lerp(IslandTop(X,Y),double(Target[Key]),Weight);
            if(X>3570.&&X<=3800.&&FMath::Abs(Y-3248.)<76.)
            {
                const double Cut=Level(FVector(X,Y,0.),8,0.)-.21-.83*Ramp(3790.,3700.,X);
                const double Amount=Ramp(76.,33.,FMath::Abs(Y-3248.));
                Height=FMath::Min(Height,FMath::Lerp(Height,Cut,Amount));
            }
            float& H=Data.Height[I+J*(NX+1)];
            H=FMath::Max(H,float(Height));
        }

    // At an inside hairpin a 20m terrain triangle can graze the low side
    // even if all its own corners are clear. Lower precisely those triangles.
    for(const FPass& Road:Plan.Roads)
        for(int32 K=0;K<Road.Path.Num();++K)
        {
            const FVector A=Road.Path[K];
            if(A.X<3680.&&A.Y<3100.) continue;
            for(double S:{-1.,-.5,0.,.5,1.})
            {
                const FVector P=A+Road.RightEdge[K]*(Road.Half*S);
                const double Rise=Data.Bed(P.X,P.Y)-P.Z+.124;
                if(Rise<=0.) continue;
                const int32 I=FMath::FloorToInt((P.X-X0)/Grid);
                const int32 J=FMath::FloorToInt((P.Y-Y0)/Grid);
                if(I<0||J<0||I>=NX||J>=NY) continue;
                const int32 Key=I+J*(NX+1);
                for(int32 Offset:{0,1,NX+1,NX+2}) Data.Height[Key+Offset]-=float(Rise);
            }
        }
}

void Build(FCity& City)
{
    const FNetwork Plan;
    for(const auto& Road:Plan.Roads)
    {
        City.Map.Roads.Add(Road.Path);
        City.Map.RoadWidths.Add(float(Road.Half*2.));
    }
    Plan.Lay(City);
    Plan.Art(City);
    Cableway(City);
}
}
