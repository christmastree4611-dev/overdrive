#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FRedRange
{
    FCity& City;
    FIslandData& Data;
    FRandomStream Scatter{414279};
    const FColor Red=RGB(0xA04C32),Clay=RGB(0xC26C43),Ledge=RGB(0xE4A06B);
    const FColor Umbra=RGB(0x7C4438),Pale=RGB(0xEBB47D),Dust=RGB(0xD58B5F);
    const FColor Leaf=RGB(0x5A7955),Mint=RGB(0x80965A),Bloom=RGB(0xF69A36);
    const FVector Core=FVector(4400.,-1880.,0.);

    explicit FRedRange(FCity& InCity):City(InCity),Data(City.D) {}

    void Fin(FVector Root,FVector F,double Width,double Depth,double Tall,double Seed)
    {
        // Thin hard lenses alternate with wider weathered pockets. The top
        // leans into the sun, keeping a crag recognisable from either road.
        constexpr int32 Sides=11;
        constexpr double T[]={-1.68,.09,.19,.23,.44,.47,.58,.68,.76,.79,.88,.98,1.};
        constexpr double R[]={1.42,1.21,1.02,.98,.94,.88,.86,.76,.73,.82,.79,.74,.65};
        const FColor Tint[]={Umbra,Red,Dust,Clay,Pale,Umbra,Red,Clay,Dust,Ledge,Clay,Pale};
        const FVector Side=Right(F);
        const auto Point=[&](int32 I,int32 Layer)
        {
            const double A=2.*PI*I/Sides;
            const double Scale=R[Layer]*(1.+.115*FMath::Sin(A*3.+Seed)+.084*FMath::Sin(A*5.+Seed*.37));
            const double Ripples=.034*FMath::Cos(A*3.+Seed)+.028*FMath::Cos(2.*A+Seed*2.);
            const double Z=Tall*(T[Layer]+.045*FMath::Sin(A)+Ripples);
            return Root+F*(Width*(Scale*FMath::Cos(A)+.108*T[Layer]))+Side*(Depth*Scale*FMath::Sin(A))+Up(Z);
        };
        for(int32 J=0;J<12;++J)
            for(int32 I=0;I<Sides;++I)
            {
                const double Streak=1.+.072*FMath::Cos(5.37*I+Seed);
                City.Quad(Point(I,J),Point(I+1,J),Point(I+1,J+1),Point(I,J+1),Shade(Tint[J],Streak));
            }
        const FVector Top=Root+F*(Width*.12)+Up(Tall*1.019);
        for(int32 I=0;I<Sides;++I)
        {
            const FVector A=Point(I,12),B=Point(I+1,12);
            City.Tri(A,B,Top,Dust);
            Data.Face(A,B,Top,ESurface::Gravel);
        }
        Data.Wall(Root+Up(Tall*.06),FVector(1.59*Width,1.58*Depth,Tall*1.72),F,false);
        Data.Wall(Root+F*(Width*.11)+Up(Tall*.87),FVector(1.11*Width,1.08*Depth,Tall*.24),F,false);
    }

    void Buttes()
    {
        struct FSpire { double X,Y,A,B,H,Angle; };
        constexpr FSpire Forms[]={
            {-134.,-18.,29.,17.,41.,.28},{-96.,0.,38.,22.,57.,.34},{-69.,-6.,26.,19.,39.,.51},
            {-27.,-15.,14.,13.,26.,.38},{38.,-24.,34.,17.,47.,-.64},{69.,-29.,28.,21.,76.,-.34},
            {98.,-27.,23.,16.,56.,-.57},{121.,-24.,14.,11.,42.,-.21},
            {-165.,213.,19.,14.,39.,.35},{-127.,224.,27.,17.,31.,.19},{-97.,220.,12.,8.,54.,.25},
            {-41.,244.,27.,19.,31.,-.24},{61.,242.,24.,16.,23.,-.16},{102.,246.,17.,13.,26.,-.31},
            {286.,174.,24.,18.,55.,.87},{299.,129.,17.,14.,34.,1.08},
            {-157.,-227.,31.,17.,47.,.08},{-112.,-235.,23.,15.,29.,-.18}
        };
        for(const FSpire& Rock:Forms)
        {
            FVector P=Core+FVector(Rock.X,Rock.Y,0.);
            P.Z=Data.Bed(P.X,P.Y)-2.4;
            const double Padding=1.66*FMath::Max(Rock.A,Rock.B);
            if(P.Z<16.||!City.Open(P,Padding,52,52)) continue;
            Fin(P,Az(Rock.Angle),Rock.A,Rock.B,Rock.H,Rock.Angle+Rock.X*.137);
        }
    }

    void Arch()
    {
        const FPass& Road=City.Passes[3];
        constexpr int32 I=405;
        const FVector Center=Road.Path[I],F=(Road.Path[I+1]-Road.Path[I-1]).GetSafeNormal2D(),R=Right(F);
        for(double S:{-1.,1.})
        {
            const FVector P=Center+R*(S*36.4);
            Fin(P,F,14.2,10.39,S>0.?41.28:45.63,S*1.17);
            Fin(P+R*(S*14.8)+F*6.8,F,13.7,11.2,S>0.?29.36:52.4,S*.72);
            Fin(P-R*S*1.23-F*15.23,F,10.8,8.7,21.61,S*3.7);
            Fin(P+R*S*6.74-F*20.36,F,9.61,9.38,18.72,S*1.89);
        }
        // The shadowed opening follows a shallow arch rather than a flat
        // bridge. Collision slabs follow both the uneven soffit and the crest.
        constexpr int32 Pieces=16;
        constexpr double Band[]={0.,.16,.42,.68,.76,.95,1.};
        const FColor Rock[]={Red,Umbra,Clay,Red,Dust,Pale};
        const auto Edge=[&](int32 J,int32 K,double S)
        {
            const double T=2.*J/Pieces-1.;
            const double L=Band[K],Curve=T*T;
            const double Base=29.7-14.88*Curve+.57*FMath::Sin(14.17*T)+.44*S*FMath::Cos(19.8*T);
            const double Crown=37.18+1.44*Curve-1.59*T+.67*FMath::Sin(11.49*T+S*.52);
            const double Breadth=5.86+4.16*Curve+.81*FMath::Sin(8.72*T+S*2.12)+1.71*FMath::Sin(3.72*L);
            return Center+R*(T*34.18)+F*(S*Breadth+2.*Curve)+Up(FMath::Lerp(Base,Crown,L));
        };
        for(int32 J=0;J<Pieces;++J)
        {
            for(double S:{-1.,1.})
                for(int32 K=0;K<6;++K)
                {
                    const FVector A=Edge(J,K,S),B=Edge(J+1,K,S),C=Edge(J+1,K+1,S),D=Edge(J,K+1,S);
                    const FColor Hue=Shade(Rock[K],1.+.097*FMath::Sin(2.41*J));
                    if(S<0.) City.Quad(B,A,D,C,Hue);
                    else City.Quad(A,B,C,D,Hue);
                }
            const FVector A=Edge(J,6,-1.),B=Edge(J,6,1.),C=Edge(J+1,6,1.),D=Edge(J+1,6,-1.);
            const FVector U=Edge(J,0,-1.),V=Edge(J,0,1.),W=Edge(J+1,0,1.),X=Edge(J+1,0,-1.);
            City.Quad(A,B,C,D,Ledge);
            City.Quad(U,X,W,V,Umbra);
            Data.Floor(A,B,C,D,ESurface::Gravel);
            const FVector Top=(A+B+C+D)*.25,Bottom=(U+V+W+X)*.25;
            const double Width=.5*(FVector::Dist2D(U,V)+FVector::Dist2D(W,X));
            Data.Wall((Bottom+Top)*.5,FVector(Width,4.38,Top.Z-Bottom.Z),F,false);
        }
    }

    void Cactus(FVector P,double H,double Angle)
    {
        const FVector F=Az(Angle);
        City.Pole(P-Up(.41),P+Up(H*.94),H*.055,H*.046,Leaf,7);
        City.Pole(P+Up(H*.94),P+Up(H),H*.046,.011,Mint,7);
        for(double S:{-1.,1.})
        {
            const FVector Out=F*S;
            const FVector A=P+Up(H*(.47+S*.087)),B=A+Out*(H*.14);
            const FVector C=B+Out*(H*.051)+Up(H*.056);
            const FVector Tip=C+Up(H*(.18+S*.077));
            City.Pole(A,B,H*.037,H*.039,Leaf,5);
            City.Pole(B,C,H*.039,H*.035,Leaf,5);
            City.Pole(C,Tip,H*.035,H*.037,Leaf,5);
            City.Pole(Tip,Tip+Up(H*.053),H*.037,.011,Mint,5);
        }
        if(H>6.7) City.Pole(P+Up(H*.98),P+Up(H*1.053),H*.012,H*.036,Bloom,5);
    }

    void Scrub(FVector P,double H)
    {
        for(int32 I=0;I<9;++I)
        {
            const FVector F=Az(I*2.399),W=Right(F)*H*.11;
            const FVector Fold=P+F*(H*.31)+Up(.48*H);
            const FVector Tip=P+F*(H*(.19+.107*I))+Up(H*(1.21-.084*I));
            City.Quad(P-Up(.13),Fold+W,Tip,Fold-W,I%2?Mint:Leaf);
        }
    }

    void Washes()
    {
        const FPass& Road=City.Passes[3];
        City.Detail=1;
        for(int32 I=31;I<Road.Path.Num()-15;I+=6)
        {
            const FVector C=Road.Path[I],R=Road.RightEdge[I].GetSafeNormal2D();
            const double Side=Scatter.FRand()<.5f?1.:-1.;
            const FVector Group=C+R*(Side*Scatter.FRandRange(21.f,34.f));
            for(int32 J=0;J<4;++J)
            {
                FVector P=Group+Az(Scatter.FRandRange(.01f,6.27f))*Scatter.FRandRange(.1f,13.f);
                if(P.Y< -2186.||!City.Open(P,7.9,52,52)) continue;
                FVector N;
                P.Z=Data.Bed(P.X,P.Y,&N);
                if(P.Z<2.||N.Z<.8||FMath::Abs(C.Z-P.Z)>11.) continue;
                if(J==0&&I%5) Cactus(P,Scatter.FRandRange(3.8f,8.6f),Scatter.FRandRange(.0f,3.14f));
                else Scrub(P,Scatter.FRandRange(.56f,1.49f));
            }
        }
        City.Detail=0;
    }
};
}

void FCity::Badlands()
{
    FRedRange Range(*this);
    Range.Buttes();
    Range.Arch();
    Range.Washes();
}
}
