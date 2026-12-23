#include "IslandStarlingPrivate.h"

namespace OD::Aurora::Starling
{
void ServiceYards(FVenue& V)
{
    FCity& City=V.City;
    const FVector East=V.East,South=V.South;
    const FColor Navy=V.Navy,Ink=V.Ink,Steel=V.Slate,White=V.White,Red=V.Red;
    const FColor Silver=V.Silver,Glass=RGB(0x285171),Amber=RGB(0xFF9527);
    for(int32 End=0;End<2;++End)
    {
        const FVector F=East*(End?1.:-1.);
        const FVector O(End?4427.:4183.,-3934.,22.);
        const FColor Hue=End?V.Blue:RGB(0x0A88AC),Glow=End?V.Halo:V.Cyan;
        // A low-loader at either end doubles as a travelling workshop.
        for(int32 Row=0;Row<2;++Row)
        {
            const FVector P=O+South*(Row*24.)+F*(Row*2.);
            const FColor Team=Row?Navy:Hue;
            City.D.Wall(P+F*1.86+Up(2.03),FVector(20.52,3.12,4.24),F,false);
            City.Box(P+Up(.88),FVector(16.63,2.31,.54),Ink,EMat::Metal,F,true);
            City.Box(P+Up(2.87),FVector(16.51,3.,3.58),Team,EMat::Metal,F,true);
            City.Box(P+Up(4.72),FVector(16.67,3.18,.18),White,EMat::Metal,F);
            City.Box(P+Up(1.34),FVector(16.62,3.07,.12),White,EMat::Metal,F);
            City.Box(P+Up(4.38),FVector(16.62,3.07,.13),Glow,EMat::Lamp,F);
            City.Text(P-South*1.54+Up(3.14),-South,Row?TEXT("STARLING"):TEXT("RACE  SUPPORT"),.861,White);
            City.Text(P+South*1.54+Up(2.91),South,TEXT("PORT  AURORA"),.833,White);
            for(int32 K=-3;K<=3;++K)
                City.Box(P+F*(K*2.21)+Up(1.92)-South*1.53,FVector(1.87,.106,.764),Navy,EMat::Metal,F);
            const FVector Cab=P+F*10.34;
            City.Box(Cab+Up(1.61),FVector(3.66,2.97,1.73),Team,EMat::Metal,F);
            City.Box(Cab+Up(2.92),FVector(3.49,2.95,1.22),Glass,EMat::Glass,F);
            City.Box(Cab+Up(3.78),FVector(3.66,3.06,.71),Team,EMat::Metal,F);
            City.Box(Cab+Up(4.23)-F*.54,FVector(2.47,2.76,.56),White,EMat::Metal,F);
            City.Box(Cab+Up(1.49)+F*1.87,FVector(.17,2.42,1.43),Ink,EMat::Metal,F);
            for(int32 K=0;K<5;++K)
                City.Box(Cab+Up(1.01+.251*K)+F*1.971,FVector(.051,2.38,.072),Silver,EMat::Metal,F);
            for(double S:{-1.,1.})
            {
                const FVector Base=Cab+South*(S*1.386);
                City.Box(Base+F*1.71+Up(2.97),FVector(.16,.22,1.57),Navy,EMat::Metal,F);
                City.Box(Base+F*1.86+Up(.967),FVector(.19,.27,.27),White,EMat::Lamp,F);
                City.Box(Base+F*.97+Up(3.07)+South*(S*.36),FVector(.34,.22,.61),Ink,EMat::Metal,F);
                City.Box(P+South*(S*1.22)-F*8.29+Up(1.57),FVector(.15,.38,.47),Red,EMat::Lamp,F);
                for(double Axle:{-6.66,-5.34,-4.02,7.36,10.61})
                {
                    const FVector Wheel=P+F*Axle+South*(S*1.16)+Up(.556),Axis=South*S;
                    City.Pole(Wheel,Wheel+Axis*.38,.546,.546,Ink,11,EMat::Rubber);
                    City.Pole(Wheel+Axis*.38,Wheel+Axis*.4,.546,.31,Ink,11,EMat::Rubber);
                    City.Pole(Wheel+Axis*.4,Wheel+Axis*.417,.311,0.,Silver,11,EMat::Metal);
                    City.Pole(Wheel+Axis*.391,Wheel+Axis*.46,.163,.014,Navy,7);
                }
            }
            if(Row) continue;
            for(double Side:{-1.,1.})
            {
                const FVector Leg=P+F*(Side*7.74)-South*8.49;
                City.Pole(Leg,Leg+Up(4.39),.117,.084,Silver);
                City.Pole(Leg+Up(4.29),Leg+South*6.9+Up(4.68),.093,.103,Silver);
                City.Box(Leg+Up(.23),FVector(.47,.42,.48),Steel);
            }
            City.Box(P-South*5.12+Up(4.58),FVector(15.91,7.18,.23),Navy,EMat::Metal,F,true);
            City.Box(P-South*8.66+Up(4.29),FVector(15.94,.24,.86),Team,EMat::Matte,F);
            City.Box(P-South*8.81+Up(3.92),FVector(15.96,.16,.115),White,EMat::Lamp,F,true);
            City.Text(P-South*8.827+Up(4.38),-South,TEXT("STARLING  /  TYRE  SERVICE"),.524,White);
            if(City.Owner) City.D.StreetLight(P-South*6.71+Up(3.87),White,378.f,15.4f);
        }
        for(int32 I=0;I<4;++I)
        {
            const FVector Q=O+F*(I*4.1-6.01)-South*5.31;
            City.Solid(Q+Up(.54),FVector(3.21,1.38,1.11),Navy,EMat::Metal);
            for(int32 K=0;K<4;++K)
            {
                const FVector Wheel=Q+East*(K*.623-.94)+Up(1.67);
                City.Pole(Wheel-East*.264,Wheel+East*.266,.569,.569,Ink,12,EMat::Rubber);
                City.Pole(Wheel-East*.222,Wheel-East*.151,.581,.581,I%2?Glow:V.Halo,12);
                City.Pole(Wheel+East*.27,Wheel+East*.291,.567,0.,Ink,12);
                City.Pole(Wheel-East*.268,Wheel-East*.294,.564,0.,Steel,12);
            }
            City.Box(Q-South*.651+Up(.72),FVector(2.81,.146,.51),Hue);
            City.Box(Q-South*.752+Up(.72),FVector(1.67,.11,.099),White,EMat::Lamp);
        }
        for(double Side:{-1.,1.})
        {
            const FVector Base=O+F*(Side*11.43)-South*7.58;
            City.Pole(Base,Base+Up(11.4),.128,.073,Steel);
            City.Box(Base+Up(8.75)-South*.034,FVector(2.14,.124,4.78),Hue);
            City.Box(Base+Up(10.17)-South*.07,FVector(2.19,.16,.34),Glow,EMat::Lamp);
            City.Box(Base+Up(7.69)-South*.07,FVector(2.19,.16,.48),White);
            City.Pole(Base+Up(11.41),Base+Up(11.69),.127,.106,Amber,6,EMat::Lamp);
        }
        City.Board(O+F*3.3-South*1.27+Up(6.01),-South,9.71,1.93,End?TEXT("PIT OUT"):TEXT("PIT IN"),Navy,Glow);
        for(double S:{-1.,1.})
            City.Pole(O+F*(3.3+S*3.61)-South*1.27+Up(4.69),O+F*(3.3+S*3.61)-South*1.27+Up(5.43),.12,.12,Silver);
        for(int32 K=-1;K<=1;++K)
        {
            const FVector A=O+F*(K*11.9)-South*14.11+Up(.043);
            City.Stripe(A-East*4.77,A+East*4.77,.155,White);
            City.Stripe(A-F*4.76,A-F*4.76+South*5.2,.15,White);
        }
    }
}
}
