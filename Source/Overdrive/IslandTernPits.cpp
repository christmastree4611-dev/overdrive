#include "IslandTern.h"

namespace OD::Aurora::Tern
{
namespace
{
struct FPaddock
{
    FCity& City;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Navy=RGB(0x172A46),Steel=RGB(0x586476),Tyre=RGB(0x242935),Panel=RGB(0xA1B5BF);
    const FColor Ice=RGB(0xDCF4F5),Sand=RGB(0xFFE598),Orange=RGB(0xE35227),Sky=RGB(0x299FC7);
    const FColor Mint=RGB(0x2DDAC2),Sun=RGB(0xF5B121),Cloud=RGB(0xF9F2DE),Cherry=RGB(0xE53039);
    const FColor Glass=RGB(0x4D7693);

    void Arch(FVector O,FVector F,bool Dirt,bool IsEntry=false)
    {
        const double W=Dirt?16.7:11.96;
        const FVector R=Right(F);
        const FColor Hue=Dirt?Orange:Sky,Signal=Dirt?Sand:Mint;
        if(!IsEntry)
        {
            const int32 N=Dirt?10:7;
            for(int32 I=-N;I<N;++I)
                for(int32 J=0;J<2;++J)
                {
                    const FVector Q=O+R*(I+.5)+F*J+Up(.058);
                    City.Stripe(Q-F*.51,Q+F*.51,1.,(I+J)%2?Cloud:Tyre);
                }
            for(int32 I=0;I<8;++I)
            {
                const FVector Q=O-F*(7.+I*7.8)+R*((I%2?1.:-1.)*(Dirt?4.:2.9))+Up(.054);
                City.Stripe(Q-R*1.67,Q+R*1.67,.27,Cloud);
                for(double S:{-1.,1.})
                    City.Stripe(Q+R*(S*1.57),Q+R*(S*1.57)-F*2.11,.24,Cloud);
            }
        }
        const FVector Crown=O+Up(11.51);
        for(double S:{-1.,1.})
        {
            const FVector Post=O+R*(W*S),Tip=Post+R*(S*1.9)-F*2.34+Up(17.6);
            City.Solid(Post+Up(4.98),FVector(2.14,1.81,12.04),Navy,EMat::Metal,F,false);
            City.Box(Post+Up(3.17),FVector(2.32,1.98,4.8),Hue,EMat::Metal,F);
            City.Pole(Post+Up(2.7),Tip,.98,.28,Hue,6);
            City.Pole(Tip,Crown-Right(F)*(S*2.),.21,.21,Steel,5);
            City.Pole(Tip,Tip+Up(.55),.26,.22,Signal,6,EMat::Lamp);
            for(int32 I=0;I<4;++I)
                City.Box(Post+Up(4.76+I*.37),FVector(2.4,2.14,.153),Signal,EMat::Lamp,F);
        }
        City.Solid(Crown,FVector(2.2,2.*W+4.,3.6),Navy,EMat::Matte,F,false);
        const TCHAR* Sign=IsEntry?TEXT("TERN POINT"):Dirt?TEXT("CLAY / MX"):TEXT("TERN / KART");
        City.Board(Crown-F*1.27,-F,W*2.+2.7,3.57,Sign,Tyre,Signal);
        City.Board(Crown+F*1.27,F,W*2.+2.7,3.57,TEXT("TERN POINT"),Hue,Cloud);
        for(int32 K=-2;K<=2;++K)
        {
            const FVector Light=Crown-Up(2.11)+R*(K*W*.31);
            City.Box(Light,FVector(1.28,2.42,.52),Signal,EMat::Lamp,F,true);
            if(City.Owner&&K%2==0) City.D.StreetLight(Light-Up(.4),Signal,601.f,22.f);
        }
    }

    void Row(FVector Start,FVector F,bool Dirt)
    {
        const FVector R=Right(F);
        const FColor Hue=Dirt?Orange:Sky,Accent=Dirt?Sand:Mint;
        const FVector Garage=Start+R*(Dirt?47.:43.)-Up(.17);
        City.Slab(Garage-R*14.-Up(.32),FVector(181.,32.,.83),Steel,EMat::Road);
        const FColor Paint[]={Hue,Tyre,Orange,Cherry,Steel,Sky,Navy,Hue};
        for(int32 I=0;I<8;++I)
        {
            const FVector Q=Garage+F*((I-3.5)*18.);
            const FColor Shell=Paint[I];
            City.Solid(Q+Up(3.4),FVector(17.88,14.,7.6),Navy,EMat::Metal,F);
            City.Box(Q+Up(6.97)-R*1.1,FVector(18.,17.6,1.03),Shell,EMat::Metal,F,true);
            City.Box(Q+Up(6.48)-R*10.,FVector(17.6,.26,.18),Cloud,EMat::Lamp,F);
            for(double S:{-1.,1.})
            {
                const FVector Door=Q-R*7.04+F*(S*4.16);
                City.Box(Door+Up(2.15),FVector(7.71,.22,4.28),Steel,EMat::Metal,F);
                City.Box(Door+Up(3.14)-R*.14,FVector(7.25,.17,.71),Glass,EMat::Glass,F);
                City.Box(Door+F*(S*4.06)+Up(3.1)-R*.14,FVector(.54,1.12,6.45),Shell,EMat::Metal,F);
                const FVector A=Door+Up(.15)-R*.28+F*4.13;
                City.Stripe(A,A-R*7.94,.14,Cloud);
            }
            const TCHAR* Number[]={TEXT("01"),TEXT("02"),TEXT("03"),TEXT("04"),TEXT("05"),TEXT("06"),TEXT("07"),TEXT("08")};
            City.Board(Q+Up(5.38)-R*7.39,-R,6.5,1.87,Number[I],Tyre,Accent);
            City.Box(Q+Up(7.91),FVector(2.74,4.71,.93),Panel,EMat::Metal,F);
            if(I%2==0) City.Box(Q+Up(8.34)+F*4.,FVector(1.93,2.11,1.74),Steel,EMat::Metal,F);
            if(I==0||I==7)
            {
                City.Pole(Q+Up(7.47),Q+Up(16.6),.14,.084,Steel);
                City.Box(Q+Up(15.4)+F*2.14,FVector(4.28,.16,2.4),Shell,EMat::Matte,F);
                City.Box(Q+Up(15.4)+F*1.21,FVector(.35,.19,2.45),Accent,EMat::Lamp,F);
            }
        }
        const FVector Office=Garage+Up(9.72);
        City.Solid(Office,FVector(28.,13.3,4.8),Steel,EMat::Metal,F);
        City.Box(Office+Up(.12),FVector(28.4,13.61,3.01),Glass,EMat::Glass,F);
        for(int32 I=-4;I<=4;++I)
            City.Box(Office+F*(I*3.53),FVector(.24,13.8,4.44),Navy,EMat::Metal,F);
        City.Box(Office+Up(2.24),FVector(30.97,14.3,.41),Hue,EMat::Metal,F,true);
        City.Board(Office+Up(3.73)-R*5.5,-R,26.,2.75,Dirt?TEXT("MOTO CLUB"):TEXT("RACE CONTROL"),Navy,Accent);
    }

    void Stand(FVector O,FVector Out,FColor Hue)
    {
        const FVector F=Right(Out);
        City.D.Wall(O+Up(2.81),FVector(61.,13.,6.06),F,false);
        for(int32 J=0;J<8;++J)
        {
            const double H=1.01+J*.681;
            const FVector RowBase=O+Out*(5.25-1.5*J);
            City.Box(RowBase+Up(H*.5-.16),FVector(60.,1.53,H+.34),Steel,EMat::Matte,F);
            for(int32 K=-2;K<=2;++K)
                City.Box(RowBase+F*(K*11.72)+Up(H+.25),FVector(10.54,1.04,.54),
                         (J+K)%4?Hue:Cloud,EMat::Matte,F);
        }
        for(int32 K=-2;K<=2;++K)
        {
            const FVector Post=O+F*(K*14.64)-Out*6.31;
            City.Pole(Post,Post+Up(14.1),.41,.3,Navy,6);
            City.Pole(Post+Up(13.95),Post+Out*14.8+Up(11.4),.19,.19,Navy,5);
        }
        City.Box(O+Up(11.71),FVector(62.,17.07,.54),Navy,EMat::Matte,F,true);
        City.Box(O+Up(11.81)+Out*8.57,FVector(62.1,.53,1.11),Hue,EMat::Metal,F);
        City.Box(O+Up(11.27)+Out*8.34,FVector(61.87,.63,.21),Ice,EMat::Lamp,F,true);
        City.Board(O+Up(1.08)+Out*6.43,Out,56.2,1.62,TEXT("TERN  /  MOTORSPORT"),Navy,Cloud);
    }

    void Mast(FVector O,FVector Out,double Height)
    {
        City.Solid(O+Up(1.14),FVector(2.54,2.54,2.51),Navy);
        City.Pole(O+Up(2.),O+Up(Height),.61,.24,Steel,8,EMat::Metal);
        const FVector Q=O+Up(Height),F=Right(Out);
        City.Box(Q,FVector(8.25,.78,2.81),Navy,EMat::Metal,F,true);
        for(int32 I=-2;I<=2;++I)
            City.Box(Q+Out*.47+F*(1.61*I),FVector(1.48,.36,2.48),Ice,EMat::Lamp,F,true);
        City.Pole(Q+Up(1.11),Q+Up(1.97),.17,.23,Cherry,5,EMat::Lamp);
        if(City.Owner) City.D.StreetLight(Q+Out*1.26,Ice,1923.f,51.f);
    }

    void Build()
    {
        const FVector Kart(-4700.,1388.,TrackZ),Dirt(-4290.,1230.,TrackZ);
        Arch(FVector(-4514.,995.,12.),South,false,true);
        Arch(Kart-East*5.,-East,false);
        Arch(Dirt+East*5.,East,true);
        Row(Kart,-East,false);
        Row(Dirt,East,true);
        for(int32 I=-1;I<=1;++I)
        {
            Stand(FVector(-4050.+I*67.,1196.,Ground),South,I?Orange:Sun);
            Stand(FVector(-4700.+I*62.,1418.,Ground),-South,I?Sky:Mint);
        }
        Stand(FVector(-4922.,1718.,Ground),-South,Sky);
        Stand(FVector(-4317.,1454.,Ground),-South,Orange);
        Stand(FVector(-3960.,1436.,Ground),-South,Orange);
        for(double X:{-4393.,-4202.,-3897.,-3700.})
            Mast(FVector(X,1194.,Ground),South,28.);
        for(double X:{-4806.,-4590.})
            Mast(FVector(X,1417.,Ground),-South,24.);
        Mast(FVector(-5084.,1608.,Ground),East,29.);
        Mast(FVector(-4720.,1661.,Ground),-South,30.);
        City.Board(FVector(-4498.,1194.,15.),-South,12.,2.6,TEXT("MX   01"),Navy,Sun);
        City.Board(FVector(-4530.,1194.,15.),-South,12.,2.6,TEXT("KART   02"),Navy,Mint);
        for(double S:{-1.,1.})
        {
            City.Pole(FVector(-4514.+S*16.,1194.,9.),FVector(-4514.+S*16.,1194.,14.),.33,.24,Steel);
            for(int32 K=0;K<5;++K)
            {
                const FVector Q(-4514.+S*10.3,1037.+K*36.,11.94-1.31*Ramp(0.,4.,double(K)));
                City.Pole(Q-Up(1.84),Q+Up(9.),.17,.11,Navy);
                City.Box(Q+Up(7.37)+South*2.,FVector(.19,4.24,2.71),S>0.?Orange:Sky);
                City.Box(Q+Up(7.37)+South*2.96,FVector(.21,.43,2.74),Cloud);
            }
        }
    }
};
}

void Paddock(FCity& City)
{
    FPaddock Park{City};
    Park.Build();
}
}
