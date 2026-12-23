#include "IslandPrivate.h"

namespace OD
{
namespace
{
// Keep the fast, single-bucket tyre query separate. A camera can be kilometres
// away and nearly horizontal. Walk each grid exactly once, shortening the walk
// immediately when the visitor finds a nearer deck or terrain triangle.
template<typename FVisitor>
void WalkSurfaceCells(FVector O,FVector Ray,double Span,const double& Best,FVisitor Visit)
{
    int32 I=FMath::FloorToInt(O.X/Span),J=FMath::FloorToInt(O.Y/Span);
    const int32 XStep=Ray.X>=0.?1:-1,YStep=Ray.Y>=0.?1:-1;
    const double DX=FMath::Abs(Ray.X)>1.e-12?Span/FMath::Abs(Ray.X):1.e20;
    const double DY=FMath::Abs(Ray.Y)>1.e-12?Span/FMath::Abs(Ray.Y):1.e20;
    double TX=DX<1.e20 ? ((I+int32(XStep>0))*Span-O.X)/Ray.X : DX;
    double TY=DY<1.e20 ? ((J+int32(YStep>0))*Span-O.Y)/Ray.Y : DY;
    for(;;)
    {
        Visit(I,J);
        if(FMath::Min(TX,TY)>Best) break;
        if(TX<TY) { I+=XStep; TX+=DX; }
        else      { J+=YStep; TY+=DY; }
    }
}
}

FGround FIsland::PickSurface(FVector Origin,FVector Direction,float Range,bool bWater) const
{
    using namespace Aurora;
    FGround Result{};
    if(!Data || Data->Height.IsEmpty() || !(Range>0.f) || Origin.ContainsNaN() || Direction.ContainsNaN())
        return Result;
    const FVector Ray=Direction.GetSafeNormal();
    if(Ray.IsNearlyZero()) return Result;
    double Best=FMath::Min(double(Range),100000.)+.00001;
    // The sea surface is only pickable from above. Ocean beyond the finite
    // terrain mesh has the same level bed used by the submarine simulation.
    if(Ray.Z< -1.e-12)
    {
        const auto Plane=[&](double Level,ESurface Surface)
        {
            const double T=(Level-Origin.Z)/Ray.Z;
            if(T<0.||T>=Best) return;
            const FVector P=Origin+Ray*T;
            if(Surface!=ESurface::Water && P.X>=X0&&P.X<X0+Grid*NX&&P.Y>=Y0&&P.Y<Y0+Grid*NY) return;
            Best=T;
            Result.Hit=true;
            Result.Point=P;
            Result.Surface=Surface;
        };
        if(bWater) Plane(0.,ESurface::Water);
        Plane(-60.,ESurface::Sand);
    }

    WalkSurfaceCells(Origin,Ray,Grid,Best,[&](int32 Col,int32 Row)
    {
        const int32 I=Col-int32(X0/Grid),J=Row-int32(Y0/Grid);
        if(I<0||J<0||I>=NX||J>=NY) return;
        const int32 K=J*(NX+1)+I;
        const double A=Data->Height[K],B=Data->Height[K+1],C=Data->Height[K+NX+2],D=Data->Height[K+NX+1];
        const FVector Corner(Col*Grid,Row*Grid,A);
        const auto Face=[&](double DX,double DY,bool First)
        {
            const FVector N(-DX,-DY,Grid);
            const double Den=N|Ray;
            if(Den>=-1.e-10) return;
            const double T=((Corner-Origin)|N)/Den;
            if(T<-.00001||T>=Best) return;
            const FVector P=Origin+T*Ray,R=P-Corner;
            if(R.X<-.00001||R.X>Grid+.00001||R.Y<-.00001||R.Y>Grid+.00001) return;
            if(First?R.Y>R.X+.00001:R.X>R.Y+.00001) return;
            Best=T;
            Result.Hit=true;
            Result.Point=P;
            Result.Normal=N.GetSafeNormal();
            Result.Tangent=FVector(Grid,0.,DX).GetSafeNormal();
            Result.Surface=Data->BedType(P.X,P.Y,P.Z);
        };
        Face(B-A,C-B,true);
        Face(C-D,D-A,false);
    });

    WalkSurfaceCells(Origin,Ray,Bin,Best,[&](int32 I,int32 J)
    {
        Data->TraceDeck(FIntPoint(I,J),Origin,Ray,Best,Result);
    });
    if(Result.Hit&&Result.Surface==ESurface::Asphalt&&Result.Point.Y>2918.&&Result.Point.Y<3582.
       &&Result.Point.X>1788.&&Result.Point.X<3092.) SmoothBank(Result,Ray);
    return Result;
}
}
