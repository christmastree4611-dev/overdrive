#include "IslandVale.h"

namespace OD::Aurora::Vale
{
namespace
{
struct FFarms
{
    FValley& District;
    FCity& City;
    FIslandData& Land;
    FRandomStream Planting{307499};
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Olive=RGB(0x73873C),Pine=RGB(0x365B33),Bark=RGB(0x785235);
    const FColor Hay=RGB(0xC88B36),Sun=RGB(0xE5B942),Clay=RGB(0xB07448),Seed=RGB(0x937941);
    const FColor Fruit=RGB(0xF48A28),Apple=RGB(0xCA4231),Milk=RGB(0xE2DBC4);

    explicit FFarms(FValley& In):District(In),City(In.City),Land(In.Data) {}

    FVector Ground(FVector P) const
    {
        return FVector(P.X,P.Y,Land.Bed(P.X,P.Y));
    }

    void Poplar(FVector P,double Height,FColor Shade0)
    {
        Land.Wall(P+Up(Height*.23),FVector(.61,.61,Height*.58),East,false);
        if(!City.Owner) return;
        City.Pole(P-Up(.9),P+Up(Height*.42),.41,.26,Bark,5);
        const FVector Lean=East*(Height*.057);
        const FVector A=P+Up(Height*.16),B=P+Up(Height*.42),C=P+Up(Height*.79)+Lean*.61;
        City.Pole(A,B,Height*.069,Height*.14,Shade(Shade0,.83),6);
        City.Pole(B,C,Height*.14,Height*.091,Shade0,6);
        City.Pole(C,P+Up(Height)+Lean,Height*.091,.0,Shade(Shade0,1.18),6);
    }

    void BankTrees()
    {
        for(double Side:{-1.,1.})
            for(int32 I=0;I<66;++I)
            {
                const double X=-829.+I*25.;
                const double Y=Canal(X)+Side*Planting.FRandRange(92.f,144.f);
                const FVector P=Ground(At(X,Y,0.));
                if(P.Z<6.||!District.Available(P,9.5)) continue;
                const double Height=Planting.FRandRange(11.4f,19.3f);
                Poplar(P,Height,Mix(Pine,Olive,Planting.FRandRange(.08f,.68f)));
                if(I%3==0) continue;
                for(double Shift:{-1.,1.})
                {
                    const FVector Q=Ground(P+East*(Shift*8.73)+South*2.6);
                    if(Q.Z<6.||!District.Available(Q,7.5)) continue;
                    Poplar(Q,Height*(.91+Shift*.19),Shift<0.?Olive:Pine);
                }
            }
    }

    // The plot colours share exact boundaries with the terrain tint.
    // Scattered seed heads, bales and trees are close-detail geometry.
    void Crops(int32 I,int32 J)
    {
        const int32 Dye=FMath::Abs(I*31+J*59+I*J*11)%6;
        const double X=-940.+I*133.,Y=-1140.+J*112.;
        if(Coast(X+66.,Y+56.)>1.01) return;
        const bool Orchard=Dye==0||Dye==4;
        const bool Vine=Dye==2;
        const bool Tilth=Dye==3;
        const FColor Color=Vine?Pine:Tilth?Seed:Dye==5?Olive:Sun;
        for(int32 U=0;U<8;++U)
            for(int32 V=0;V<6;++V)
            {
                const double A=X+10.5+16.*U,B=Y+11.+18.*V;
                const FVector P=Ground(At(A,B,0.));
                if(P.Z<7.6||FMath::Abs(B-Canal(A))<83.||Coast(A,B)>.893||
                   !District.Available(P,11.5)) continue;
                if(Orchard)
                {
                    if((U+V)%3==0) continue;
                    const FColor Hue=(I+J)%2?Fruit:Apple;
                    City.Loose(P,EProp::Orchard,Az(Planting.FRandRange(0.f,6.28f)),TEXT(""),Hue,
                               Planting.FRandRange(5.71f,7.73f));
                    continue;
                }
                if(!Vine&&!Tilth&&Planting.FRand()<.086f)
                    City.Loose(P,EProp::Hay,(I%2)?East:South,TEXT(""),Mix(Hay,Sun,Planting.FRand()));
                if(!City.Owner) continue;
                if(Tilth)
                {
                    const FVector A0=Ground(P-East*8.-South*9.)+Up(.23);
                    const FVector B0=Ground(P+East*8.-South*9.)+Up(.23);
                    const FVector C0=Ground(P+East*8.+South*9.)+Up(.23);
                    const FVector D0=Ground(P-East*8.+South*9.)+Up(.23);
                    City.Quad(A0,B0,C0,D0,(U%2)?Clay:Seed);
                    continue;
                }
                const bool Across=J%2==1;
                const FVector F=Across?East:South,R=Right(F);
                const double Step=Across?8.:9.;
                const double Height=Vine?1.31:.37;
                const int32 Rows=Vine?3:2;
                for(int32 K=0;K<Rows;++K)
                {
                    const FVector Q=P+R*((K+.5-Rows*.5)*(Vine?4.73:7.84));
                    const FVector L=Ground(Q-F*Step),H=Ground(Q+F*Step);
                    const FVector Ridge=Up(Height),W=R*(Vine?1.27:2.37);
                    City.Quad(L-W,H-W,H+Ridge,L+Ridge,Color);
                    City.Quad(L+Ridge,H+Ridge,H+W,L+W,Shade(Color,Vine?1.41:.86));
                    if(Vine&&K==0&&U%2==1)
                        City.Pole(L-Up(.22),L+Up(1.71),.115,.09,Bark,3);
                }
            }
    }

    void Fences()
    {
        for(int32 ID=1;ID<=3;++ID)
        {
            const FPass& Lane=District.Route[ID];
            for(int32 I=7;I<Lane.Path.Num()-5;I+=ID==3?9:15)
            {
                const FVector P=Lane.Path[I],F=(Lane.Path[I+1]-Lane.Path[I-1]).GetSafeNormal2D();
                if(FMath::Abs(P.Y-Canal(P.X-CenterX))<100.) continue;
                const double Side=(I%2?1.:-1.);
                const FVector A=P+Right(F)*(Side*(Lane.Half+9.2));
                for(int32 J=-3;J<=3;++J)
                {
                    const FVector Foot=Ground(A+F*(J*4.23));
                    if(Foot.Z<6.3||!District.Available(Foot,4.2)) continue;
                    City.Loose(Foot,EProp::Paddock,F,TEXT(""),ID==3?Milk:Bark);
                }
            }
        }
    }
};
}

void FValley::Orchard()
{
    FFarms Landmarks(*this);
    Landmarks.BankTrees();
    Landmarks.Fences();
    const int32 Old=City.Detail;
    City.Detail=1;
    for(int32 J=1;J<19;++J)
        for(int32 I=1;I<13;++I)
            Landmarks.Crops(I,J);
    City.Detail=Old;
}
}
