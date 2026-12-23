#include "IslandVale.h"

namespace OD::Aurora::Vale
{
void FValley::Pave()
{
    const FColor Grey=RGB(0x4D5052),Cream=RGB(0xEEE4C5),Yellow=RGB(0xEAB535);
    const FColor Rail=RGB(0x9B9A86),Brick=RGB(0xB14C38),Dark=RGB(0x3A4652);
    const FColor Gravel=RGB(0xA69171),Earth=RGB(0x946543),Rust=RGB(0xC8894D);
    const FColor Turf=RGB(0x758642),Mint=RGB(0xA8DF9F);
    for(int32 ID=0;ID<Count;++ID)
    {
        const FPass& Lane=Route[ID];
        const bool Asphalt=ID<2;
        const double W=Lane.Half;
        City.Map.Roads.Add(Lane.Path);
        City.Map.RoadWidths.Add(float(2.*W));
        double Spacing=0.;
        for(int32 I=1;I<Lane.Path.Num();++I)
        {
            const FVector A=Lane.Path[I-1],B=Lane.Path[I],P=(A+B)*.5;
            const FVector U=Lane.RightEdge[I-1],V=Lane.RightEdge[I];
            const FVector F=(B-A).GetSafeNormal2D();
            const double X=P.X-CenterX,Y=P.Y;
            const bool Causeway=!ID&&X<1465.&&X>835.;
            const bool Crossing=ID&&FMath::Abs(Y-Canal(X))<76.;
            const bool Bridge=Causeway||Crossing;
            const bool Join=(X>448.&&Y>561.&&Y<660.&&(!ID||ID==1)&&X<755.)||
                            (!ID&&X>1465.)||((ID>0&&X>4.&&X<296.&&Y>555.)&&!Clear(P,12.,ID));
            const FVector L=A-U*W,R=A+U*W,H=B+V*W,G=B-V*W;
            const FVector Lift=Up(ID==0?.012:ID==4?.008:ID==1?.036:.026);
            const FColor Surface=Asphalt?Grey:ID==2?Earth:Gravel;
            City.Quad(L+Lift,G+Lift,H+Lift,R+Lift,Surface,EMat::Road);
            City.RoadMask(L+Lift,Asphalt?(ID?1.17:2.16):W,Asphalt?1.:-1.,Asphalt?1.:-1.);
            Data.BankedFloor(L,G,H,R,Lane.Material);
            const double Length=FVector::Dist2D(A,B);
            Spacing+=Length;
            const FVector Paint=Lift+Up(.027);
            if(Bridge)
            {
                const FVector Drop=Up(Causeway?1.72:1.11);
                City.Quad(R-Drop,H-Drop,G-Drop,L-Drop,Dark);
                Data.Wall(P-Drop+Up(.33),FVector(Length+.3,2.*W,.72),F,false);
            }
            if(Asphalt&&!Join)
            {
                for(double S:{-1.,1.})
                    City.RoadLine(A+U*(S*.20)+Paint,B+V*(S*.20)+Paint,.147,Yellow);
                if(!ID&&I%2)
                    for(double S:{-1.,1.})
                        City.RoadLine(A+U*(S*5.6)+Paint,B+V*(S*5.6)+Paint,.161,Cream);
            }
            for(double S:{-1.,1.})
            {
                const FVector J=A+U*(S*W),K=B+V*(S*W);
                const FVector M=(J+K)*.5;
                if(Bridge)
                {
                    const FVector Drop=Up(Causeway?1.76:1.15);
                    City.Quad(J,K,K-Drop,J-Drop,Causeway?Brick:Rail);
                    City.Quad(J,K,K+Up(.59),J+Up(.59),Rail);
                    City.Pole(J+Up(1.11),K+Up(1.11),.122,.122,Causeway?Brick:Dark,5);
                    for(double T:{.0,.5})
                    {
                        const FVector Q=FMath::Lerp(J,K,T);
                        City.Box(Q+Up(.81),FVector(.16,.18,.66),Dark,EMat::Metal,F);
                    }
                    Data.Wall(M+Up(.47),FVector(FVector::Dist2D(J,K)+.29,.46,1.41),(K-J).GetSafeNormal2D(),false);
                    if(I%5==0)
                        City.Box(K+Up(1.28),FVector(.77,.26,.24),Cream,EMat::Lamp,F);
                }
                else
                {
                    // Crossable verges keep long farm machinery mobile
                    // outside the painted lanes, even on the northern slopes.
                    const FVector Low=J+U*(S*6.),High=K+V*(S*6.);
                    const FVector Q(Low.X,Low.Y,Data.Bed(Low.X,Low.Y)-.052);
                    const FVector T(High.X,High.Y,Data.Bed(High.X,High.Y)-.052);
                    City.Quad(J,K,T,Q,Asphalt?Gravel:ID==2?Rust:Turf);
                    Data.Floor(J,K,T,Q,ESurface::Gravel);
                }
                if(Join) continue;
                if(Asphalt)
                {
                    City.RoadLine(J-U*(S*.72)+Paint,K-V*(S*.72)+Paint,.22,Cream);
                    if(ID&&I%6==1)
                        City.Box(K-V*(S*.38)+Up(.094),FVector(.52,.19,.11),Mint,EMat::Lamp,F);
                }
                else if((I&3)==0)
                    City.RoadLine(J-U*(S*.68)+Paint,K-V*(S*.68)+Paint,.19,Cream);
                if(!Bridge&&ID>0&&ID<4&&Spacing>49.)
                {
                    const FVector Post=J+U*(S*.89)-Up(.39);
                    City.Loose(Post,EProp::Guide,F,TEXT(""),ID==2?Rust:Mint);
                }
            }
            if(Spacing>49.) Spacing=0.;
        }
    }
    Bridges();
}

void FValley::Bridges()
{
    const FVector North=-FVector::RightVector,East=FVector::ForwardVector;
    const FColor Oxide=RGB(0xAD3B2D),Red=RGB(0xDC5C35),Boxwood=RGB(0x41623E);
    const FColor Steel=RGB(0x52606C),Ivory=RGB(0xF6EBCF),Green=RGB(0x9BDB8D);
    const auto Height=[](double X)
    {
        return 4.05+16.95*Ramp(1477.,1201.,X)-9.*Ramp(1060.,820.,X);
    };
    for(double X:{880.,960.,1020.,1254.,1330.,1410.})
    {
        const FVector P=At(X,600.,Height(X));
        const double H=P.Z-Data.Bed(P.X,P.Y);
        City.Solid(P-Up(H*.5+1.98),FVector(6.63,15.4,H),Steel,EMat::Matte,East,false);
        City.Box(P-Up(2.78),FVector(7.5,24.3,2.22),Oxide,EMat::Metal,East,true);
        City.Box(P-Up(4.15),FVector(7.57,17.8,.49),Ivory);
    }
    // A pair of tied arches leaves the shipping lane open. Horizontal
    // bracing starts well above truck height and the overhead signage.
    const auto Arch=[&](int32 I,double S)
    {
        const double T=I/24.;
        return At(1020.+234.*T,600.-S*13.4,20.+48.*T*(1.-T)*4.);
    };
    for(double S:{-1.,1.})
    {
        for(int32 I=0;I<24;++I)
        {
            const FVector A=Arch(I,S),B=Arch(I+1,S),C=Arch(I,-S);
            City.Pole(A,B,1.32,1.32,I%6?Red:Oxide,6,EMat::Metal);
            City.Pole(A+Up(1.21),B+Up(1.21),.13,.13,Ivory,4,EMat::Lamp);
            if(I>0)
            {
                const FVector Foot=A-Up(A.Z-19.63);
                City.Solid((A+Foot)*.5,FVector(.44,.43,A.Z-Foot.Z),Steel,EMat::Metal,East,false);
                City.Box(Foot+Up(.28),FVector(1.14,3.62,1.79),Red,EMat::Metal);
            }
            if(I>=3&&I<=21&&I%3==0&&S>0.)
            {
                City.Pole(A,C,.62,.62,Red,5,EMat::Metal);
                Data.Wall((A+C)*.5,FVector(1.2,26.,.85),East,false);
                if(I<21) City.Pole(C,Arch(I+3,S),.28,.28,Oxide,4);
            }
        }
        const FVector Glow=Arch(12,S);
        City.Box(Glow+Up(1.76),FVector(1.44,.72,.89),Red,EMat::Neon,East);
    }

    const FVector Portal=At(904.,600.,Height(904.));
    for(double S:{-1.,1.})
    {
        const FVector P=Portal+North*(S*13.81);
        City.Solid(P+Up(5.89),FVector(2.04,2.06,13.33),Boxwood,EMat::Metal,East,false);
        City.Box(P+Up(12.98),FVector(3.1,2.75,1.93),Green,EMat::Lamp,East);
    }
    City.Solid(Portal+Up(11.41),FVector(1.48,29.,4.62),Boxwood,EMat::Matte,East,false);
    City.Board(Portal+Up(11.47)+East*.91,East,26.4,4.31,TEXT("GOLDEN VALE"),Boxwood,Ivory);
    City.Board(Portal+Up(11.47)-East*.91,-East,26.4,4.31,TEXT("A1   /   CITY"),Boxwood,Ivory);
}
}
