#pragma once
#include "Island.h"
namespace OD {
// Signed centimetres about the yard centre. Rotation components are
// normalised after unpacking. A negative age means the rock is in play.
struct FOreFrame {
    struct FStone {
        int16 X,Y,Z,A,B,C,D,Age;
        FVector Point() const {return FQuarry::Center()+FVector(X,Y,Z)*.01;}
        FQuat Rot() const {return FQuat(double(A),double(B),double(C),double(D)).GetNormalized();}
    };
    FStone Stones[FQuarry::Count];
    int Loads() const {
        int N=0;
        for(auto& Stone:Stones)N+=Stone.Age>=0;
        return N;
    }
    bool Valid() const {
        for(auto& O:Stones)if(FMath::Abs(int(O.X))>9500||FMath::Abs(int(O.Y))>7200||
            O.Z<0||O.Z>5200||O.Age< -1||O.Age>1000||!(O.A||O.B||O.C||O.D))return false;
        return true;
    }
};
static_assert(sizeof(FOreFrame)==FQuarry::Count*16);
}
