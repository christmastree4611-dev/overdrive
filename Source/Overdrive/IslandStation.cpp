#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::AirTrial()
{
    // A single runway sprint and two open-sided shelters, joined by a rear
    // service road. Preserve the touchdown marks along the active runway.
    const FColor Yellow=RGB(0xF7BC38),Green=RGB(0x30D0BF),Ink=RGB(0x374355),White=RGB(0xEAEBD9);
    const FVector South=FVector::RightVector,East=FVector::ForwardVector;
    Slab(FVector(4154.,780.,9.47),FVector(108.,534.,.20),RGB(0x909695));
    TArray<FVector> Route=Ribbon({
        Flat(4490.,455.),Flat(4490.,640.),Flat(4490.,920.),Flat(4490.,1085.),
        Flat(4477.,1129.),Flat(4446.,1144.),Flat(4394.,1144.),Flat(4364.,1128.),
        Flat(4357.,1095.),Flat(4357.,991.),Flat(4335.,952.),Flat(4289.,944.),
        Flat(4220.,944.),Flat(4166.,920.),Flat(4144.,867.),Flat(4144.,687.),
        Flat(4166.,638.),Flat(4220.,616.),Flat(4290.,616.),Flat(4334.,605.),
        Flat(4357.,565.),Flat(4357.,451.),Flat(4372.,425.),Flat(4404.,416.),
        Flat(4454.,416.),Flat(4480.,426.)
    },true,7.);
    for(FVector& P:Route) P.Z=9.65;
    Map.Roads.Add(Route);
    Map.RoadWidths.Add(19.f);
    const int32 N=Route.Num()-1;
    const auto Across=[&](int32 I)
    {
        return Right(Route[(I+1)%N]-Route[(I+N-1)%N]).GetSafeNormal();
    };
    double Total=0.;
    for(int32 I=1;I<=N;++I)
    {
        const FVector A=Route[I-1],B=Route[I],U=Across(I-1),V=Across(I);
        const FVector A1=A-U*9.5,B1=B-V*9.5,A2=A+U*9.5,B2=B+V*9.5;
        const bool Strip=FMath::Min(A.X,B.X)>4457.;
        D.Floor(A1,B1,B2,A2);
        if(!Strip)
        {
            Quad(A1,B1,B2,A2,RGB(0x636C6E),EMat::Road);
            RoadMask(A1,1.,1.,1.);
        }
        Total+=FVector::Dist2D(A,B);
        for(double S:{-1.,1.})
        {
            const FVector P=A+U*(9.1*S),Q=B+V*(9.1*S);
            if(!Strip || I%3==0)
                RoadLine(P+Up(.022),Q+Up(.022),Strip?.28:.45,Strip?White:I%2 ? Yellow:Green);
            if(Total>39.&&!Strip)
                Loose(Q+V*(S*1.68)-Up(.07),EProp::Cone);
        }
        if(Total>39.) Total=0.;
    }
    for(double S:{-1.,1.})
    {
        const FVector Marker(4490.+S*39.5,455.,9.55);
        Pole(Marker,Marker+Up(6.45),.21,.16,Ink,7);
        Board(Marker+Up(5.42),-South,8.45,2.15,TEXT("MISTRAL"),Ink,Yellow);
    }
    Paint(FVector(4144.,763.,9.71),-South,TEXT("18"),5.2,White);
    for(int32 I=0;I<2;++I)
    {
        const double S=I==0?-1.:1.;
        const FVector Spot(4266.,780.+164.*S,9.65);
        Paint(Spot,East*(-S),I?TEXT("01"):TEXT("02"),5.3,White);
        for(double K:{-1.,1.})
        {
            const FVector M=Spot+East*(K*38.);
            Box(M+Up(16.8),FVector(.46,36.,.54),Green,EMat::Lamp,East,true);
            for(double W:{-1.,1.})
            {
                const FVector P=M+South*(W*18.);
                Box(P+Up(8.46),FVector(.48,.49,16.9),Green,EMat::Lamp);
            }
        }
    }
}

void FCity::AirStation()
{
    constexpr double Z=9.6;
    const FVector C(4490.,780.,Z),East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Tarmac=RGB(0x515961),Concrete=RGB(0x868A8D),Grey=RGB(0xACB1AC);
    const FColor White=RGB(0xE6E5D6),Amber=RGB(0xF8B72F),Coal=RGB(0x354354);
    const FColor Moss=RGB(0x697659),Green=RGB(0x506954),Dark=RGB(0x485441),Safety=RGB(0xEB5037);

    // Runway 18/36. Leave both final approaches completely unobstructed.
    const FVector NorthEnd=C-South*690.,SouthEnd=C+South*690.;
    Lane({NorthEnd,SouthEnd},72.,1);
    for(double S:{-1.,1.})
    {
        const FVector Edge=C+East*(S*34.);
        Stripe(Edge-South*690.+Up(.025),Edge+South*690.+Up(.025),.51,White);
        const FVector ApronBase=C+East*(S*163.);
        Slab(ApronBase-Up(.118),FVector(250.,926.,.20),Concrete);
        for(double Y:{-364.,0.,364.})
        {
            const FVector Spot=C+South*Y;
            Slab(Spot+East*(S*56.)-Up(.104),FVector(54.,34.,.20),Tarmac,EMat::Road);
            Stripe(Spot+East*(S*35.)+Up(.028),Spot+East*(S*133.)+Up(.028),.34,Amber);
        }
        const FVector Taxi=C+East*(133.*S)+Up(.017);
        Stripe(Taxi-South*445.,Taxi+South*445.,.32,Amber);
        for(int32 I=-19;I<=19;++I)
        {
            const FVector A=Edge+South*(I*35.);
            if(S<0. && FMath::Abs(FMath::Abs(A.Y-780.)-364.)<22.) continue;
            Box(A+East*(S*2.25)+Up(.15),FVector(.48,.48,.26),RGB(0xADDBF4),EMat::Lamp);
            if(I%2==0)
            {
                const FVector P=A+East*(S*8.)+Up(.25);
                Box(P,FVector(.42,1.2,.49),Coal);
                Box(P+Up(.28),FVector(.35,1.1,.17),Amber,EMat::Lamp);
            }
        }
        const FVector Threshold=C+South*(S*680.)+Up(.031);
        for(int32 K=-6;K<=6;++K) if(K!=0)
        {
            const FVector Bar=Threshold+East*(K*5.);
            Stripe(Bar,Bar-South*(S*34.),2.87,White);
        }
        Paint(Threshold-South*(S*65.),-South*S,S<0.?TEXT("18"):TEXT("36"),17.,White);
        for(double T:{-1.,1.})
        {
            const FVector Mark=Threshold+East*(T*14.)-South*(S*167.);
            Stripe(Mark,Mark-South*(S*39.),6.4,White);
        }
    }
    for(int32 I=-11;I<=11;++I)
    {
        const FVector A=C+South*(I*52.)+Up(.029);
        Stripe(A-South*14.,A+South*14.,.79,White);
    }

    const auto Shelter=[&](FVector Origin)
    {
        // Ribbed barrel vaults with open taxi entrances and drivable floors.
        const FVector F=East,R=South;
        const auto Arch=[&](int32 I)
        {
            const double A=PI*I/12.;
            return Origin+R*(39.*FMath::Cos(A))+Up(7.+21.*FMath::Sin(A));
        };
        for(double S:{-1.,1.})
        {
            Solid(Origin+R*(S*38.)+Up(3.5),FVector(79.,2.,7.),Moss);
            Box(Origin+R*(S*37.)+Up(2.),FVector(78.,.27,.72),Amber);
            const FVector Edge=Origin+R*(S*31.);
            Stripe(Edge-F*34.+Up(.022),Edge+F*72.+Up(.022),.39,White);
        }
        for(int32 I=0;I<12;++I)
        {
            const FVector P=Arch(I),Q=Arch(I+1),W=F*40.;
            const FColor Skin=I%3?Moss:Green;
            Quad(P-W,P+W,Q+W,Q-W,Skin,EMat::Metal);
            D.Floor(P-W,P+W,Q+W,Q-W);
            const double Height=FMath::Abs(P.Z-Q.Z);
            D.Wall((P+Q)*.5-Up(.84),FVector(80.,FMath::Abs(P.Y-Q.Y),Height+.58),F,false);
            for(double X:{-40.,-15.,10.,40.})
                Pole(P+F*X,Q+F*X,.44,.44,Grey,4);
            if(I==4||I==7)
                Box((P+Q)*.5-Up(1.1),FVector(62.,.62,.32),White,EMat::Lamp,F,true);
        }
        for(double S:{-1.,1.})
        {
            const FVector Face=Origin+East*(S*40.);
            for(int32 I=0;I<8;++I)
            {
                const FVector P=Face+South*(I*3.54-12.4)+Up(23.);
                Box(P,FVector(1.24,3.56,1.6),I%2 ? Coal:Amber);
            }
            for(double T:{-1.,1.})
            {
                const FVector Jamb=Face+South*(T*35.);
                Solid(Jamb+Up(7.),FVector(2.,4.,14.),Dark);
                Box(Jamb+Up(14.4),FVector(1.7,1.7,.86),Safety,EMat::Lamp);
                Loose(Jamb+East*(S*3.),EProp::Drum);
            }
        }
    };
    for(int32 I=0;I<5;++I)
    {
        const FVector Spot=C-East*224.+South*((I-2)*164.);
        Shelter(Spot);
        const FString Name=FString::Printf(TEXT("S / 0%d"),I+1);
        Board(Spot+East*40.+Up(25.5),East,20.,3.5,*Name,Dark,White);
        Stripe(Spot-East*32.+Up(.022),Spot+East*91.+Up(.022),.27,Amber);
        for(int32 K=0;K<3;++K)
            Loose(Spot+FVector(47.+K*2.,27.,0.),EProp::Crate);
    }

    // A low operations block, a glazed tower and a fenced radar installation.
    const FVector Ops=C+East*229.;
    Solid(Ops+Up(7.),FVector(62.,153.,14.),Green);
    Box(Ops+Up(14.),FVector(67.,156.,.8),Grey);
    for(double S:{-1.,1.})
    {
        const FVector Side=Ops+East*(S*31.24);
        Box(Side+Up(9.),FVector(.62,146.,5.7),Coal,EMat::Glass);
        for(int32 I=-9;I<=9;++I)
            Box(Side+South*(I*7.8)+Up(9.),FVector(.88,.43,5.9),Grey);
    }
    Board(Ops-East*32.+Up(13.72),-East,78.,5.1,TEXT("MISTRAL / AIR STATION"),Coal,White);
    const FVector Tower=Ops+South*28.;
    Solid(Tower+Up(35.),FVector(18.,18.,42.),Grey);
    for(int32 I=0;I<7;++I)
        Box(Tower+Up(15.5+I*5.),FVector(18.84,18.84,1.2),I%2?Green:Dark);
    Solid(Tower+Up(56.),FVector(32.,32.,9.),Coal,EMat::Glass);
    Box(Tower+Up(51.),FVector(36.,36.,1.6),Safety,EMat::Matte,East,true);
    Box(Tower+Up(61.),FVector(35.,35.,1.12),White);
    Pole(Tower+Up(61.),Tower+Up(88.),.59,.21,Coal);
    Box(Tower+Up(88.2),FVector(.66,.66,.67),Safety,EMat::Lamp);
    for(int32 I=0;I<4;++I)
    {
        const FVector Pad=C+East*208.+South*((I<2?-1.:1.)*(155.+(I%2)*84.))+Up(.012);
        Ring(Pad,0.,30.,Tarmac,40,EMat::Road);
        Ring(Pad+Up(.033),21.8,1.,Amber);
        Paint(Pad+Up(.041),I%2?South:East,TEXT("H"),16.,White);
    }
    const FVector Dome=C+East*229.-South*368.;
    Solid(Dome+Up(5.),FVector(54.,54.,10.),Green);
    FVector Previous=Dome+Up(9.);
    double LastRadius=17.;
    for(int32 J=1;J<=9;++J)
    {
        const double A=J*PI/18.,Radius=17.*FMath::Cos(A);
        const FVector Next=Dome+Up(9.+17.*FMath::Sin(A));
        Pole(Previous,Next,LastRadius,FMath::Max(.001,Radius),J%2?Grey:White,18);
        Previous=Next;
        LastRadius=Radius;
    }
    D.Wall(Dome+Up(17.5),FVector(26.,26.,17.));
    for(double S:{-1.,1.})
    {
        for(int32 I=-9;I<=9;++I)
        {
            const FVector P=Dome+East*(S*43.)+South*(I*4.);
            Loose(P,EProp::Fence,South);
        }
    }
    for(int32 I=0;I<6;++I)
    {
        const FVector Tank=C+East*(188.+I%3*31.)+South*(332.+42.*(I/3));
        Pole(Tank,Tank+Up(13.),11.,11.,Grey,15);
        Pole(Tank+Up(13.),Tank+Up(13.5),11.,.01,Dark,15);
        Pole(Tank+Up(8.),Tank+Up(9.5),11.1,11.1,Amber,15);
        D.Wall(Tank+Up(6.6),FVector(19.,19.,13.2));
    }
}
}
