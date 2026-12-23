#include "Island.h"

namespace OD
{
namespace Wind
{
constexpr double Clearance=121.;
const FVector Rows[]={
    {-2650.,3828.,149.},{-2390.,3892.,161.},{-2130.,3825.,140.},
    {-1870.,3894.,148.},{-1610.,3828.,164.},{-1350.,3880.,151.},
    {485.,3891.,148.},{715.,3828.,156.},{945.,3894.,143.},
    {1175.,3827.,158.},{1405.,3893.,152.}
};
static_assert(UE_ARRAY_COUNT(Rows)==FWindFarm::Pairs);

static double Speed(int32 Id)
{
    return .717+.041*((Id*5)%7);
}

// Closest points of the vehicle segment A + u X and blade B + v Y.
// Endpoint clamping is required at the tip of a wing or a turning blade.
static bool Sweep(FState& S,FVector Center,FVector A,FVector X,double Radius,
                  FVector B,FVector Y,double Rate,double Remaining,float& Hit)
{
    const FVector R=A-B;
    const double XX=X.SizeSquared(),YY=Y.SizeSquared();
    const double XY=X|Y,XD=X|R,YD=Y|R;
    const double Det=XX*YY-XY*XY;
    if(XX<.001||YY<.001) return false;
    double U=Det<1.e-8?0.:FMath::Clamp((XY*YD-XD*YY)/Det,0.,1.);
    const double V=FMath::Clamp((XY*U+YD)/YY,0.,1.);
    U=FMath::Clamp((XY*V-XD)/XX,0.,1.);
    const FVector P=A+X*U,Blade=B+Y*V;
    const FVector Delta=P-Blade;
    const double Reach=Radius+2.88-1.89*V;
    const double DeltaSq=Delta.SizeSquared();
    if(DeltaSq>Reach*Reach) return false;
    const FVector Motion=(FVector::ForwardVector^Y)*(Rate*V);
    const FVector Relative=S.Vel-Motion;
    const double Depth=FMath::Sqrt(DeltaSq);
    const FVector N=Depth>.00001?Delta/Depth:-Relative.GetSafeNormal();
    const double Incoming=-(Relative|N);
    if(Incoming<=.01) return false;

    // Return to the contact instant, apply the normal impulse in the
    // blade frame, then advance through the rest of the simulation step.
    const double Friction=FMath::Min(.21,.0041*Incoming);
    const FVector Impulse=N*(1.105*Incoming)-(Relative+N*Incoming)*Friction;
    S.Pos+=N*(Reach-Depth+.007)+Impulse*Remaining;
    S.Vel+=Impulse;
    const FVector Spin=(P-Center)^Impulse;
    S.Omega+=Spin*FMath::Min(.002,.7/FMath::Max(.001,Spin.Size()));
    Hit=float(Impulse.Size());
    return true;
}
}

FVector FWindFarm::Hub(int32 Id)
{
    if(Id<0||Id>=Count) return FVector::ZeroVector;
    return Wind::Rows[Id/2]+FVector(0.,Id%2?Wind::Clearance:-Wind::Clearance,0.);
}

double FWindFarm::Angle(int32 Id,float Time)
{
    return Id*1.079+Time*Wind::Speed(Id);
}

TArray<FVector> FWindFarm::Slalom()
{
    TArray<FVector> Gates={{-3270.,3860.,161.},{-2950.,3858.,154.}};
    for(int32 K=0;K<Pairs;++K)
    {
        if(K==6)
        {
            Gates.Add({-1040.,3810.,163.});
            Gates.Add({-720.,3770.,186.});
            Gates.Add({-420.,3790.,192.});
            Gates.Add({-120.,3850.,174.});
            Gates.Add({191.,3890.,150.});
        }
        Gates.Add(Wind::Rows[K]);
    }
    Gates.Add({1700.,3880.,186.});
    Gates.Add({2020.,3850.,198.});
    return Gates;
}

float FWindFarm::Contact(FState& S,const FSpec& V,float Time,float Dt)
{
    if(S.Pos.X< -2710.||S.Pos.X>1470.||S.Pos.Y<3580.||S.Pos.Y>4140.||
       S.Pos.Z<34.||S.Pos.Z>271.||Dt<=0.f) return 0.f;
    const FVector C=S.Pos+S.Rot.GetUpVector()*(V.Height*.46);
    const FVector Body=S.Rot.GetForwardVector()*(V.Length*.84);
    const FVector Wing=S.Rot.GetRightVector()*(V.Width*.961);
    const double Radius=FMath::Clamp(V.Height*.33,.46,3.2);
    const double WingRadius=FMath::Clamp(V.Height*.162,.36,1.38);
    const double Travel=Dt*(S.Vel.Size()+63.);
    const double Bound=FMath::Max(Body.Size(),Wing.Size())*.5+Radius+3.+Travel;
    float Hit=0.f;
    for(int32 Id=0;Id<Count;++Id)
    {
        const FVector HubCenter=Hub(Id),D=C-HubCenter;
        if(FMath::Abs(D.X)>Bound||D.SizeSquared()>FMath::Square(Span+Bound)) continue;
        // Limit relative motion to 1.1 m between contacts. A fast wingtip
        // can cross the complete rotor plane inside one fixed update.
        const int32 Steps=FMath::Clamp(FMath::CeilToInt(Travel/1.1),1,12);
        for(int32 J=0;J<=Steps;++J)
        {
            const double Remaining=Dt*(1.-double(J)/Steps);
            const FVector At=C-S.Vel*Remaining;
            const double Rate=Wind::Speed(Id);
            const double Phase=Angle(Id,Time)-Remaining*Rate;
            for(int32 Blade=0;Blade<3;++Blade)
            {
                const double A=Phase+Blade*(2.*UE_DOUBLE_PI/3.);
                const FVector Arm(0.,Span*FMath::Cos(A),Span*FMath::Sin(A));
                if(Wind::Sweep(S,At,At-Body*.5,Body,Radius,HubCenter,Arm,Rate,Remaining,Hit) ||
                   Wind::Sweep(S,At,At-Wing*.5,Wing,WingRadius,HubCenter,Arm,Rate,Remaining,Hit)) return Hit;
            }
        }
    }
    return 0.f;
}
}
