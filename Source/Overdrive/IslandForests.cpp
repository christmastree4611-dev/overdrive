#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::IslandForests()
{
    struct FShore { double X,Y,A,B,Heading; };
    constexpr FShore Islands[]={
        {-2260.,-3150.,650.,540.,.9},{-520.,-2730.,420.,280.,-.14},
        {1090.,-3120.,765.,540.,.35},{2740.,-2610.,415.,320.,3.08},
        {2440.,3250.,730.,430.,-1.16}
    };
    const FColor Orange=RGB(0xDB462D),Ivory=RGB(0xEBDCC6),Coal=RGB(0x344452),Timber=RGB(0x8E6C44);
    FRandomStream Plants(723195);
    const auto FanPalm=[&](FVector P,double H)
    {
        const double Angle=Plants.FRandRange(-3.1f,3.1f);
        const FVector Mid=P+Up(H*.55),Tip=P+Up(H)+Az(Angle)*(H*.103);
        Pole(P-Up(.63),Mid,H*.026,H*.022,Timber,4);
        Pole(Mid,Tip,H*.022,H*.013,Shade(Timber,.8),4);
        for(int32 I=0;I<9;++I)
        {
            const FVector F=Az(Angle+I*2.4),W=Right(F)*(H*.091);
            const FVector Crown=Tip+F*(H*.23)+Up((.19-I*.019)*H);
            const FVector End=Tip+F*(H*.40)+Up((.12-I*.049)*H);
            const FColor Tint=Mix(RGB(0x87AC43),RGB(0x326539),I*.13);
            Tri(Tip,Crown-W,Crown+W,Tint);
            Tri(Crown+W,Crown-W,End,Shade(Tint,.82));
        }
        if(H>15.) D.Wall(Mid,FVector(.44,.44,H),FVector::ForwardVector,false);
    };

    const auto Beacon=[&](FVector P,double H)
    {
        Pole(P-Up(2.7),P+Up(2.),7.5,6.2,Coal,12);
        for(int32 J=0;J<6;++J)
        {
            const double T=J/6.,U=(J+1)/6.;
            Pole(P+Up(H*T),P+Up(H*U),5.44-2.5*T,5.44-2.5*U,J%2?Ivory:Orange,14);
        }
        const FVector Top=P+Up(H);
        D.Wall(P+Up(H*.5),FVector(7.2,7.2,H));
        Pole(Top-Up(.6),Top+Up(.51),3.2,5.27,Coal,16);
        Pole(Top+Up(.51),Top+Up(.57),5.27,.001,Ivory,16);
        Pole(Top+Up(.57),Top+Up(5.3),2.76,2.76,Coal,12);
        Pole(Top+Up(1.82),Top+Up(5.16),2.79,2.79,RGB(0xE4D69C),12,EMat::Lamp);
        Pole(Top+Up(5.25),Top+Up(7.45),3.85,.31,Orange,12);
        Pole(Top+Up(7.31),Top+Up(11.3),.16,.09,Coal,5);
        Box(Top+Up(11.5),FVector(.34,.34,.54),Orange,EMat::Neon);
        for(int32 I=0;I<12;++I)
        {
            const FVector F=Az(I*PI/6.),V=Az((I+1)*PI/6.);
            Pole(Top+F*2.8+Up(1.77),Top+F*2.8+Up(5.27),.14,.14,Coal,4);
            Pole(Top+F*4.82+Up(.5),Top+F*4.82+Up(1.74),.08,.08,Coal,4);
            Pole(Top+F*4.82+Up(1.74),Top+V*4.82+Up(1.74),.09,.09,Coal,4);
        }
    };

    for(int32 K=0;K<int32(UE_ARRAY_COUNT(Islands));++K)
    {
        if(K<3) continue; // Basalt, Tandem and Frostline have dedicated scenery.
        const auto& Site=Islands[K];
        const auto Spot=[&](double Angle,double Radius)
        {
            const double X=Site.X+Site.A*Radius*FMath::Cos(Angle),Y=Site.Y+Site.B*Radius*FMath::Sin(Angle);
            return FVector(X,Y,D.Bed(X,Y));
        };
        FVector Light=Spot(Site.Heading,.87);
        for(double Radius=1.04;Radius>.65;Radius-=.023)
        {
            const FVector P=Spot(Site.Heading,Radius);
            if(P.Z>4.7) { Light=P; break; }
        }
        if(K==0||K==2||K==3) Beacon(Light,K==2?54.:36.);
        // Thickets are concentrated at a few coves and thin towards the ridge.
        // The smaller canopies only need a handful of faces at racing speed.
        for(int32 I=0;I<23;++I)
        {
            const double Angle=Plants.FRandRange(-3.14f,3.14f);
            const FVector Hub=Spot(Angle,Plants.FRandRange(.41f,.98f));
            for(int32 J=0;J<7;++J)
            {
                FVector P=Hub+Az(Plants.FRandRange(0.f,6.28f))*Plants.FRandRange(3.f,44.f);
                FVector N;
                P.Z=D.Bed(P.X,P.Y,&N);
                if(P.Z<1.34 || N.Z<.59 || FVector::DistSquared2D(P,Light)<17.*17.) continue;
                if(K==3&&FMath::Abs(P.Y+2401.)<89.) continue;
                if(K==4&&(!Open(P,34.,58,58)||!Open(P,12.,60,60))) continue;
                if(K==4&&P.Y>3540.&&P.X>2200.&&P.X<2660.) continue;
                const double H=Plants.FRandRange(8.9f,20.1f);
                if(K==0 || P.Z>61.) Pine(P,H);
                else FanPalm(P,H);
            }
        }
        for(int32 I=0;I<17;++I)
        {
            const double Angle=I*2.4+Site.Heading;
            const FVector P=Spot(Angle,Plants.FRandRange(.74f,1.01f));
            if(P.Z<-.32 || FVector::DistSquared2D(P,Light)<30.*30.) continue;
            if(K==3&&FMath::Abs(P.Y+2401.)<93.) continue;
            if(K==4&&(!Open(P,48.,58,58)||!Open(P,23.,60,60))) continue;
            if(K==4&&P.Y>3540.&&P.X>2200.&&P.X<2660.) continue;
            Boulder(P,Plants.FRandRange(3.5f,14.f),K==3);
        }
        if(K==4)
            for(int32 I=-2;I<=2;++I)
            {
                const double X=Site.X+I*188.;
                const FVector P(X,Site.Y,D.Bed(X,Site.Y));
                Windmill(P,61.+8.*FMath::Cos(double(I)));
            }
    }
}
}
