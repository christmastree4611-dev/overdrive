#include "IslandLumen.h"

namespace OD::Aurora::Lumen
{
void YachtClub(FCity& City)
{
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor White=RGB(0xF2EEE1),Blue=RGB(0x237DA1),Sky=RGB(0x75C7E4),Steel=RGB(0x435E71);
    const FColor Mint=RGB(0x26E7B5),Amber=RGB(0xF4BC43),Red=RGB(0xF24A4B),Wood=RGB(0xBD8B56);
    const FColor Navy=RGB(0x1D3852),Tan=RGB(0xE8C890),Rose=RGB(0xF14777);
    const FColor Paint[]={Blue,Amber,Rose,Steel,Mint,Red};

    // Mooring fingers remain outside the 72m Southern Gyre turn radius.
    const auto Boardwalk=[&](FVector P,double W,double D)
    {
        City.Box(P-Up(.48),FVector(W,D,.96),Wood,EMat::Matte,East,true);
        City.D.Wall(P-Up(.97),FVector(W,D,1.94));
        for(double K:{-1.,1.})
        {
            const FVector Edge=P+(W>D?South*(K*D*.5):East*(K*W*.5));
            const FVector Axis=W>D?East:South;
            City.Box(Edge-Up(.17),FVector(FMath::Max(W,D)+.16,.27,.53),Navy,EMat::Metal,Axis);
            City.Box(Edge+Up(.091),FVector(FMath::Max(W,D)+.18,.32,.104),White,EMat::Matte,Axis);
        }
    };
    Boardwalk(FVector(3617.,3380.,1.78),11.,187.);
    for(int32 J=0;J<6;++J)
    {
        const FVector Tip(3571.,3300.+J*31.,1.78);
        Boardwalk(Tip+East*20.3,40.6,3.72);
        for(double T:{1.6,16.8,39.26})
        {
            const FVector Base=Tip+East*T;
            City.Pole(Base-Up(12.),Base+Up(1.36),.31,.31,Steel,7);
            City.Pole(Base+Up(1.36),Base+Up(1.78),.36,.21,White,7,EMat::Lamp);
            City.Pole(Base+Up(1.78),Base+Up(2.13),.26,.012,Red,7);
        }
        for(int32 I=0;I<2;++I)
            for(double S:{-1.,1.})
            {
                const FVector Dock(Tip.X+9.+I*19.1,Tip.Y+S*6.69,.0);
                if(J==0&&S<0.&&I==1) continue;
                City.Floating(Dock,-East,Paint[(J+2*I+int32(S>0.))%6],true);
            }
    }
    for(int32 J=0;J<3;++J)
        for(double S:{-1.,1.})
            City.Floating(FVector(3619.-22.*J,3248.+S*34.,0.),East,S>0.?Red:Mint,false);

    // A continuous sloping jetty lets pedestrians and bikes reach the boats.
    // Each end follows the same local terrain samples used by the suspension.
    constexpr int32 Sections=34;
    const auto Span=[&](int32 I)
    {
        const double X=3622.+I*4.2,Y=3312.;
        double Z=1.78+12.18*Ramp(3625.,3744.,X);
        for(double S:{-4.2,0.,4.2}) Z=FMath::Max(Z,City.D.Bed(X,Y+S)+.158);
        return FVector(X,Y,Z);
    };
    for(int32 I=0;I<Sections;++I)
    {
        const FVector A=Span(I),B=Span(I+1),W=South*4.21;
        City.Quad(A-W,B-W,B+W,A+W,I%3?Wood:Shade(Wood,.94));
        City.D.Floor(A-W,B-W,B+W,A+W,ESurface::Gravel);
        City.Stripe(A-W+Up(.023),A+W+Up(.023),.063,Steel);
        for(double S:{-1.,1.})
        {
            const FVector P=A+W*S,Q=B+W*S;
            City.Quad(P,Q,Q-Up(.63),P-Up(.63),Steel);
            City.Pole(P+Up(.94),Q+Up(.94),.059,.059,White,5);
            City.Pole(P-Up(6.43),P+Up(1.1),.14,.13,Navy,6);
            City.D.Wall((P+Q)*.5+Up(.37),FVector(4.33,.27,1.62),East,false);
            if(I%4==0) City.Box(P+Up(1.14),FVector(.28,.29,.23),Amber,EMat::Lamp);
        }
    }

    const FVector Watch(3617.,3296.,1.78);
    City.Solid(Watch+Up(6.29),FVector(6.91,7.03,12.62),White);
    for(int32 J=0;J<4;++J)
        City.Box(Watch+Up(2.43+J*3.06),FVector(7.08,7.17,1.46),Red);
    City.Solid(Watch+Up(14.83),FVector(10.22,9.96,5.13),Navy,EMat::Glass);
    City.Box(Watch+Up(17.61),FVector(11.67,11.54,.61),Tan,EMat::Matte,East,true);
    City.Board(Watch-East*5.46+Up(12.67),-East,11.1,2.48,TEXT("LUMEN"),Navy,Mint);
    City.Pole(Watch+Up(17.62),Watch+Up(22.46),.32,.29,Steel,7);
    City.Pole(Watch+Up(22.39),Watch+Up(23.1),.58,.49,Mint,8,EMat::Lamp);

    // Open-sided yacht club and an awning overlooking the moored boats.
    const FVector Club(3726.,3395.,13.93);
    City.Slab(Club-Up(1.98),FVector(48.,109.,4.12),Tan);
    City.Solid(Club+Up(5.29),FVector(32.,71.,10.53),Steel,EMat::Glass);
    City.Box(Club+Up(10.59),FVector(39.,76.,1.28),White,EMat::Matte,East,true);
    City.Board(Club-East*19.66+Up(10.49),-East,53.,3.89,TEXT("LUMEN  /  YACHT CLUB"),Navy,Amber);
    for(int32 J=-5;J<=5;++J)
    {
        const FVector Post=Club+South*(J*6.71)-East*18.78;
        City.Solid(Post+Up(5.19),FVector(.61,.64,10.25),White,EMat::Matte,East,false);
        City.Box(Post+Up(4.68)-South*3.31,FVector(5.87,6.61,.41),J%2?Blue:Sky,EMat::Matte,East,true);
    }
    for(double S:{-1.,1.})
    {
        const FVector Spot=Club+South*(S*43.);
        for(int32 I=-2;I<=2;++I)
            City.Parasol(Spot+East*(8.1*I)+Up(.11),3.46,I%2?Amber:Mint);
    }
}
}
