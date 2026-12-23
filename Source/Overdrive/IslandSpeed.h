#pragma once
#include "DriveTypes.h"

namespace OD
{
// Per-driver timing state. Directions are signed along world X, speeds use
// km/h and Progress measures metres from the currently armed timing gate.
struct FSpeedSector
{
    static constexpr double West=-2200.,East=800.,CenterY=3860.,Length=East-West;
    static FVector Gate(bool EastEnd);
    static double Deck(double X);
    bool Active=false;
    int32 Serial=0,Direction=0;
    float Progress=0.f,Seconds=0.f,Average=0.f,ExitSpeed=0.f,BestEast=0.f,BestWest=0.f;
    void Measure(const FVector& Pos,bool Grounded,float Dt);
    void Cancel();
private:
    FVector Previous=FVector::ZeroVector;
    bool Primed=false,Supported=false;
    double Clock=0.,Air=0.;
};
}
