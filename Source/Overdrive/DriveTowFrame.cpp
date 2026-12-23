#include "DriveTow.h"
#include "UObject/WeakObjectPtr.h"
#include "DriveTowInternal.h"

namespace OD
{
FHaulFrame FTowWorld::Capture() const
{
    FHaulFrame Frame;
    if (!Scene) return Frame;
    for (int I=0;I<HaulCapacity;++I)
    {
        auto& P=Frame.Unit[I];
        const auto& U=Scene->Assets[I];
        if (!U.Type) continue;
        const auto& S=U.S;
        P.Type=U.Type;
        P.Driver=int8(U.Driver);
        P.X=float(S.Pos.X);P.Y=float(S.Pos.Y);P.Z=float(S.Pos.Z);
        const auto Rot=S.Rot.Rotator();
        auto Signed=[](double X){return int16(FMath::Clamp(FMath::RoundToInt(X),-32767,32767));};
        auto Byte=[](float X){return uint8(FMath::Clamp(FMath::RoundToInt(X*255),0,255));};
        P.Pitch=Signed(Rot.Pitch*(32767./180.));
        P.Yaw=Signed(Rot.Yaw*(32767./180.));
        P.Roll=Signed(Rot.Roll*(32767./180.));
        P.VX=Signed(S.Vel.X*100);P.VY=Signed(S.Vel.Y*100);P.VZ=Signed(S.Vel.Z*100);
        P.Spin=FRotator::CompressAxisToShort(FMath::RadiansToDegrees(S.Wheels[0].Spin));
        for (int J=0;J<4;++J) P.Ride[J]=int8(FMath::Clamp(FMath::RoundToInt(S.Wheels[J].Travel*500),-127,127));
        P.Gear=Byte(S.GearDown);
        P.Tension=Byte(U.Tension);
        P.Deployed=Byte(U.Deployed);
        P.Flags=S.Grounded?1:0;
    }
    return Frame;
}

void FTowWorld::Apply(const FHaulFrame& Frame,int32 LocalSlot)
{
    if (!Scene) Scene=MakeShared<FTowScene>();
    for (int I=0;I<HaulCapacity;++I)
    {
        const auto& P=Frame.Unit[I];
        auto& U=Scene->Assets[I];
        if (P.Type>5 || !FMath::IsFinite(P.X) || !FMath::IsFinite(P.Y) || !FMath::IsFinite(P.Z))
        {
            U.Type=0;
            U.Driver=-1;
            continue;
        }
        const int32 Driver=P.Driver;
        U.Type=P.Type;
        U.Driver=Driver<0?-1:Driver==LocalSlot?0:Driver==0?LocalSlot:Driver;
        if (!U.Type) continue;
        auto& S=U.S;
        S.Pos=FVector(P.X,P.Y,P.Z);
        S.Rot=FRotator(P.Pitch*(180./32767.),P.Yaw*(180./32767.),P.Roll*(180./32767.)).Quaternion();
        S.Vel=FVector(P.VX,P.VY,P.VZ)*.01;
        S.Speed=float(S.Vel.Size());
        for (int J=0;J<4;++J)
        {
            S.Wheels[J].Spin=float(P.Spin)*(float(UE_TWO_PI)/65536.f);
            S.Wheels[J].Travel=P.Ride[J]*.002f;
        }
        S.Grounded=(P.Flags&1)!=0;
        S.GearDown=P.Gear/255.f;
        U.Tension=P.Tension/255.f;
        U.Deployed=P.Deployed/255.f;
    }
}
}

