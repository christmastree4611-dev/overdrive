#include "IslandStarlingPrivate.h"

namespace OD::Aurora::Starling
{
void ServiceYards(FVenue& Venue);

void FVenue::PitComplex()
{
    using T=FStarling;
    const FColor Glass=RGB(0x447194),Sky=RGB(0x37B3DC),Coral=RGB(0xF34950);
    constexpr const TCHAR* Names[]={
        TEXT("01"),TEXT("02"),TEXT("03"),TEXT("04"),TEXT("05"),TEXT("06"),TEXT("07"),TEXT("08"),
        TEXT("09"),TEXT("10"),TEXT("11"),TEXT("12"),TEXT("13"),TEXT("14"),TEXT("15"),TEXT("16")
    };
    constexpr const TCHAR* Teams[]={
        TEXT("AQUILA"),TEXT("STORM"),TEXT("CITRON"),TEXT("LYRA"),TEXT("HARPOON"),TEXT("ZENITH"),TEXT("RAPID"),TEXT("COBALT")
    };
    const FColor Colors[]={Sky,Red,Halo,RGB(0xB950D0),RGB(0xFC772E),Mint,Coral,Blue};
    City.Slab(FVector(4305.,-3920.,20.98),FVector(296.,44.,1.98),Slate,EMat::Road);
    City.Slab(FVector(4305.,-3901.,20.47),FVector(267.,25.,3.02),Runoff,EMat::Road);
    ServiceYards(*this);
    const FVector Rear(4305.,-3924.,T::GradeZ);
    City.Solid(Rear+Up(3.42),FVector(208.19,.52,7.36),Navy);
    for(int32 Slot=0;Slot<T::Count;++Slot)
    {
        const FVector B=T::Box(Slot);
        const FColor Hue=Colors[Slot/2],Mark=Slot%2?Halo:Cyan;
        const FVector Q=B+South*8.67,Door=Q-East*6.31;
        City.Solid(Door+Up(3.35),FVector(.46,.61,6.96),Silver,EMat::Metal);
        City.Solid(Door+South*12.32+Up(2.72),FVector(.35,21.5,6.4),Navy,EMat::Matte);
        City.Box(Door+Up(2.22)-South*.13,FVector(.62,.71,3.54),Hue);
        City.Box(Door+Up(3.88)-South*.21,FVector(.69,.77,.19),White,EMat::Lamp);
        City.Box(Q+Up(6.02),FVector(12.92,.64,2.01),Hue,EMat::Metal);
        City.Box(Q+Up(5.1)-South*.33,FVector(12.78,.39,.17),White,EMat::Lamp);
        City.Board(Q+Up(6.06)-South*.49,-South,7.69,1.89,Teams[Slot/2],Ink,White);
        const FVector Number=Q+East*5.+Up(6.13)-South*.68;
        City.Board(Number,-South,2.71,1.9,Names[Slot],Ink,Mark);
        City.Pole(Door+Up(6.81),Door+Up(6.81)-South*4.,.149,.103,Slate,6,EMat::Metal);
        City.Board(Door+Up(6.08)-South*3.01,-East,2.78,2.31,Names[Slot],Navy,Mark);
        City.Paint(B+South*3.39+Up(.136),East,Names[Slot],1.37,Mark);
        const FVector Cab=Q+South*22.87;
        City.Board(Cab-South*.22+Up(3.46),-South,10.3,2.34,Teams[Slot/2],Hue,White);
        City.Solid(Cab+Up(.81)-South*.91,FVector(10.17,1.54,1.9),Slate,EMat::Metal);
        for(int32 K=-2;K<=2;++K)
            City.Box(Cab+East*(K*1.87)+Up(1.74)-South*1.24,FVector(1.51,1.73,.22),White,EMat::Lamp);
        City.Box(Cab+Up(1.89)-South*1.27,FVector(10.33,1.93,.16),Edge,EMat::Metal);
        for(int32 K=0;K<2;++K)
        {
            const double Side=K?1.:-1.;
            const FVector Locker=Q+East*(Side*5.)+South*7.64;
            City.Solid(Locker+Up(.81),FVector(1.4,4.2,1.72),Hue,EMat::Metal);
            City.Box(Locker+Up(1.76),FVector(1.58,4.41,.14),Ink);
            City.Box(Locker-South*1.74+Up(2.34),FVector(1.17,.29,1.08),Ink);
            City.Box(Locker-South*1.91+Up(2.34),FVector(1.02,.086,.89),Mark,EMat::Lamp);
            const FVector Rack=Q+East*(Side*4.87)+South*3.24;
            for(int32 J=0;J<4;++J)
            {
                const FVector Tire=Rack+Up(J*.378+.027);
                City.Pole(Tire,Tire+Up(.338),.516,.516,Ink,10,EMat::Rubber);
                City.Pole(Tire+Up(.302),Tire+Up(.354),.518,.511,Mark,10);
            }
            City.Pole(Rack+Up(1.48),Rack+Up(1.51),.516,0.,Ink,10);
            City.Pole(Cab+East*(Side*4.51)+Up(4.94),Q+East*(Side*4.51)+Up(4.94),.117,.117,White,5,EMat::Lamp);
        }
        if(City.Owner&&Slot%2==0) Land.StreetLight(B+Up(8.21)+South*3.2,White,937.f,23.1f);
        const FVector Deck=Q+South*11.53;
        City.Solid(Deck+Up(7.55),FVector(13.01,31.3,1.08),White,EMat::Matte,East,true);
        City.Box(Deck+Up(7.84)-South*15.57,FVector(12.88,.41,.29),Hue,EMat::Lamp);
        City.Solid(Deck+Up(10.87),FVector(13.,18.51,5.8),Glass,EMat::Glass);
        City.Box(Deck+Up(13.81),FVector(13.03,23.59,.53),Navy,EMat::Metal,East,true);
        for(int32 K=-1;K<=1;++K)
            City.Box(Deck+East*(4.27*K)+Up(10.99),FVector(.31,18.81,5.31),Silver,EMat::Metal);
        const FVector Rail=Deck-South*14.89+Up(8.96);
        City.Box(Rail,FVector(13.,.27,1.39),Glass,EMat::Glass);
        City.Box(Rail+Up(.79),FVector(13.,.19,.136),Cream,EMat::Lamp);
        City.Box(Deck+South*3.46+Up(14.69),FVector(2.51,3.14,1.32),Silver,EMat::Metal);
        const double H=Slot%2?17.1:16.38;
        const FVector Ridge=Deck+Up(H);
        const FVector A=Ridge-East*6.51-South*12.7,B1=Ridge+East*6.51-South*12.7;
        const FVector C=Deck+Up(14.25)+East*6.51+South*8.,D=Deck+Up(14.25)-East*6.51+South*8.;
        City.Quad(A,B1,C,D,Slot%2?White:Silver,EMat::Metal);
        City.Pole(A,B1,.19,.19,Hue,5,EMat::Lamp);
        for(double S:{-1.,1.})
        {
            const FVector Tip=Ridge+East*(S*6.31)-South*12.34;
            City.Pole(Tip,Deck+East*(S*6.31)+Up(12.03)-South*8.23,.163,.163,Navy);
        }
    }
    City.Solid(T::Box(15)+East*6.31+South*20.+Up(3.18),FVector(.48,23.58,7.61),Navy);
    // The limiter bridges are clear of the stall merge on both ends.
    for(double Arc:{T::LimitOn,T::LimitOff})
    {
        const FVector M=T::PitAt(Arc),Header=M+Up(8.8);
        const bool Inbound=Arc<T::PitLength*.5;
        const FColor Signal=Inbound?Halo:Mint;
        for(double Side:{-1.,1.})
        {
            const FVector Post=M+South*(Side*14.81);
            City.Solid(Post+Up(4.4),FVector(.94,.82,9.63),Slate,EMat::Metal,East,false);
            City.Box(Post+Up(4.03),FVector(1.05,.91,4.79),Signal);
        }
        City.Solid(Header,FVector(1.43,30.16,2.54),Navy,EMat::Metal,East,false);
        City.Board(Header-East*.92,-East,26.71,2.59,Inbound?TEXT("PIT SPEED  /  80"):TEXT("PIT EXIT  /  GO"),Ink,Signal);
        City.Board(Header+East*.92,East,26.71,2.59,TEXT("PIT LANE"),Ink,White);
        City.Box(Header-Up(1.37),FVector(1.49,30.11,.24),Signal,EMat::Lamp,East,true);
        if(City.Owner) Land.StreetLight(Header-Up(1.64),White,843.f,24.f);
    }
    City.Board(FVector(4108.,-3987.,26.81),-East,6.51,2.29,TEXT("PIT"),Ink,Lemon);
    City.Pole(FVector(4108.,-3987.,22.),FVector(4108.,-3987.,26.),.154,.154,Slate);
}
}
