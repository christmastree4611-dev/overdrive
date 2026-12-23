#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::SortingYard()
{
    const FVector P=FQuarry::Center(),Gate=FQuarry::Goal(),East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Deck=RGB(0x786B5B),Ink=RGB(0x253340),Gold=RGB(0xFFBB2F),Orange=RGB(0xEE5D2D);
    const FColor White=RGB(0xF9E9D6),Sand=RGB(0xB3987B),Teal=RGB(0x21D6B9),Steel=RGB(0x4C5761);
    Slab(P-Up(.29),FVector(155.,119.,.58),Deck,EMat::Road);
    for(double S:{-1.,1.})
    {
        const FVector Fence=P+South*(S*57.);
        Solid(Fence+Up(.67),FVector(148.,.78,1.65),Steel,EMat::Metal,East,false);
        for(int32 J=-6;J<=6;++J)
        {
            const FVector Post=Fence+East*(J*11.);
            Box(Post+Up(.73),FVector(9.4,.83,.61),J%2?Orange:White);
            if(J%3==0)
            {
                Pole(Post,Post+Up(9.8),.17,.11,Ink,6);
                Box(Post+Up(9.78),FVector(2.9,.91,.28),White,EMat::Lamp,East,true);
                if(Owner) D.StreetLight(Post+Up(9.55),White,361.f,21.f);
            }
        }
        const FVector Edge=P+South*(S*40.)+Up(.03);
        Stripe(Edge-East*60.,Edge+East*49.84,.47,Orange);
        Stripe(Edge+East*49.84,P+FVector(61.,22.*S,.03),.47,Orange);
        for(int32 J=-6;J<=4;++J)
        {
            const FVector A=Edge+East*(10.*J);
            Stripe(A-South*(.66*S),A+East*5.-South*(.66*S),.29,Gold);
        }
    }
    Stripe(P+FVector(-60.,-40.,.03),P+FVector(-60.,40.,.03),.44,Orange);
    const FVector Dock=FQuarry::Start()+Up(.044);
    for(double S:{-1.,1.}) Stripe(Dock+South*(36.*S),Dock+South*(8.*S),.22,White);
    Ring(Dock,7.16,.34,Teal,56,EMat::Lamp);
    Ring(Dock,6.88,.11,White,56);
    Paint(Dock+Up(.018),East,TEXT("PARK"),2.76,Teal);
    Paint(Dock-East*11.,East,TEXT("START"),3.06,White);
    Stripe(Gate-South*22.+Up(.039),Gate+South*22.+Up(.039),14.,Gold);
    // The intake is recessed below a flush, vehicle-safe grating.
    for(int32 I=-5;I<=5;++I)
    {
        const FVector Q=Gate+East*I+Up(.056);
        Stripe(Q-South*21.4,Q+South*21.4,.57,Ink);
    }
    for(int32 I=-4;I<=4;++I)
    {
        const FVector Q=Gate+South*(4.7*I)+Up(.075);
        Stripe(Q-East*6.5,Q+East*6.5,.24,Gold);
    }
    for(double S:{-1.,1.})
    {
        const FVector Q=Gate+South*(S*22.)+Up(.083);
        Stripe(Q-East*7.,Q+East*7.,.42,Gold,EMat::Lamp);
        Stripe(Gate+FVector(S*7.,-22.,.083),Gate+FVector(S*7.,22.,.083),.34,Gold,EMat::Lamp);
        const FVector Post=P+East*73.+South*(S*23.);
        Solid(Post+Up(5.15),FVector(2.8,3.1,10.3),Steel,EMat::Metal,East,false);
        Box(Post+Up(4.41),FVector(2.96,3.34,2.01),Orange);
        Box(Post+Up(10.24),FVector(3.,3.35,.38),Teal,EMat::Lamp);
    }
    const FVector End=P+East*73.;
    Solid(End+Up(2.81),FVector(2.,112.,5.62),Steel);
    // Raise the intake colour to eye level, visible from behind a bucket.
    Box(End-East*1.08+Up(2.79),FVector(.18,43.11,5.46),Ink);
    for(double S:{-1.,1.})
    {
        const FVector Edge=End-East*1.21+South*(S*21.65);
        Box(Edge+Up(2.79),FVector(.21,.88,5.43),Gold,EMat::Lamp);
        const FVector Shutter=End-East*1.13+South*(S*39.1);
        Box(Shutter+Up(2.79),FVector(.33,24.46,5.61),Ink);
        for(int32 I=0;I<7;++I)
            Box(Shutter-East*.21+Up(.54+.71*I),FVector(.26,22.5,.51),Steel);
        for(double X:{-13.,13.})
        {
            const FVector Upright=Shutter+South*X;
            Box(Upright+Up(3.),FVector(.48,.84,6.05),White);
            Box(Upright+Up(4.79),FVector(.54,.94,1.58),Orange);
        }
        Box(Shutter+Up(5.72),FVector(.59,7.1,.39),White,EMat::Lamp);
    }
    Box(End-East*1.25+Up(.21),FVector(.23,43.33,.42),Gold,EMat::Lamp);
    for(int32 I=-3;I<=3;++I)
    {
        const FVector Tip=End-East*1.29+South*(I*5.9)+Up(.92);
        for(double S:{-1.,1.})
        {
            const FVector A=Tip+South*(2.55*S)+Up(2.08);
            Quad(Tip,A,A+Up(1.31),Tip+Up(1.31),Gold,EMat::Lamp);
        }
    }
    Solid(End+Up(8.5),FVector(2.1,48.,4.25),Ink);
    Board(End-East*1.19+Up(8.47),-East,41.,3.76,TEXT("ORE   INTAKE"),Ink,Gold);
    for(int32 J=-3;J<=3;++J)
    {
        const FVector Row=P+South*(8.*J)+Up(.031);
        for(double X:{-37.,24.,37.})
            for(double S:{-1.,1.})
                Stripe(Row+East*X+South*(1.46*S),Row+East*(X+1.85),.41,Shade(Sand,1.19));
    }

    if(!Owner) return;
    const int32 Layer=Detail,Last=PropKey;
    // Expansion joints, cut drains and track wear give a scale reference
    // when the loader camera tilts down over the bucket. These use the
    // short draw distance and carry no separate physical collision.
    Detail=2;
    const FColor Joint=Shade(Deck,.71),Scar=Shade(Deck,.86);
    for(int32 I=-9;I<=9;++I)
    {
        const FVector Q=P+East*(8.*I)+Up(.017);
        Stripe(Q-South*56.9,Q+South*56.9,.057,Joint,EMat::Road);
    }
    for(int32 I=-7;I<=7;++I)
    {
        const FVector Q=P+South*(8.*I)+Up(.016);
        Stripe(Q-East*76.,Q+East*72.,.057,Joint,EMat::Road);
    }
    for(double S:{-1.,1.})
    {
        const FVector Trench=P+South*(S*45.8)+Up(.048);
        for(int32 I=-6;I<=5;++I)
        {
            const FVector Q=Trench+East*(10.*I);
            Stripe(Q-East*4.,Q+East*4.,1.16,Steel,EMat::Metal);
            for(int32 Bar=-7;Bar<=7;++Bar)
            {
                const FVector Slot=Q+East*(Bar*.516)+Up(.014);
                Stripe(Slot-South*.44,Slot+South*.44,.29,Ink);
            }
            Stripe(Q-East*5.+South*(2.1*S),Q+East*4.+South*(2.1*S),.19,White);
        }
        Paint(P+FVector(-29.,S*36.,.055),East,TEXT("01"),2.7,White);
        Paint(P+FVector(-2.,S*36.,.055),East,TEXT("02"),2.7,White);
        Paint(P+FVector(31.,S*36.,.055),East,TEXT("ORE"),2.7,Gold);
    }
    for(double Row:{-21.,6.})
        for(double S:{-1.,1.})
        {
            const FVector Q=P+East*(Row+S*6.)+Up(.041);
            for(int32 I=-4;I<=4;++I)
                Stripe(Q+South*(6.4*I-.81),Q+South*(6.4*I+.81),.17,Sand);
            for(double Direction:{-1.,1.})
            {
                const FVector Corner=Q+South*(30.*Direction);
                Stripe(Corner,Corner-East*(2.2*S),.33,White);
                Stripe(Corner,Corner-South*(2.2*Direction),.33,White);
            }
        }
    FRandomStream Wear(3458);
    for(int32 I=0;I<13;++I)
    {
        const FVector A=P+FVector(Wear.FRandRange(-42.f,25.f),Wear.FRandRange(-34.f,34.f),.009+.0003*I);
        const FVector Axis=Az(Wear.FRandRange(-.41f,.41f)),Side=Right(Axis);
        const double Bend=Wear.FRandRange(-6.f,6.f);
        for(int32 K=0;K<15;++K)
        {
            if(Wear.FRand()<.23f) continue;
            const double T=K/15.;
            const FVector Q=A+Axis*(K*.75)+Side*(Bend*T*T);
            const FVector Across=Right((Axis+Side*(2.*Bend*T/11.25)).GetSafeNormal());
            for(double S:{-1.,1.})
            {
                const FVector Mark=Q+Across*(S*1.03);
                Stripe(Mark-Across*.26,Mark+Across*.26,.35,Scar,EMat::Road);
            }
        }
    }
    Detail=19;
    for(int32 K=0;K<FQuarry::Count;++K)
    {
        PropKey=K;
        FRandomStream Seed(404+K*147);
        const FColor Ore=K%3==0?RGB(0xB14D2D):K%3==1?RGB(0x7E4F39):RGB(0x7A4A4A);
        const auto VertexAt=[&](int32 I,int32 J)
        {
            if(J==0||J==5) return Up(J?.995:-.995);
            const double B=J*PI/5.-.5*PI;
            const double A=I*PI*.25+J*.38;
            const double Scale=.955+.098*FMath::Cos(3.*A+J*1.7+K*.67)+.044*FMath::Sin(K*2.68+A);
            return (Az(A)*FMath::Cos(B)+Up(FMath::Sin(B)))*Scale;
        };
        for(int32 I=0;I<8;++I)
            for(int32 J=0;J<5;++J)
            {
                const FVector A=VertexAt(I,J),B=VertexAt(I+1,J),C=VertexAt(I+1,J+1),H=VertexAt(I,J+1);
                const FColor Color=Seed.FRand()<.24?RGB(0xE69048):Shade(Ore,Seed.FRandRange(.64f,1.22f));
                if(J>0) Tri(A,B,C,Color);
                if(J<4) Tri(A,C,H,Shade(Color,.82));
                if((I*3+K+J*2)%7==1&&J>0)
                    Tri(FMath::Lerp(A,C,.25)*1.014,FMath::Lerp(B,C,.25)*1.014,
                        FMath::Lerp(B,C,.48)*1.014,Gold,EMat::Lamp);
            }
    }
    Detail=Layer;
    PropKey=Last;
}
}
