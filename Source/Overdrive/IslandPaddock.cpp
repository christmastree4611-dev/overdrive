#include "IslandPrivate.h"

namespace OD::Aurora
{
static void Grandstand(FCity& City,double X,FColor Team,int32 Block)
{
    const FVector East=FVector::ForwardVector,South=FVector::RightVector,Front(X,45.,4.04);
    const FColor Ink=RGB(0x263747),Steel=RGB(0x607788),White=RGB(0xEBEFE9);
    const FColor Jerseys[]={White,Team,RGB(0xE7BE34),RGB(0x197999),Ink,RGB(0xD83A2F)};
    const FColor Skin[]={RGB(0x955337),RGB(0xD59570),RGB(0x874C36),RGB(0xE2B48C)};
    FRandomStream Crowd(2579+Block);
    City.Solid(Front+South*10.+Up(.85),FVector(123.,22.,1.7),Steel);
    City.Solid(Front+South*22.+Up(7.6),FVector(123.,1.1,15.2),Ink);
    for(int32 Row=0;Row<9;++Row)
    {
        const FVector Edge=Front+South*(2.24*Row)+Up(1.7+1.14*Row);
        City.Solid(Edge+South*.91+Up(.54),FVector(123.,2.28,1.13),Ink);
        City.Box(Edge+South*1.48+Up(1.38),FVector(122.,.59,.53),Row%3?Team:White);
        City.Box(Edge+South*1.78+Up(1.71),FVector(122.,.11,.63),Row%3?Team:White);
        City.Detail=2;
        for(int32 Seat=0;Seat<30;++Seat)
        {
            const FVector Base=Edge+East*(Seat*4.1-59.+Crowd.FRandRange(-.72f,.8f))+South*1.37+Up(1.57);
            if((Seat%6)==2 || Crowd.FRand()<.49f) continue;
            const FColor Hue=Jerseys[Crowd.RandRange(0,5)],Tone=Skin[Crowd.RandRange(0,3)];
            const FVector Top=Base+Up(Crowd.FRandRange(.56f,.77f));
            City.Pole(Base,Top,.21,.29,Hue,5);
            City.Pole(Top,Top+Up(.28),.14,.17,Tone,5);
            City.Pole(Top+Up(.25),Top+Up(.39),.195,.04,Seat%3?Ink:Team,5);
            for(double S:{-1.,1.})
            {
                const FVector Arm=Top+East*(S*.24)-Up(.06);
                const FVector Wrist=Arm-South*.24+East*(S*.16)+Up(Crowd.FRand()<.19f?.39:-.32);
                City.Pole(Arm,Wrist,.10,.071,Hue,4);
                City.Pole(Wrist,Wrist+Up(.14),.074,.03,Tone,4);
            }
        }
        City.Detail=0;
    }
    const FVector Fascia=Front+South*8.4+Up(18.3);
    City.Box(Fascia,FVector(127.,31.,.84),White,EMat::Matte,East,true);
    City.D.Wall(Fascia,FVector(127.,31.,.84));
    City.Box(Fascia-South*15.47,FVector(127.,.72,1.88),Team);
    City.Box(Fascia-South*15.88-Up(.59),FVector(126.,.17,.14),White,EMat::Lamp);
    for(int32 K=-3;K<=3;++K)
    {
        const FVector Base=Front+East*(K*20.);
        const FVector Root=Base+South*20.+Up(11.8);
        City.Pole(Root,Root+Up(6.2),.4,.31,Ink,6);
        City.Pole(Root,Root-South*22.+Up(6.2),.31,.27,Steel,6);
        City.Box(Base+South*2.+Up(17.82),FVector(16.,.48,.26),White,EMat::Lamp,East,true);
        City.Board(Base+Up(1.63)-South*1.32,-South,19.64,2.88,K%2?TEXT("APEX"):TEXT("VECTOR"),K%2?Team:Ink,White);
    }
    for(double S:{-1.,1.})
        City.Text(Front+East*(S*61.63)+South*12.+Up(.94),East*S,TEXT("VECTOR"),1.24,White);
}

void FCity::Paddock()
{
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Ink=RGB(0x273449),Steel=RGB(0x596773),White=RGB(0xE7EBE8),Red=RGB(0xF4492E);
    const FColor Teal=RGB(0x1B958E),Gold=RGB(0xFFAE2A),Blue=RGB(0x17589B),Panel=RGB(0xCBD4D4);
    constexpr double Base=4.065;
    const FColor Livery[]={Red,Teal,Blue,Gold};
    // Continuous front apron with ten drive-in garages and an observation deck.
    Slab(FVector(1224.,59.,3.99),FVector(311.,74.,.15),RGB(0x7F8588),EMat::Road);
    for(int32 I=0;I<10;++I)
    {
        const FVector P(1106.+26.*I,70.,Base);
        const FColor Hue=Livery[I%4];
        Solid(P+South*12.+Up(4.5),FVector(26.,.69,9.),Ink);
        Solid(P+East*12.7+Up(4.5),FVector(.63,24.4,9.),Steel);
        if(I==0) Solid(P-East*12.7+Up(4.5),FVector(.63,24.4,9.),Steel);
        Box(P-South*11.57+Up(7.83),FVector(26.,1.21,2.33),Hue);
        Box(P-South*12.15+Up(6.8),FVector(25.9,.22,.18),White,EMat::Lamp);
        const FString Name=FString::Printf(TEXT("PIT   %02d"),I+1);
        Text(P-South*12.23+Up(7.84),-South,*Name,1.62,White);
        Box(P-South*2.+Up(9.3),FVector(26.,29.,.68),White,EMat::Matte,East,true);
        D.Wall(P-South*2.+Up(9.3),FVector(26.,29.,.68),East,true);
        for(double S:{-1.,1.})
        {
            Box(P+East*(S*10.82)+Up(8.79),FVector(.64,20.,.4),White,EMat::Lamp,East,true);
            Stripe(P+East*(S*6.)-South*30.+Up(.021),P+East*(S*6.)+South*8.+Up(.021),.21,White);
            Box(P+East*(S*12.)-South*12.+Up(3.6),FVector(.83,1.21,7.2),Hue);
            Loose(P+East*(S*9.6)-South*16.,EProp::Cone);
        }
        Stripe(P-East*6.-South*30.+Up(.025),P+East*6.-South*30.+Up(.025),.41,Hue);
        Paint(P-South*21.+Up(.027),South,*FString::Printf(TEXT("%02d"),I+1),3.6,White);
        const FVector Cabinet=P+East*7.51+South*9.;
        Solid(Cabinet+Up(1.25),FVector(5.,2.66,2.5),Red);
        Box(Cabinet+Up(2.51),FVector(5.32,2.75,.15),White);
        Detail=2;
        for(int32 K=0;K<5;++K)
            Box(Cabinet-South*1.376+Up(.51+K*.39),FVector(4.52,.18,.099),Steel,EMat::Metal);
        for(int32 K=0;K<3;++K)
        {
            const FVector Tire=P-East*(6.7+K*1.6)+South*9.;
            for(int32 J=0;J<4;++J)
            {
                const FVector C=Tire+Up(J*.43);
                Pole(C,C+Up(.355),.708,.708,Ink,9,EMat::Rubber);
                Pole(C+Up(.355),C+Up(.42),.708,.62,Ink,9,EMat::Rubber);
                Ring(C+Up(.421),.38,.24,Ink,9,EMat::Rubber);
            }
        }
        Detail=0;
        Board(P+South*11.45+Up(4.89),-South,14.8,2.49,I%2?TEXT("AURORA"):TEXT("VECTOR"),Ink,White);
    }
    const FVector Suite(1223.,70.,Base+12.7);
    Solid(Suite,FVector(228.,20.,6.13),RGB(0x28516B),EMat::Glass);
    Box(Suite+Up(3.3),FVector(231.,23.,.51),White,EMat::Matte,East,true);
    Box(Suite-South*10.27-Up(2.83),FVector(228.,.76,.64),Ink);
    for(int32 I=-14;I<=14;++I)
        Box(Suite+East*(I*7.86)-South*10.1,FVector(.25,.47,6.16),Panel);
    Board(Suite+Up(6.6)-South*5.,-South,83.,7.18,TEXT("VECTOR / PERFORMANCE"),Ink,Gold);
    for(int32 I=0;I<3;++I)
        Grandstand(*this,1480.+I*176.,Livery[I],I);
    // Catch fence. The openings line up with staging and service roads.
    for(int32 Group=0;Group<5;++Group)
    {
        const FVector Start(1434.+Group*179.,31.6,4.);
        for(int32 I=0;I<=14;++I)
        {
            const FVector P=Start+East*(I*7.6);
            Pole(P,P+Up(3.66),.079,.079,Steel,4);
            if(I==14) continue;
            Solid(P+East*3.8+Up(.56),FVector(7.6,.57,1.12),I%3?Panel:Red,EMat::Matte,East,false);
            for(int32 J=0;J<4;++J)
                Pole(P+Up(1.61+J*.65),P+Up(1.61+J*.65)+East*7.6,.039,.039,Steel,4);
        }
    }

    // Physical shallow kerbs around the handling circuit. Leave the main
    // lane and a generous runoff strip clear of the infield structures.
    const auto& CourseLine=Map.Roads[44];
    const int32 N=CourseLine.Num()-1;
    const auto Side=[&](int32 I)
    {
        const FVector U=Right(CourseLine[I]-CourseLine[(I+N-1)%N]).GetSafeNormal();
        const FVector V=Right(CourseLine[(I+1)%N]-CourseLine[I]).GetSafeNormal();
        return (U+V)/FMath::Max(.1,1.+(U|V));
    };
    for(int32 I=1;I<=N;++I)
    {
        const FVector A=CourseLine[I-1],B=CourseLine[I];
        const FVector U=Side(I-1),V=Side(I);
        for(double S:{-1.,1.})
        {
            const FVector P=A+U*(S*8.92),Q=B+V*(S*8.92);
            const FVector R=A+U*(S*9.72)+Up(.064),T=B+V*(S*9.72)+Up(.064);
            const FVector H=A+U*(S*10.63),K=B+V*(S*10.63);
            Quad(P,Q,T,R,I%2?Red:White);
            Quad(R,T,K,H,I%2?Red:White);
            D.Floor(P,Q,T,R);
            D.Floor(R,T,K,H);
            const FVector E=A+U*(S*13.98)-Up(.058),F=B+V*(S*13.98)-Up(.058);
            Quad(H,K,F,E,RGB(0x1A7467));
            D.Floor(H,K,F,E,ESurface::Gravel);
        }
        if(I%15==0)
            Loose(A+U*13.57,EProp::Guide,U.GetSafeNormal2D(),TEXT(""),Gold);
    }
    // Timing tower and service tents in the two halves of the infield.
    for(int32 Block=0;Block<2;++Block)
    {
        const FVector C(Block?2040.:1370.,-146.,4.03);
        Slab(C-Up(.09),FVector(147.,54.,.18),RGB(0x8A969D));
        Solid(C+Up(6.),FVector(21.,28.,12.),White);
        Solid(C+Up(15.2),FVector(28.,34.,6.4),RGB(0x1F4159),EMat::Glass);
        Box(C+Up(18.62),FVector(30.,36.,.62),Ink,EMat::Matte,East,true);
        Box(C+Up(18.93),FVector(30.5,36.5,.34),Block?Red:Teal,EMat::Lamp);
        for(double S:{-1.,1.})
        {
            const FVector Out=South*S;
            Board(C+Out*14.29+Up(9.),Out,19.6,3.79,Block?TEXT("SECTOR 2"):TEXT("SECTOR 1"),Ink,Gold);
            const FVector Tent=C+East*(43.*S)+Up(6.9);
            const FVector A=Tent-East*22.-South*12.,B=Tent+East*22.-South*12.;
            const FVector E=Tent+East*22.+South*12.,F=Tent-East*22.+South*12.;
            const FVector Peak=Tent+Up(4.);
            Tri(A,B,Peak,Block?Red:Blue);
            Tri(E,F,Peak,Block?Red:Blue);
            Tri(B,E,Peak,White);
            Tri(F,A,Peak,White);
            for(const FVector& Point:{A,B,E,F})
            {
                Pole(Point-Up(7.),Point,.18,.15,Steel);
                D.Wall(Point-Up(3.5),FVector(.31,.31,7.),East,false);
            }
            Loose(Tent-Up(6.9)+East*11.,EProp::Crate);
            Loose(Tent-Up(6.9)-East*11.,EProp::Drum);
        }
    }
}
}
