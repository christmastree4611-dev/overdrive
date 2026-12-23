#pragma once
#include "DriveTow.h"

namespace OD::Cargo {
inline bool Valid(const FHaulFrame& Frame,int Count)
{
    for(const auto& P:Frame.Unit) {
        if(P.Type>5||P.Driver< -1||P.Driver>=Count)return false;
        if(!(FMath::Abs(P.X)<24200&&FMath::Abs(P.Y)<24200&&FMath::Abs(P.Z)<24200))return false;
    }
    return true;
}
inline FHaulFrame Blend(const FHaulFrame& A,const FHaulFrame& B,float T)
{
    FHaulFrame C=T<.5f?A:B;
    auto Shortest=[T](uint16 X,uint16 Y){return uint16(X+FMath::RoundToInt(T*int16(Y-X)));};
    for(int I=0;I<HaulCapacity;++I) {
        const auto& From=A.Unit[I];const auto& To=B.Unit[I];auto& Out=C.Unit[I];
        const FVector Travel(To.X-From.X,To.Y-From.Y,To.Z-From.Z);
        if(!From.Type||From.Type!=To.Type||From.Driver!=To.Driver||Travel.SizeSquared()>40.*40.)continue;
        Out.X=FMath::Lerp(From.X,To.X,T);Out.Y=FMath::Lerp(From.Y,To.Y,T);Out.Z=FMath::Lerp(From.Z,To.Z,T);
        Out.Pitch=int16(Shortest(From.Pitch,To.Pitch));
        Out.Roll=int16(Shortest(From.Roll,To.Roll));
        Out.Yaw=int16(Shortest(From.Yaw,To.Yaw));
        Out.Spin=Shortest(From.Spin,To.Spin);
        for(int J=0;J<4;++J)Out.Ride[J]=int8(FMath::RoundToInt(From.Ride[J]+T*(To.Ride[J]-From.Ride[J])));
    }
    return C;
}
}
