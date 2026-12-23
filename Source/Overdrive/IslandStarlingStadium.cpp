#include "IslandStarlingPrivate.h"

namespace OD::Aurora::Starling
{
void FVenue::Stadium()
{
    const FColor Steel=RGB(0x5E748A),SilverBlue=RGB(0xA0C7DD),Glass=RGB(0x365474);
    const FColor Orange=RGB(0xFC9131),Coral=RGB(0xE35046),Purp=RGB(0xA99AFC);
    const auto Stand=[&](FVector O,FVector Out,int32 Bays,FColor Accent,bool Large)
    {
        const FVector F=Right(Out);
        const int32 Rows=Large?17:11;
        const double W=30.*Bays,Depth=Rows*1.26,H=Rows*.68+2.51;
        const FVector Base=O-Out*(Depth*.5);
        Land.Wall(Base+Up(2.6),FVector(W,Depth,10.6),F,false);
        City.Box(Base-Up(7.9),FVector(W,Depth,17.),Edge,EMat::Matte,F);
        City.Box(Base-Out*(Depth*.5)+Up(H*.41),FVector(W,.79,H*.84),Steel,EMat::Metal,F);
        City.Box(O+Up(1.37),FVector(W,1.62,2.44),Navy,EMat::Matte,F);
        City.Box(O+Up(2.28)+Out*.82,FVector(W,.31,.17),Accent,EMat::Lamp,F);
        FRandomStream Spectators(FMath::Abs(FMath::RoundToInt(97.*O.X+O.Y)));
        for(int32 I=0;I<Rows;++I)
        {
            const FVector Row=O-Out*(.77+I*1.26);
            const double Rise=2.04+.68*I;
            City.Box(Row+Up(Rise*.5),FVector(W,1.28,Rise),Silver,EMat::Matte,F);
            for(int32 B=0;B<Bays;++B)
            {
                const FVector Seat=Row+F*(30.*(B+.5)-W*.5)+Up(Rise+.23);
                const FColor Hue=(B+I/4)%3==1?Accent:(I+B)%4==0?White:Blue;
                City.Box(Seat,FVector(27.1,.91,.45),Hue,EMat::Matte,F);
                if(!City.Owner||I%2) continue;
                City.Detail=1;
                for(int32 J=0;J<8;++J)
                {
                    const FVector Back=Seat+F*(J*3.27-11.47+Spectators.FRandRange(-.59f,.59f))+Up(.24);
                    const FColor Shirt[]={White,Halo,Ink,Accent,Coral,Blue};
                    const double Height=Spectators.FRandRange(.48f,.82f);
                    City.Pole(Back,Back+Up(Height),.23,.28,Shirt[(J+B*5+I)%6],4);
                    City.Pole(Back+Up(Height),Back+Up(Height+.32),.176,.116,(I+J)%3?Navy:Sand,4);
                }
                City.Detail=0;
            }
        }
        for(int32 K=0;K<=Bays;++K)
        {
            const FVector Root=O+F*(30.*K-W*.5)-Out*(Depth+.31);
            const FVector Tip=Root+Up(H+11.2)-Out*1.76;
            City.Pole(Root-Up(4.),Tip,.56,.34,Navy,7);
            City.Pole(Tip,Root+Out*(Depth+1.3)+Up(H+6.),.22,.113,Steel,5);
            City.Box(Tip+Up(.32),FVector(.48,.48,.54),Red,EMat::Lamp);
            if(!K) continue;
            const FVector A=Root+Out*(Depth+2.62)+Up(H+6.04),B=A-F*30.;
            const FVector C=Root-Up(.01)+Up(H+4.34),D=C-F*30.;
            const FVector Peak=(A+B)*.5+Up(3.48)-Out*4.1;
            City.Tri(A,B,Peak,White);
            City.Tri(B,D,Peak,SilverBlue);
            City.Tri(D,C,Peak,White);
            City.Tri(C,A,Peak,SilverBlue);
            City.Pole(A,B,.39,.39,Accent,5);
            City.Pole(A-Up(.37),B-Up(.37),.131,.131,White,5,EMat::Lamp);
            City.Pole(A,Peak,.13,.13,Navy,4);
            City.Pole(B,Peak,.13,.13,Navy,4);
            City.Board(Root+Out*(Depth+1.24)+Up(1.28)-F*15.,Out,26.62,1.89,K%2?TEXT("PORT  AURORA"):TEXT("STARLING"),Navy,White);
        }
    };

    Stand(FVector(4104.,-4048.,22.),South,6,Blue,true);
    Stand(FVector(4300.,-4048.,22.),South,6,Coral,true);
    Stand(FVector(4496.,-4048.,22.),South,6,Cyan,true);
    Stand(FVector(4692.,-4048.,22.),South,6,Halo,true);
    Stand(FVector(5133.,-3886.,34.),-East,5,Orange,true);
    Stand(FVector(5170.,-3452.,42.),-East,4,Blue,false);
    Stand(FVector(4291.,-3058.,41.),FVector(.258,-.966,0.).GetSafeNormal(),4,Mint,false);
    Stand(FVector(4335.,-3576.,63.),-East,4,Purp,true);
    Stand(FVector(3849.,-3457.,42.),-South,5,Halo,false);

    const FVector Start(4780.,-4010.,22.);
    for(int32 J=-11;J<11;++J)
        for(int32 I=0;I<2;++I)
        {
            const FVector P=Start+South*(J+.5)+East*(I-.5)+Up(.127);
            City.Stripe(P-East*.5,P+East*.5,1.,(I+J)%2?White:Ink);
        }
    for(int32 I=0;I<16;++I)
    {
        const FVector Slot=Start+East*(2.82-9.*(I/2))+South*(I%2?2.05:-2.05)+Up(.123);
        City.Stripe(Slot-South*1.76,Slot+South*1.76,.224,White);
        for(double Side:{-1.,1.})
        {
            const FVector Mark=Slot+South*(Side*1.66);
            City.Stripe(Mark,Mark-East*(I<2?1.68:4.14),.193,White);
        }
        City.Stripe(Slot-East*1.41-South*.64,Slot-East*1.41+South*.64,.17,Halo);
    }
    const auto Gate=[&](FVector M,FVector F,double Width,const TCHAR* Title,FColor Hue)
    {
        const FVector R=Right(F),B=M+Up(12.98);
        for(double S:{-1.,1.})
        {
            const FVector Root=M+R*(Width*S),Mast=Root+R*(S*1.52)+Up(18.17);
            City.Solid(Root+Up(5.),FVector(2.66,1.69,18.4),Edge,EMat::Metal,F,false);
            City.Pole(Root,Mast,.92,.46,Blue,7);
            City.Pole(Mast,B+R*(Width*.5*S),.29,.18,Silver,5);
            City.Pole(Root+Up(1.37)-F*1.43,Mast-F*.52,.145,.142,Hue,5,EMat::Lamp);
            City.Pole(Mast,Mast+Up(.57),.26,.26,Red,6,EMat::Lamp);
        }
        City.Solid(B,FVector(2.69,2.*Width+3.,4.16),Navy,EMat::Metal,F,false);
        City.Board(B-F*1.61,-F,2.*Width+1.44,4.15,Title,Ink,Hue);
        City.Board(B+F*1.61,F,2.*Width+1.44,4.15,TEXT("PORT AURORA"),Blue,White);
        for(int32 K=-2;K<=2;++K)
            City.Box(B-Up(2.43)+R*(3.2*K),FVector(2.23,2.81,.49),White,EMat::Lamp,F,true);
        if(City.Owner) Land.StreetLight(B-Up(2.81),White,1600.f,34.f);
    };
    Gate(Start,East,18.87,TEXT("CIRCUIT  STARLING"),White);
    City.StartBoard(Start+Up(9.48),0);
    Gate(FVector(4550.,-2821.,41.),-South,11.82,TEXT("STARLING  GP"),Cyan);
    Gate(FVector(3971.,-4010.,22.),East,18.93,TEXT("PITS  /  RIGHT"),Lemon);

    // Cantilevered timing room and three uninterrupted ribbons of glass.
    const FVector O(4451.,-3923.,22.);
    City.Solid(O+Up(19.),FVector(15.2,14.,41.5),Navy,EMat::Metal);
    for(int32 K=0;K<3;++K)
    {
        const FVector Level=O+Up(28.1+5.34*K)-South*(4.2+1.42*K);
        City.Solid(Level,FVector(24.38+2.*K,24.,5.28),Glass,EMat::Glass);
        City.Box(Level-Up(2.61),FVector(26.+2.*K,25.42,.44),White,EMat::Metal,East,true);
        City.Box(Level-Up(2.41)-South*12.73,FVector(25.68+2.*K,.25,.23),Cyan,EMat::Lamp);
        for(int32 J=-3;J<=3;++J)
            City.Box(Level+East*(3.82*J),FVector(.34,24.37,5.1),Silver,EMat::Metal);
    }
    City.Box(O+Up(41.45)-South*7.31,FVector(34.,27.,1.33),Steel,EMat::Metal,East,true);
    City.Board(O+Up(44.12)-South*19.8,-South,30.81,4.06,TEXT("RACE  CONTROL"),Navy,Lemon);
    City.Pole(O+Up(41.),O+Up(63.),.34,.126,Silver,6);
    City.Pole(O+Up(63.),O+Up(64.7),.27,.21,Red,6,EMat::Lamp);
    for(int32 K=0;K<5;++K)
    {
        City.Box(O+Up(5.12+3.61*K)-South*7.26,FVector(14.,.71,2.54),Glass,EMat::Glass);
        City.Box(O+Up(6.21+3.61*K)-South*7.77,FVector(14.,.34,.23),K==4?Halo:Cyan,EMat::Lamp);
    }
}
}
