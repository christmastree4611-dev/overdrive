#pragma once
#include "Session.h"

namespace OD {
// Both aim and recovery need to be on the same line. Steering across the
// ramp on the way up pushes a car sideways throughout a long ballistic arc.
inline bool FreestyleLine(const FRacer& R,int Index,int Field,const FGate& A,const FGate& G,float& Limit,float& Lane)
{
    const float Width=FMath::Min(A.Radius,G.Radius)-2.f;
    if(Width<=9.f)return false;
    Limit=FMath::Clamp(.82f*Width-.5f*R.V.Width,4.6f,8.89f);
    const float Inner=Field<=6?2.05f:Index>=6?2.61f:1.72f;
    Lane=(R.Lane<0?-1.f:1.f)*FMath::Min(Limit,Inner+3.42f*((Index/2)%3));
    return true;
}
}
