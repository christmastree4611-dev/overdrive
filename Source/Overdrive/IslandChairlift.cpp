#include "IslandWhitepine.h"

namespace OD
{
namespace
{
constexpr double ChairRadius=5.8;
constexpr double Chainage[]={0.,.057,.26,.808,.892,.956,1.};
constexpr double ChairHeights[]={130.,143.,226.,535.,573.,573.,564.};
constexpr double ChairSag[]={1.09,3.7,19.,1.1,.77,.59};
const FVector ChairAxis=FVector(-410.,-630.,0.).GetSafeNormal2D();
const FVector AcrossAxis=Aurora::Right(ChairAxis);

double SeatPhase(float Time,int32 Seat)
{
    const double Shift=double(FChairlift::Period)*Seat/FChairlift::Count;
    const double Phase=FMath::Fmod(double(Time)+Shift,double(FChairlift::Period));
    return Phase<0.?Phase+FChairlift::Period:Phase;
}

FVector OnRope(double T)
{
    FVector P=FMath::Lerp(FChairlift::Stop(0),FChairlift::Stop(1),T);
    for(int32 J=0;J<6;++J)
    {
        if(T>Chainage[J+1]) continue;
        const double U=(T-Chainage[J])/(Chainage[J+1]-Chainage[J]);
        P.Z=FMath::Lerp(ChairHeights[J],ChairHeights[J+1],U)-4.*ChairSag[J]*U*(1.-U);
        break;
    }
    return P;
}

void ChairPose(float Time,int32 Seat,FVector& P,FVector& Facing)
{
    constexpr double Half=.5*FChairlift::Period,Slow=FChairlift::Dwell,Run=FChairlift::Ride;
    const double T=SeatPhase(Time,Seat);
    const int32 Terminal=T>=Half?1:0;
    const double S=T-Half*Terminal,Sign=Terminal?-1.:1.;
    if(S<Slow)
    {
        // Slow semicircle around the bullwheel. The tangents agree at both
        // release points, so the chair never flips when changing direction.
        const double Angle=S*PI/Slow;
        const double U=FMath::Cos(Angle),V=FMath::Sin(Angle);
        P=FChairlift::Stop(Terminal)+(AcrossAxis*U-ChairAxis*V)*(ChairRadius*Sign);
        Facing=(-ChairAxis*U-AcrossAxis*V)*Sign;
        return;
    }
    // Match the line speed to the loading rail while the grip detaches.
    constexpr double Blend=8.,Ratio=.24;
    const double Elapsed=S-Slow;
    const double Travel=Elapsed<Blend?.5*Elapsed*Elapsed/Blend:
        Elapsed>Run-Blend?Run-Blend-.5*(Run-Elapsed)*(Run-Elapsed)/Blend:Elapsed-.5*Blend;
    const double U=(Travel*(1.-Ratio)+Elapsed*Ratio)/(Run-Blend*(1.-Ratio));
    P=OnRope(Terminal?1.-U:U)-AcrossAxis*(ChairRadius*Sign);
    Facing=ChairAxis*Sign;
}
}

FVector FChairlift::Stop(int32 Station)
{
    return Station?FVector(-4450.,-3920.,564.):FVector(-4040.,-3290.,130.);
}

FVector FChairlift::Entrance(int32 Station)
{
    return Stop(Station)+FVector(44.,0.,-9.);
}

FVector FChairlift::Position(float Time,int32 Seat)
{
    FVector P,F;
    ChairPose(Time,Seat,P,F);
    return P;
}

FVector FChairlift::Forward(float Time,int32 Seat)
{
    FVector P,F;
    ChairPose(Time,Seat,P,F);
    return F;
}

int32 FChairlift::AtStop(float Time,int32 Seat)
{
    const double T=SeatPhase(Time,Seat),Half=Period*.5;
    if(T<Dwell) return 0;
    if(T>=Half&&T<Half+Dwell) return 1;
    return INDEX_NONE;
}

FTransform FChairlift::View(float Time,int32 Seat)
{
    FVector P,F;
    ChairPose(Time,Seat,P,F);
    const double T=SeatPhase(Time,Seat),Half=Period*.5,S=T>=Half?T-Half:T;
    const double Weight=Aurora::Ramp(6.,17.,S)*Aurora::Ramp(Half,Half-10.,S);
    const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(F.Y,F.X));
    const double Pitch=-9.+(T<Half?7.:-19.)*Weight;
    return FTransform(FRotator(Pitch,Yaw+19.*Weight,0.),P+F*.29+Aurora::Right(F)*.51+Aurora::Up(1.44));
}
}

namespace OD::Aurora::Whitepine
{
namespace
{
struct FChairWorks
{
    FCity& City;
    FIslandData& World;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Red=RGB(0xEA4736),Blue=RGB(0x2174AD),Ice=RGB(0x7FE9FF),Honey=RGB(0xFFBE49);
    const FColor White=RGB(0xEFEFE4),Steel=RGB(0x758EA1),Ink=RGB(0x1A2A3E),Pine=RGB(0x8C5131);
    const FColor Rock=RGB(0x566474),Snow=RGB(0xDBEAF4);
    explicit FChairWorks(FCity& In):City(In),World(In.D){}

    void LiftLine()
    {
        // Equal sag and anchor elevations for mechanical wire and passengers.
        for(int32 I=1;I<=6;++I)
        {
            const double From=Chainage[I-1],To=Chainage[I];
            const int32 N=FMath::Max(6,FMath::CeilToInt((To-From)*84.));
            for(double Sign:{-1.,1.})
            {
                const FVector Offset=AcrossAxis*(Sign*ChairRadius)+Up(4.79);
                FVector P=OnRope(From)+Offset;
                for(int32 J=1;J<=N;++J)
                {
                    const FVector Q=OnRope(FMath::Lerp(From,To,J/double(N)))+Offset;
                    City.Pole(P,Q,.078,.078,Ink,5,EMat::Metal);
                    City.Pole(P+Up(.48),Q+Up(.48),.048,.048,Steel,4);
                    if(J%9==6)
                    {
                        const FVector Marker=(P+Q)*.5+Up(.47);
                        City.Pole(Marker-Up(.27),Marker+Up(.13),.26,.37,Red,7,EMat::Lamp);
                        City.Pole(Marker+Up(.13),Marker+Up(.49),.37,.061,Red,7);
                    }
                    P=Q;
                }
            }
            if(I==6) continue;
            const FVector Top=OnRope(To)+Up(5.36);
            const FVector Root(Top.X,Top.Y,World.Bed(Top.X,Top.Y)-1.57);
            const double Height=Top.Z-Root.Z;
            City.Solid(Root+Up(1.73),FVector(9.,9.,3.45),Rock);
            City.Box(Root+Up(3.51),FVector(9.27,9.27,.18),Snow);
            const int32 Tiers=FMath::Max(2,FMath::CeilToInt(Height/12.));
            for(int32 K=0;K<Tiers;++K)
            {
                const double U=K/double(Tiers),V=(K+1.)/Tiers;
                const FVector Foot=FMath::Lerp(Root,Top,U),Peak=FMath::Lerp(Root,Top,V);
                const double R=1.13+2.46*(1.-U),S=1.13+2.46*(1.-V);
                for(int32 J=0;J<4;++J)
                {
                    const FVector A=Az(J*PI*.5+.25*PI),B=Az((J+1)*PI*.5+.25*PI);
                    const FColor Paint=K%4==0?Red:Steel;
                    City.Pole(Foot+A*R,Peak+A*S,.23,.209,Paint,6);
                    City.Pole(Foot+A*R,Peak+B*S,.14,.12,Paint,5);
                    City.Pole(Foot+A*R,Foot+B*R,.17,.17,Ink,5);
                }
            }
            World.Wall((Top+Root)*.5,FVector(3.36,3.36,Height),East,false);
            City.Solid(Top,FVector(15.04,4.83,.69),Ink,EMat::Metal,AcrossAxis,false);
            City.Box(Top+Up(.41),FVector(15.12,4.96,.26),Snow,EMat::Matte,AcrossAxis);
            for(double Sign:{-1.,1.})
            {
                const FVector End=Top+AcrossAxis*(Sign*ChairRadius);
                City.Pole(Top-Up(8.48),End-AcrossAxis*(2.67*Sign),.19,.17,Red,6);
                City.Box(End+AcrossAxis*(Sign*1.49)+Up(.84),FVector(.74,.67,.69),Red,EMat::Lamp);
                for(int32 J=-2;J<=2;++J)
                {
                    const FVector Wheel=End+ChairAxis*(J*.91)-Up(.39);
                    City.Pole(Wheel-AcrossAxis*.23,Wheel+AcrossAxis*.23,.43,.43,Steel,7,EMat::Metal);
                    City.Pole(Wheel+AcrossAxis*.24,Wheel+AcrossAxis*.26,.41,.15,Ink,7);
                }
            }
        }
    }

    void Chair(int32 I)
    {
        if(!City.Owner) return;
        const FColor Paint=I%3==0?Red:I%3==1?Blue:Honey;
        City.Detail=18;
        City.PropKey=I;
        const FVector C=Up(.51)-East*.17;
        City.Box(C,FVector(.81,3.51,.17),Ink,EMat::Matte,East,true);
        City.Box(C-East*.37+Up(.39),FVector(.18,3.48,.83),Paint,EMat::Matte,East,true);
        City.Box(C-East*.44+Up(.84),FVector(.17,3.56,.18),Ink);
        City.Box(C+Up(1.65),FVector(1.34,3.78,.13),Paint,EMat::Matte,East,true);
        City.Box(C+Up(1.734),FVector(1.36,3.81,.054),White);
        for(int32 K=-1;K<=1;++K)
        {
            const FVector Pad=C+South*(K*1.13);
            City.Box(Pad+Up(.126),FVector(.73,1.06,.105),Rock);
            City.Box(Pad-East*.22+Up(.5),FVector(.13,1.06,.58),Ink);
        }
        for(double S:{-1.,1.})
        {
            const FVector Arm=C+South*(S*1.74);
            City.Pole(Arm,Arm+Up(1.76),.062,.057,Steel,6,EMat::Metal);
            City.Pole(Arm+Up(1.74),Up(3.31),.082,.072,Paint,6);
            City.Pole(Arm+Up(.65),Arm+East*.82+Up(.39),.038,.039,Ink,6);
            City.Pole(Arm+East*.82+Up(.39),Arm+East*.69-Up(.258),.036,.034,Steel,5);
        }
        City.Pole(Up(3.26),Up(4.79),.107,.094,Steel,6,EMat::Metal);
        City.Box(Up(4.74),FVector(.95,.38,.29),Ink,EMat::Metal,East,true);
        City.Box(East*.52+Up(.252),FVector(.28,3.52,.072),Ink,EMat::Metal,East,true);
        City.Pole(FVector(.65,-1.74,.90),FVector(.65,1.74,.9),.051,.051,White,6);
        City.Box(FVector(-.64,0.,.91),FVector(.061,2.91,.137),White);
        City.Detail=0;
    }

    void Terminal(int32 I)
    {
        const FVector P=FChairlift::Stop(I),Base=P-Up(9.);
        const FColor Team=I?Red:Blue;
        City.Solid(Base+Up(4.5),FVector(28.,24.,9.),Rock);
        City.Box(Base+Up(7.51),FVector(28.24,24.24,1.23),Team);
        City.Box(P-Up(.36),FVector(28.28,24.28,.62),White);
        for(double S:{-1.,1.})
        {
            const FVector End=P+East*(S*13.3);
            for(double K:{-1.,1.})
            {
                // The departing track passes over this corner while its
                // carrier is still climbing through the eave elevation.
                if(S==K&&S==(I?1.:-1.)) continue;
                const FVector Post=End+South*(K*11.39);
                City.Solid(Post+Up(3.14),FVector(.61,.74,6.28),Ink);
                City.Box(Post+Up(1.66),FVector(.72,.86,.89),Honey);
                City.Box(Post+Up(6.27),FVector(.78,.84,.72),Ice,EMat::Lamp);
                City.Box(Post-South*(K*3.49)+Up(2.44),FVector(.33,5.86,4.88),Pine);
            }
            City.Board(End+East*(S*.9)-Up(2.46),East*S,19.8,2.89,
                       I?TEXT("SUMMIT   /   555 M"):TEXT("WHITEPINE   LIFT"),Ink,White);
            City.Box(P+South*(S*11.54)+Up(.62),FVector(22.,.16,1.26),Steel);
            City.Box(P+South*(S*11.54)+Up(1.31),FVector(22.,.21,.13),Honey);
            World.Wall(P+South*(S*11.54)+Up(.62),FVector(22.,.16,1.26),East,false);
        }
        // The overhead sheave turns the seats back towards the other stop.
        const FVector Wheel=P+Up(4.79),Rear=ChairAxis*(I?1.:-1.);
        City.Pole(Wheel+Up(1.42),Wheel+Rear*8.18+Up(1.42),.31,.31,Ink,7);
        City.Pole(Wheel+Up(.17),Wheel+Up(1.44),.24,.24,Steel,7);
        City.Pole(Wheel-Up(.36),Wheel+Up(.32),1.32,1.32,Team,12);
        City.Pole(Wheel+Up(.32),Wheel+Up(.34),1.32,.01,Honey,12);
        for(int32 J=0;J<48;++J)
        {
            const FVector A=Az(J*PI/24.),B=Az((J+1)*PI/24.);
            const FVector U=Wheel+A*ChairRadius,V=Wheel+B*ChairRadius;
            City.Pole(U,V,.15,.15,Team,5);
            City.Pole(U+Up(.34),V+Up(.34),.073,.073,White,5);
            if(J%4==0) City.Pole(Wheel,U,.126,.126,Ink,6);
        }
        City.Ring(P+Up(.016),4.01,.17,Honey,48);
        City.Ring(P+Up(.023),7.85,.31,Team,48);
        const FVector Arch=P+Rear*8.52;
        City.Box(Arch+Up(6.16),FVector(6.58,15.76,.39),Ink,EMat::Metal,Rear,true);
        City.Box(Arch+Up(6.47),FVector(6.76,15.92,.34),Snow,EMat::Matte,Rear);
        City.Board(Arch+Rear*3.29+Up(5.77),Rear,15.3,2.34,I?TEXT("VALLEY"):TEXT("SUMMIT"),Team,White);
        for(double S:{-1.,1.})
        {
            const FVector Support=Arch+Right(Rear)*(S*7.32);
            City.Pole(Support,Support+Up(6.18),.22,.22,Pine,7);
        }
        const FVector Foot=FChairlift::Entrance(I);
        for(int32 K=0;K<50;++K)
        {
            const double H=(K+1)*.18;
            const FVector T=Foot-East*((K+.5)*.6);
            City.Solid(T+Up(H*.5),FVector(.6,7.15,H),Rock);
            City.Box(T+Up(H+.009)+East*.18,FVector(.068,7.07,.019),K%5?White:Honey);
        }
        for(double S:{-1.,1.})
        {
            const FVector A=Foot+South*(S*3.53),B=P+East*14.+South*(S*3.53);
            City.Pole(A+Up(1.13),B+Up(1.13),.086,.085,Steel,6,EMat::Metal);
            City.Pole(A+Up(.74),B+Up(.74),.046,.046,Team,5);
            for(int32 K=0;K<=10;++K)
            {
                const FVector Post=FMath::Lerp(A,B,K*.1);
                City.Pole(Post,Post+Up(1.18),.081,.079,Ink,6);
                if(K%2==0) City.Box(Post+Up(1.24),FVector(.22,.22,.18),Honey,EMat::Lamp);
            }
            for(int32 K=0;K<50;++K)
            {
                const FVector Piece=FMath::Lerp(A,B,(K+.5)/50.);
                World.Wall(Piece+Up(.56),FVector(.62,.17,1.11),East,false);
            }
        }
        if(City.Owner) World.StreetLight(P+Up(4.15),Honey,209.f,12.f);
    }

    void Aprons()
    {
        const FVector High(-4420.,-3984.,TopZ),Low(-4032.,-3306.,ValleyZ);
        City.Slab(High-Up(.76),FVector(222.,175.,1.52),Rock,EMat::Road);
        City.Slab(Low-Up(.77),FVector(109.,112.,1.54),Rock,EMat::Road);
        for(double S:{-1.,1.})
        {
            const FVector Wall=High+South*(86.76*S);
            City.Solid(Wall+Up(.76),FVector(221.84,.64,1.52),Steel,EMat::Metal,East,false);
            City.Box(Wall+Up(1.57),FVector(222.,.73,.21),Snow);
            for(int32 K=-10;K<=10;++K)
            {
                const FVector Beacon=Wall+East*(K*10.);
                City.Box(Beacon+Up(.72),FVector(4.9,.84,1.42),K%2?Blue:White);
                City.Box(Beacon+Up(1.87),FVector(.58,.56,.59),Honey,EMat::Lamp);
            }
        }
        City.Solid(High+East*110.+Up(.78),FVector(.76,172.3,1.56),Ink,EMat::Metal,East,false);
        City.Solid(High-East*110.-South*23.+Up(.78),FVector(.76,126.,1.56),Steel,EMat::Metal,East,false);
        City.Paint(High+East*34.+Up(.047),East,TEXT("555 M"),8.27,White);
        City.Ring(High-South*41.-East*57.+Up(.041),17.,.88,Honey,48);
        City.Paint(High-South*41.-East*57.+Up(.054),-South,TEXT("H"),10.72,White);
        City.Paint(FVector(-3995.,-3341.,ValleyZ+.04),South,TEXT("LIFT"),4.7,White);
        for(int32 I=0;I<2;++I)
        {
            const FVector Foot=FChairlift::Entrance(I);
            const FVector Start=Foot+FVector(I?17.:-64.,-8.,.03);
            for(int32 J=0;J<=7;++J)
            {
                const FVector Anchor=Start+East*(4.44*J);
                City.Stripe(Anchor,Anchor+South*9.3,.128,J%7?White:Honey);
                if(J<7) City.Stripe(Anchor+South*9.3,Anchor+South*9.3+East*4.44,.128,White);
            }
            City.Paint(Foot+East*5.+Up(.04),-East,TEXT("LIFT"),1.83,Honey);
        }
    }
};
}

void Lift(FCity& City)
{
    FChairWorks Set(City);
    Set.Aprons();
    Set.Terminal(0);
    Set.Terminal(1);
    Set.LiftLine();
    for(int32 I=0;I<FChairlift::Count;++I) Set.Chair(I);
}
}
