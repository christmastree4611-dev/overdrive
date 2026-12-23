#pragma once
#include "CoreMinimal.h"
class FJsonObject;
namespace OD {
// Anchored to the preceding socket. The first handle stays on its tangent.
struct FBezierRoad {
    FVector Point[3]={{72,0,0},{138,64,0},{220,64,0}};
    FVector At(double T) const {
        const double U=1.-T;
        return Point[0]*(3*U*U*T)+Point[1]*(3*U*T*T)+Point[2]*(T*T*T);
    }
    FVector Direction(double T) const {
        const double U=1.-T;
        return Point[0]*(U*U)+(Point[1]-Point[0])*(2.*U*T)+(Point[2]-Point[1])*(T*T);
    }
    double Length() const {
        double D=0;
        FVector Last=FVector::ZeroVector;
        for(int I=1;I<=48;++I){const FVector P=At(I/48.);D+=(P-Last).Size();Last=P;}
        return D;
    }
    bool Valid() const {
        if(Point[0].X<3.||Point[0].Y!=0||Point[0].Z!=0)return false;
        for(auto& P:Point)if(P.ContainsNaN()||P.Size()>3600.)return false;
        for(int I=0;I<=40;++I)if(Direction(I/40.).SizeSquared()<4.)return false;
        const double L=Length();
        return L>=20.&&L<=3000.;
    }
    bool Read(const TSharedPtr<FJsonObject>& Row,double Scale=1.,bool Flip=false,bool YUp=false);
    void Write(const TSharedPtr<FJsonObject>& Row) const;
};
struct FBezierSamples {
    double Distance[65];
    double Measure(const FBezierRoad& Shape) {
        Distance[0]=0;
        auto A=FVector::ZeroVector;
        for(int I=1;I<=64;++I){
            auto B=Shape.At(I/64.);
            Distance[I]=Distance[I-1]+(B-A).Size();A=B;
        }
        return Distance[64];
    }
    double Parameter(double Fraction)const {
        const double D=Fraction*Distance[64];
        int Low=0,High=64;
        while(High-Low>1) {
            const int I=(High+Low)/2;
            if(Distance[I]>D)High=I;else Low=I;
        }
        return (Low+(D-Distance[Low])/FMath::Max(.000001,Distance[High]-Distance[Low]))/64.;
    }
};
}
