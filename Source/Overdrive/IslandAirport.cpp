#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FFlightShed
{
    FCity& City;
    const FVector Base;
    const int32 Bay;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Navy=RGB(0x223A53),Slate=RGB(0x53697B),Ink=RGB(0x293440),Pearl=RGB(0xE3E6DD);
    const FColor Steel=RGB(0x9CAEB9),Bolt=RGB(0x718EA1),White=RGB(0xFFF0C7),Glass=RGB(0x377893);
    const FColor Yellow=RGB(0xF6BA31),Coral=RGB(0xE8552C),Mint=RGB(0x159F96);
    const FColor Livery;
    const double Eave,Rise;
    const bool Open;

    FFlightShed(FCity& Builder,FVector P,int32 ID)
        : City(Builder),Base(P),Bay(ID),Livery(ID%3==0?Coral:ID%3==1?Mint:RGB(0x226BA3)),
          Eave(21.6+(ID%3)*1.8),Rise(16.4+(ID%2)*3.7),Open(ID==1||ID==3) {}

    FVector Place(double X,double Y,double Z) const
    {
        return Base+FVector(X,Y,Z);
    }

    double Vault(double X) const
    {
        const double U=X/74.;
        return Eave+Rise*(1.-U*U)*(.982+.12*U*U);
    }

    void Roof()
    {
        // Longitudinal standing seams and translucent strips follow the
        // barrel section. Each six-metre slice has its own landing surface.
        constexpr int32 Count=24;
        for(int32 I=0;I<Count;++I)
        {
            const double X=-74.+I*148./Count,Y=-74.+(I+1)*148./Count;
            const double H=Vault(X),K=Vault(Y);
            const FVector A=Place(X,-65.54,H),B=Place(Y,-65.54,K),C=Place(Y,65.54,K),D=Place(X,65.54,H);
            const bool Window=I==4||I==5||I==18||I==19;
            const FColor Skin=Window?Glass:I%2?Shade(Steel,1.06):Steel;
            City.Quad(A,B,C,D,Skin,Window?EMat::Glass:EMat::Metal);
            City.D.Floor(A,B,C,D);
            // The upper skin also blocks aircraft entering from below.
            const double Low=FMath::Min(H,K);
            City.D.Wall(Place((X+Y)*.5,0.,Low-.14),FVector(Y-X+.05,131.1,.38),East,false);
            City.Pole(A,D,.13,.13,Window?Pearl:Slate,5,EMat::Metal);
            for(double S:{-1.,1.})
            {
                const FVector AA=S>0.?D:A,BB=S>0.?C:B;
                const FVector Inner=-South*(S*7.2);
                City.Quad(AA+Up(.17),BB+Up(.17),BB+Inner+Up(.17),AA+Inner+Up(.17),Livery);
                City.Pole(AA,BB,.84,.84,Pearl,6,EMat::Metal);
                City.Pole(AA+South*(S*.92),BB+South*(S*.92),.23,.23,Livery,6,EMat::Lamp);
                const FVector EndA=Place(X,65.*S,Eave-.09),EndB=Place(Y,65.*S,Eave-.09);
                City.Quad(EndA,EndB,BB,AA,(I/2)%2?Slate:Navy,EMat::Metal);
                City.Pole(EndA,AA,.21,.21,Pearl,5);
                if(Low>Eave+.66)
                    City.D.Wall(Place((X+Y)*.5,S*64.51,(Low+Eave)*.5),FVector(Y-X+.04,1.22,Low-Eave),East,false);
            }
            for(int32 J=-4;J<=4;++J)
            {
                const FVector P=Place(X,J*14.3,H-.83),Q=Place(Y,J*14.3,K-.83);
                City.Pole(P,Q,.61,.61,Slate,6,EMat::Metal);
                if(Window||J%2==0)
                    City.Pole(P+Up(.98),Q+Up(.98),.25,.25,Pearl,5,EMat::Metal);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector Trim=Place(74.*S,0.,Eave);
            City.Box(Trim,FVector(1.93,131.9,1.46),Navy,EMat::Metal,East,true);
            const FVector Vent=Place(S*55.72,0.,Vault(55.72)+1.77);
            for(int32 J=-1;J<=1;++J)
            {
                const FVector Hub=Vent+South*(J*33.7);
                City.Box(Hub,FVector(8.32,20.14,3.98),Slate,EMat::Metal);
                City.Box(Hub+Up(2.05),FVector(8.71,20.46,.32),Pearl);
                for(double Side:{-1.,1.})
                {
                    const FVector Fan=Hub+South*(Side*4.57)+Up(2.25);
                    City.Ring(Fan,.13,3.12,Navy,16);
                    City.Ring(Fan+Up(.06),2.49,.23,Bolt,16);
                    for(int32 K=0;K<5;++K)
                        City.Stripe(Fan+Up(.11),Fan+Az(K*PI*.4)*2.5+Up(.11),.28,Bolt);
                }
            }
        }
        // The roof code is readable from approach height, on a flat plinth
        // between the two bands of glass. Both aprons carry the same number.
        const double Height=Vault(0.)+.61;
        const FString Label=FString::Printf(TEXT("0%d"),Bay+1);
        City.Solid(Place(0.,0.,Height-1.58),FVector(46.31,91.28,3.16),Navy,EMat::Metal);
        for(double S:{-1.,1.})
        {
            const FVector Center=Place(0.,S*23.1,Height+.09);
            City.Paint(Center,-South*S,*Label,18.91,Pearl);
            City.Stripe(Center+South*(S*15.37)-East*19.88,Center+South*(S*15.37)+East*19.88,5.64,Livery);
            City.Box(Place(22.66*S,0.,Height+.11),FVector(.84,90.76,.42),Pearl,EMat::Metal);
            City.Box(Place(68.*S,58.,Vault(68.)+1.29),FVector(.77,.78,1.61),Coral,EMat::Lamp);
        }
        for(int32 I=-2;I<=2;++I)
        {
            const FVector Center=Place(I*6.01,0.,Height+.09);
            City.Stripe(Center-East*1.3-South*3.6,Center+East*1.3+South*3.6,2.36,Livery);
        }
    }

    void LongSide(double S)
    {
        const FVector Wall=Place(S*73.43,0.,0.),Out=East*S;
        // Leave a continuous 38 m cargo aisle from hangar 01 to hangar 06.
        City.Solid(Wall+Up((Eave+15.6)*.5),FVector(1.14,130.,Eave-15.6),Navy,EMat::Metal);
        City.Box(Wall+Up(15.42),FVector(1.73,42.8,.44),Livery,EMat::Lamp,East,true);
        for(double K:{-1.,1.})
        {
            const FVector Q=Wall+South*(42.*K);
            City.Solid(Q+Up(7.8),FVector(1.14,46.,15.6),Steel,EMat::Metal);
            City.Box(Q+Up(2.12),FVector(1.6,46.,4.24),Slate,EMat::Matte,East,true);
            City.Box(Q+Up(10.31),FVector(1.66,45.51,5.51),Glass,EMat::Glass);
            City.Box(Q+Up(6.18),FVector(1.77,46.1,1.56),Livery);
            for(int32 J=-3;J<=3;++J)
                City.Box(Q+South*(J*6.81)+Up(Eave*.5),FVector(1.93,.49,Eave),Pearl);
            const FVector Post=Wall+South*(K*19.84);
            City.Box(Post+Up(7.55),FVector(2.24,1.58,15.1),Ink,EMat::Metal);
            for(int32 J=0;J<6;++J)
                City.Box(Post+Up(.64+J*1.11),FVector(2.32,1.68,.49),Yellow);
        }
        for(double Side:{-1.,1.})
        {
            City.Board(Wall+Out*(Side*.79)+Up(18.49),Out*Side,26.45,3.73,
                *FString::Printf(TEXT("TRANSFER   /   0%d"),Bay+1),Navy,Yellow);
        }
    }

    void Door(double S)
    {
        const FVector Face=South*S,Wall=Base+Face*64.4;
        const bool Aisle=Open&&S>0.;
        const double Gap=Aisle?33.6:.0;
        const double H=Eave-.83;
        for(double Side:{-1.,1.})
        {
            const FVector Edge=Wall+East*(Side*(73.81+Gap)*.5);
            City.Solid(Edge+Up(H*.5),FVector(73.81-Gap,1.21,H),Navy,EMat::Metal);
            for(int32 K=0;K<4;++K)
            {
                const double Pitch=(73.81-Gap)*.25;
                const FVector P=Wall+East*(Side*(Gap+Pitch*(K+.5)))+Face*.78;
                City.Box(P+Up(H*.49),FVector(Pitch-.43,.41,H*.98),K%2?Bolt:Steel,EMat::Metal);
                City.Box(P+Up(H*.67)+Face*.28,FVector(Pitch-1.12,.26,4.49),Glass,EMat::Glass);
                City.Box(P+Up(H*.31)+Face*.34,FVector(Pitch-.39,.28,1.41),Livery);
                City.Box(P+Up(H*.51)+Face*.29,FVector(.31,.33,H*.94),Navy,EMat::Metal);
                if(K==3)
                {
                    City.Board(P+Face*.71+Up(3.87),Face,6.33,5.02,*FString::Printf(TEXT("0%d"),Bay+1),Navy,White);
                    City.Box(P+Face*.93+Up(H-.69),FVector(1.78,.82,.67),Coral,EMat::Lamp,East,true);
                }
            }
            if(Aisle)
            {
                const FVector Jamb=Wall+East*(Side*(Gap+.64));
                City.Box(Jamb+Up(H*.5),FVector(1.64,3.52,H),Navy,EMat::Metal);
                for(int32 J=0;J<7;++J)
                    City.Box(Jamb+Up(1.23+1.66*J),FVector(1.77,3.71,.71),Yellow);
                City.Box(Jamb+Up(H*.79),FVector(1.91,3.83,3.16),Mint,EMat::Lamp);
            }
        }
        City.Box(Wall+Up(H+.27),FVector(149.,2.91,1.67),Navy,EMat::Metal,East,true);
        City.Box(Wall+Face*1.53+Up(H-.18),FVector(148.,.41,.31),Aisle?Mint:Livery,EMat::Lamp,East,true);
        if(Aisle) City.D.Wall(Wall+Up(H+.27),FVector(68.,2.91,1.67),East,false);
        const FVector Sign=Wall+Up(H+5.74)+Face*2.12;
        City.Board(Sign,Face,52.,6.61,*FString::Printf(TEXT("HANGAR   0%d"),Bay+1),Navy,White);
        for(double Side:{-1.,1.})
        {
            const FVector Q=Sign+East*(Side*31.41);
            City.Box(Q,FVector(7.21,.68,5.1),Livery,EMat::Metal,East,true);
            for(double K:{-1.,1.})
                City.Pole(Q+East*(K*1.26-1.02)+Face*.41-Up(1.71),
                    Q+East*(K*1.26+1.02)+Face*.41+Up(1.71),.31,.31,Pearl,4,EMat::Matte);
        }
    }

    void Cargo()
    {
        // A wheeled ground-power cart, freight cages, spare turbofans and
        // mobile workshop. All solids remain well back from either taxi line.
        const FVector Shop=Place(-34.,-48.,0.);
        City.Solid(Shop+Up(4.87),FVector(53.,19.,9.71),Slate,EMat::Metal);
        City.Box(Shop+Up(9.87),FVector(54.27,20.28,.58),Pearl,EMat::Metal,East,true);
        City.Box(Shop+South*9.61+Up(6.64),FVector(49.,.52,3.47),Glass,EMat::Glass);
        City.Board(Shop+South*10.17+Up(4.19),South,26.,1.76,TEXT("AURORA  /  SERVICE"),Ink,White);
        for(int32 J=-4;J<=4;++J)
            City.Box(Shop+South*9.97+East*(J*5.89)+Up(6.64),FVector(.23,.27,3.52),Steel);
        for(int32 J=0;J<3;++J)
        {
            const FVector P=Place(12.+17.83*J,-46.73,0.);
            City.Solid(P+Up(1.06),FVector(12.74,9.68,2.06),Slate,EMat::Metal);
            if((J+Bay)%2==0)
            {
                const FVector Core=P+Up(6.67);
                City.Pole(Core-South*3.83,Core+South*3.81,3.58,4.66,Livery,16,EMat::Metal);
                City.Pole(Core+South*3.81,Core+South*4.17,4.67,4.27,Pearl,16,EMat::Metal);
                City.Pole(Core+South*4.17,Core+South*4.05,4.27,.12,Ink,16);
                City.Pole(Core+South*4.19,Core+South*6.23,1.44,.17,Steel,8,EMat::Metal);
                for(int32 K=0;K<14;++K)
                {
                    const double A=K*PI/7.;
                    const FVector In=East*FMath::Cos(A)+Up(FMath::Sin(A));
                    const FVector Out=East*FMath::Cos(A+.19)+Up(FMath::Sin(A+.19));
                    City.Pole(Core+South*4.21+In*1.2,Core+South*4.24+Out*3.98,.14,.26,Bolt,4,EMat::Metal);
                }
            }
            else
            {
                City.Solid(P+Up(4.32),FVector(11.8,8.51,4.53),Livery,EMat::Metal);
                for(double S:{-4.64,0.,4.64})
                    City.Box(P+East*S+Up(4.35),FVector(.42,8.71,4.74),Pearl);
            }
            City.Loose(P+South*11.86+East*.83,EProp::Crate,East);
        }
        for(double S:{-1.,1.})
        {
            const FVector C=Place(S*54.,37.41,0.);
            City.Solid(C+Up(1.02),FVector(8.46,4.8,1.07),Steel,EMat::Metal);
            City.Box(C+Up(2.01),FVector(7.38,4.52,1.37),Livery,EMat::Metal);
            City.Box(C+East*2.75+Up(3.24),FVector(1.75,4.07,1.58),Glass,EMat::Glass);
            City.Box(C+East*2.75+Up(4.07),FVector(2.06,4.38,.26),Pearl,EMat::Metal,East,true);
            City.Box(C+East*2.8+Up(4.31),FVector(.66,.66,.39),Yellow,EMat::Lamp);
            for(double Side:{-1.,1.})
                for(double X:{-2.74,2.74})
                {
                    const FVector Wheel=C+East*X+South*(Side*2.29)+Up(.72);
                    City.Pole(Wheel-South*.39,Wheel+South*.39,.72,.72,Ink,8);
                    City.Pole(Wheel+South*(Side*.4),Wheel+South*(Side*.43),.72,.09,Bolt,8,EMat::Metal);
                }
            for(int32 J=-2;J<=2;++J)
                City.Loose(C+East*(J*3.83)-South*6.53,EProp::Cone);
        }
    }

    void Ground()
    {
        const FColor Gray=RGB(0x596573),Stone=RGB(0x8A949F);
        const FVector Line=Base+Up(.048);
        City.Stripe(Line-East*86.9,Line+East*86.9,35.11,Gray,EMat::Road);
        for(double S:{-1.,1.})
        {
            const FVector P=Line+South*(S*16.48)+Up(.017);
            City.RoadLine(P-East*87.2,P+East*87.2,.41,Yellow);
            City.RoadLine(P-East*87.2-South*S,P+East*87.2-South*S,.19,Pearl);
            for(int32 J=-6;J<=6;++J)
            {
                const FVector Q=P+East*(J*13.14);
                City.Box(Q+Up(.026),FVector(.98,.33,.08),Mint,EMat::Lamp,East,true);
            }
        }
        for(int32 J=-8;J<=8;++J)
        {
            const FVector P=Line+East*(J*10.)+Up(.026);
            City.RoadLine(P-East*2.31,P+East*2.31,.31,Pearl);
        }
        if(Open)
        {
            const FVector Pad=Line+South*48.+Up(.013);
            City.Stripe(Pad-South*30.,Pad+South*30.,56.,Gray,EMat::Road);
            City.RoadLine(Pad-South*29.99+Up(.022),Pad+South*111.+Up(.022),.42,Yellow);
            for(double S:{-1.,1.})
            {
                const FVector P=Pad+East*(S*27.1)+Up(.024);
                City.RoadLine(P-South*30.,P+South*30.,.48,Yellow);
                City.Paint(P-East*(S*12.6)+South*5.,-South,TEXT("OPEN"),3.83,Pearl);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector P=Line+South*87.+East*(S*55.);
            City.Stripe(P-East*15.26,P+East*15.26,22.18,Stone,EMat::Road);
            for(int32 J=-3;J<=3;++J)
            {
                const FVector A=P+East*(J*3.61)+Up(.03);
                City.RoadLine(A-South*10.23-East*2.8,A+South*10.23+East*2.8,.79,Pearl);
            }
        }
    }

    void Build()
    {
        Roof();
        for(double S:{-1.,1.}) { LongSide(S); Door(S); }
        Ground();
        const int32 Saved=City.Detail;
        City.Detail=1;
        Cargo();
        City.Detail=Saved;
        for(int32 J=-2;J<=2;++J)
        {
            const FVector A=Place(J*24.,0.,Eave+5.38);
            City.Box(A,FVector(1.42,121.,.61),Navy,EMat::Metal,East,true);
            for(double Y:{-42.,0.,42.})
            {
                const FVector Lamp=A+South*Y-Up(.52);
                City.Box(Lamp,FVector(.81,27.,.36),White,EMat::Lamp,East,true);
                if(City.Owner&&(J%2==0||Y==0.)) City.D.StreetLight(Lamp-Up(.29),White,2140.f,64.f,INDEX_NONE,true);
            }
        }
    }
};

void AirfieldLines(FCity& City)
{
    // Twin touchdown zones, an inset approach-light crossbar and the dark
    // rubber trails that fan out as aircraft settle onto their main gear.
    const FVector Axis=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Yellow=RGB(0xEFB636),Red=RGB(0xEE452E),Cream=RGB(0xEBE9D9),Ink=RGB(0x273446);
    const FColor Mint=RGB(0x2BFFB7),Blue=RGB(0x5298F3),Rubber=RGB(0x3E444D);
    FRandomStream Skid(79411);
    for(double Dir:{-1.,1.})
    {
        const FVector F=Axis*Dir;
        const FVector Threshold(-1700.-688.*Dir,0.,4.085);
        for(double Side:{-1.,1.})
        {
            const FVector R=South*Side;
            const FVector Aim=Threshold+F*237.+R*15.;
            City.Stripe(Aim-F*21.,Aim+F*21.,6.64,Cream);
            for(int32 J=0;J<4;++J)
            {
                const FVector Marker=Threshold+F*(J==0?120.:J*111.+218.)+R*12.4;
                for(int32 K=0;K<FMath::Max(1,3-J);++K)
                {
                    const FVector P=Marker+R*(K*3.69);
                    City.Stripe(P-F*12.,P+F*12.,1.87,Cream);
                }
            }
            for(int32 J=0;J<13;++J)
            {
                const double Offset=Skid.FRandRange(2.41f,8.19f);
                const FVector Start=Threshold+F*Skid.FRandRange(124.f,315.f)+R*Offset-Up(.013);
                const FVector End=Start+F*Skid.FRandRange(33.f,147.f)+R*Skid.FRandRange(-2.f,2.f);
                City.Stripe(Start,End,Skid.FRandRange(.108f,.316f),Shade(Rubber,Skid.FRandRange(.78f,1.14f)));
            }
            for(int32 J=0;J<10;++J)
            {
                const FVector Spot=Threshold+R*(3.+J*3.3);
                City.Box(Spot+Up(.057),FVector(.44,.91,.099),Mint,EMat::Lamp);
                City.Box(Spot-F*6.21+Up(.057),FVector(.44,.91,.099),Red,EMat::Lamp);
            }
        }
        for(int32 J=0;J<4;++J)
        {
            const FVector Spot=Threshold+F*183.+South*(48.+J*5.4);
            City.Box(Spot+Up(.26),FVector(.79,1.88,.85),Ink);
            City.Box(Spot+Up(.32)-F*.42,FVector(.14,1.61,.51),J<2?Red:Cream,EMat::Lamp);
        }
    }
    for(int32 J=0;J<3;++J)
    {
        const double X=J==0?-2260.:J==1?-1640.:-1170.;
        const FVector Center(X,-96.,4.079);
        const FVector Stop(X,-62.,4.091);
        for(double S:{-1.,1.})
        {
            const FVector H=Axis*S;
            for(int32 K=0;K<12;++K)
            {
                const auto Arc=[&](int32 I)
                {
                    const double T=I*PI/24.;
                    return Center+H*(26.*(1.-FMath::Sin(T)))+South*(26.*(1.-FMath::Cos(T)));
                };
                City.Stripe(Arc(K),Arc(K+1),.39,Yellow);
            }
            const FVector Panel=Stop+H*11.1-South*4.8;
            City.Stripe(Panel-Axis*5.2,Panel+Axis*5.2,6.4,Red);
            City.Paint(Panel+Up(.026),South,TEXT("09-27"),1.81,Cream);
            for(int32 K=0;K<6;++K)
            {
                const FVector A=Stop+H*(2.1+K*3.43);
                City.Stripe(A-H,A+H,.44,Yellow);
                City.Stripe(A-H+South,A+H+South,.44,Yellow);
            }
        }
        for(double L:{-1.84,-.93})
            City.Stripe(Stop-Axis*21.+South*L,Stop+Axis*21.+South*L,.47,Yellow);
    }
    for(int32 I=0;I<6;++I)
    {
        const FVector P(-2180.+I*175.,-138.,4.059);
        City.Stripe(P-Axis*7.6,P+Axis*7.6,7.26,Ink);
        City.Paint(P+Up(.038),-South,*FString::Printf(TEXT("B  %d"),I+1),3.6,Yellow);
    }
    for(int32 I=0;I<56;++I)
    {
        const FVector Q(-2260.+I*19.,-96.,4.093);
        City.Box(Q,FVector(.55,.55,.072),Mint,EMat::Lamp);
        City.Box(Q-South*19.6,FVector(.39,.39,.25),Blue,EMat::Lamp);
    }
}
}

void FCity::Airliner(FVector P,FVector F,FColor Livery)
{
    const FVector R=Right(F);
    const FColor Pearl=RGB(0xEBE9DF), Dark=RGB(0x263542),Wheel=RGB(0x1D2126), Silver=RGB(0x909AA2);
    const auto Local=[&](double X,double Y,double Z)
    {
        return P+F*X+R*Y+Up(Z);
    };
    // Circular stations define the taper at both ends of the fuselage.
    const double Stations[][3]={
        {-24.,6.25,.22},{-19.,5.90,1.22},{-13.,5.48,2.27},{-7.,5.34,2.56},
        {14.,5.34,2.56},{17.,5.19,2.35},{19.5,5.1,1.96},{21.6,4.93,1.21},{22.9,4.67,.12}
    };
    const auto Station=[&](int32 I,int32 J)
    {
        const double Angle=J*PI/8.;
        return Local(Stations[I][0],Stations[I][2]*FMath::Cos(Angle),Stations[I][1]+Stations[I][2]*FMath::Sin(Angle));
    };
    for(int32 I=1;I<int32(UE_ARRAY_COUNT(Stations));++I)
        for(int32 J=0;J<16;++J)
        {
            const FColor Band=I<=2?Livery:(J==14||J==15||J==8||J==9)?Livery:J>9?Silver:Pearl;
            Quad(Station(I-1,J),Station(I-1,J+1),Station(I,J+1),Station(I,J),Band);
        }
    D.Wall(Local(0.,0.,5.28),FVector(44.,4.5,4.45),F);
    for(double Side:{-1.,1.})
    {
        const FVector Out=R*Side;
        // Swept wings and upturned winglets.
        const FVector Lead=Local(4.9,Side*1.8,4.1),Wing=Local(-4.,Side*21.,5.0);
        const FVector Tip=Local(-6.,Side*21.,5.),Trail=Local(-6.5,Side*1.8,3.75);
        Quad(Lead,Wing,Tip,Trail,Pearl);
        Quad(Lead-Up(.43),Wing,Tip,Trail-Up(.43),Silver);
        Quad(Lead,Lead-Up(.43),Wing-Up(.22),Wing,Silver);
        Quad(Wing,Tip,Tip+Up(1.9)-F*.82,Wing+Up(1.9)-F*1.45,Livery);
        Box(Tip+Up(1.88)-F*.92,FVector(.56,.24,.18),Side<0.?RGB(0xFF4731):RGB(0x47EE95),EMat::Lamp);
        D.Wall(Local(-1.8,Side*10.8,4.2),FVector(5.,17.3,.44),F);
        Quad(Local(-17.,Side*.55,6.8),Local(-21.,Side*7.7,7.),
             Local(-23.,Side*7.7,7.),Local(-21.,Side*.55,6.8),Pearl);

        // Underwing nacelles, dark intakes and front spinners.
        const FVector Nacelle=Local(3.2,Side*7.,2.75);
        Pole(Nacelle-F*2.1,Nacelle+F*2.06,1.14,1.52,Livery,14);
        Pole(Nacelle+F*2.06,Nacelle+F*2.22,1.52,1.43,Silver,14);
        Pole(Nacelle+F*2.22,Nacelle+F*2.20,1.43,.046,Dark,14);
        Pole(Nacelle+F*2.20,Nacelle+F*2.84,.38,.03,Silver,8);
        Pole(Nacelle-F*2.1,Nacelle-F*2.82,.92,.71,Dark,12);
        D.Wall(Nacelle,FVector(4.6,2.66,2.73),F);
        Quad(Local(17.4,Side*2.22,5.68),Local(20.25,Side*1.76,5.42),
             Local(19.8,Side*1.36,6.33),Local(17.4,Side*1.95,6.66),Dark,EMat::Glass);
        for(int32 I=0;I<23;++I)
        {
            const FVector Center=Local(-6.+I*.92,Side*2.58,5.84);
            Quad(Center-F*.195-Up(.28),Center+F*.195-Up(.28),
                 Center+F*.195+Up(.28),Center-F*.195+Up(.28),Dark,EMat::Glass);
        }
        Text(Local(2.,Side*2.29,6.75),Out,TEXT("AURORA AIR"),1.05,Livery,EMat::Matte);
        const FVector Foot=Local(-2.,Side*3.3,.61);
        Pole(Foot,Foot+Up(3.3),.23,.18,Silver);
        for(double X:{-.66,.66})
            Pole(Foot+F*X-R*.52,Foot+F*X+R*.52,.63,.63,Wheel,8);
        D.Wall(Foot+Up(.91),FVector(2.4,1.39,3.1),F,false);
    }
    Quad(Local(-14.,0.,7.1),Local(-20.,0.,7.),Local(-22.8,0.,14.2),Local(-20.2,0.,14.2),Livery);
    Quad(Local(-18.8,-.05,9.),Local(-20.1,-.05,9.),Local(-21.24,-.05,12.7),Local(-20.,-.05,12.7),Pearl);
    const FVector Nose=Local(15.4,0.,.55);
    Pole(Nose,Nose+Up(2.73),.19,.18,Silver);
    Pole(Nose-R*.49,Nose+R*.49,.57,.57,Wheel,8);
    D.Wall(Nose+Up(.94),FVector(1.2,1.1,3.),F,false);
}

void FCity::Apron()
{
    const FColor Red=RGB(0xE54B29),Ink=RGB(0x253A55),White=RGB(0xECEAD7),Amber=RGB(0xF7BC2D);
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    Stripe(FVector(-2344.,0.,4.078),FVector(-2314.,0.,4.078),30.,RGB(0x424850),EMat::Road);
    Stripe(FVector(-1086.,0.,4.078),FVector(-1056.,0.,4.078),30.,RGB(0x424850),EMat::Road);
    Paint(FVector(-2329.,0.,4.101),East,TEXT("09"),12.,White);
    Paint(FVector(-1071.,0.,4.101),-East,TEXT("27"),12.,White);
    AirfieldLines(*this);

    Stripe(FVector(-2270.,-96.,4.048),FVector(-1180.,-96.,4.048),.36,Amber);
    for(int32 I=0;I<6;++I)
    {
        const double X=-2180.+175.*I;
        FFlightShed Hangar(*this,FVector(X,-370.,4.016),I);
        Hangar.Build();
        Stripe(FVector(X,-290.,4.048),FVector(X,-96.,4.048),.34,Amber);
        if(I==1||I==3) continue;
        const FVector Spot=Flat(X,-202.);
        Airliner(Spot,South,(I%3)==0?Red:RGB(0x226F8F));
        for(double Side:{-1.,1.})
        {
            const FVector A=Spot+East*(31.*Side)+Up(.042);
            Stripe(A-South*41.,A+South*41.,.27,White);
            for(int32 J=0;J<3;++J)
            {
                const FVector T=A+South*(6.*J-1.);
                Box(T+Up(.39),FVector(2.4,3.27,.8),Ink);
                Box(T+Up(1.32),FVector(2.1,3.01,1.26),J==0?Red:White);
            }
        }
    }
    for(double X:{-2260.,-1640.,-1170.})
    {
        Slab(FVector(X,-50.,3.975),FVector(44.,51.,.118),RGB(0x676E76),EMat::Road);
        Stripe(FVector(X,-96.,4.062),FVector(X,-18.,4.062),.38,Amber);
        for(double S:{-1.,1.}) Stripe(FVector(X+S*21.,-76.,4.063),FVector(X+S*21.,-35.,4.063),.33,White);
    }

    // Control tower gallery and aerials.
    for(int32 I=0;I<9;++I)
    {
        const double Offset=-20.+I*5.;
        for(double S:{-1.,1.})
        {
            Box(FVector(-1150.+Offset,-320.+S*21.54,71.),FVector(.19,.2,11.),Ink);
            Box(FVector(-1150.+S*21.54,-320.+Offset,71.),FVector(.2,.19,11.),Ink);
        }
    }
    Box(FVector(-1150.,-320.,65.1),FVector(49.,49.,1.55),Red,EMat::Matte,East,true);
    Pole(FVector(-1150.,-320.,83.),FVector(-1150.,-320.,83.51),7.5,7.5,Red,16);
    Box(FVector(-1150.,-320.,98.18),FVector(.72,.72,.6),Red,EMat::Lamp);
    Board(FVector(-1150.,-309.28,43.),South,22.,5.2,TEXT("ATC"),Ink,White);
}

void FCity::Concourse()
{
    const FVector East=FVector::ForwardVector,North=-FVector::RightVector;
    const FColor Ink=RGB(0x263E56),Pearl=RGB(0xDCE4E4),Silver=RGB(0xA7B2B4);
    const FColor Glass=RGB(0x387D97),Orange=RGB(0xE75B30),Teal=RGB(0x229F9D),Gold=RGB(0xF2B23C);
    const FColor Colors[]={Orange,Teal,Gold};
    static const TCHAR* Labels[]={TEXT("ARRIVALS"),TEXT("AURORA INTERNATIONAL"),TEXT("DEPARTURES")};
    Slab(FVector(-1670.,-531.,3.92),FVector(1168.,111.,.14),Silver);
    Slab(FVector(-1670.,-576.,3.96),FVector(1168.,19.,.09),RGB(0x59626F),EMat::Road);
    for(int32 I=-38;I<=38;++I)
    {
        const FVector A=Flat(-1670.+I*15.,-576.)+Up(.023);
        RoadLine(A-East*2.5,A+East*2.5,.21,Pearl);
    }

    for(int32 J=0;J<3;++J)
    {
        const FVector TerminalBase=Flat(-2030.+368.*J,-511.);
        const FColor Accent=Colors[J];
        const double Height=J==1?24.:17.;
        Solid(TerminalBase+Up(Height*.5),FVector(289.,55.,Height),Ink);
        const FVector Facade=TerminalBase+North*27.75;
        for(int32 I=-17;I<=17;++I)
        {
            const FVector Bay=Facade+East*(I*8.18);
            Box(Bay+Up(Height*.5),FVector(8.05,.63,Height-.26),Glass,EMat::Glass);
            Box(Bay-East*4.04+Up(Height*.5),FVector(.42,.97,Height),Pearl);
            Box(Bay+North*.38+Up(8.3),FVector(8.2,.25,.94),Accent);
            if(I%4==0)
            {
                Box(Bay+North*.63+Up(3.),FVector(6.92,.31,5.9),Ink);
                for(double K:{-1.,1.})
                    Box(Bay+East*(K*1.61)+North*.83+Up(2.95),FVector(2.99,.22,5.41),Glass,EMat::Glass);
            }
        }
        // A shallow vaulted roof with separate collision faces for aircraft.
        const FVector A=TerminalBase+Up(Height)+North*30.;
        const FVector Along=East*150.;
        const auto Eave=[&](int32 I)
        {
            const double T=I/8.;
            return A-North*(T*60.)+Up(6.8*FMath::Sin(T*PI));
        };
        for(int32 I=0;I<8;++I)
        {
            const FVector P=Eave(I),Q=Eave(I+1);
            Quad(P-Along,P+Along,Q+Along,Q-Along,I%2?Pearl:Silver,EMat::Metal);
            D.Floor(P-Along,P+Along,Q+Along,Q-Along);
            for(double K:{-1.,1.}) Tri(TerminalBase+Up(Height)+Along*K,P+Along*K,Q+Along*K,Pearl);
        }
        const FVector Awning=Facade+North*12.6+Up(8.2);
        Box(Awning,FVector(308.,25.2,1.13),Pearl,EMat::Matte,East,true);
        D.Wall(Awning,FVector(308.,25.2,1.13));
        Box(Awning+North*12.63,FVector(308.,.27,.61),Accent,EMat::Lamp);
        for(int32 I=-5;I<=5;++I)
        {
            const FVector P=Facade+North*21.+East*(I*28.);
            Solid(P+Up(3.9),FVector(.78,.78,7.8),Ink,EMat::Matte,East,false);
            Pole(P+Up(3.65),P-North*8.+Up(7.93),.28,.26,Ink,5);
            Box(P+Up(1.42),FVector(.85,.85,.78),Accent);
            Box(P-North*4.7+Up(7.52),FVector(11.,.49,.18),Pearl,EMat::Lamp,East,true);
            if(Owner) D.StreetLight(P-North*4.7+Up(7.31),Pearl,328.f,19.f);
            if(I%2==0)
            {
                Loose(P+East*4.,EProp::Bench,East);
                Loose(P+East*6.3,EProp::Waste,East);
            }
        }
        Board(Facade+Up(Height-4.)+North*1.1,North,J==1?157.:82.,6.3,Labels[J],Ink,Pearl);
        for(double S:{-1.,1.})
        {
            const FVector P=Facade+North*26.+Up(8.12)+East*(S*109.);
            Board(P,North,29.,3.6,J==0?TEXT("BAGGAGE"):J==1?TEXT("CHECK IN"):TEXT("GATES"),Ink,Accent);
            Stripe(P-Up(8.08)-East*37.,P-Up(8.08)+East*37.,.61,Accent);
        }
    }
    const FVector Rail=Flat(-1680.,-631.);
    for(int32 I=-9;I<=9;++I)
    {
        const FVector P=Rail+East*(I*61.);
        Box(P+Up(.31),FVector(28.,4.,.68),Pearl);
        Box(P+Up(.67),FVector(27.6,3.61,.11),RGB(0x6A8D49));
        Palms(P+Up(.69),12.+3.*FMath::Sin(I*1.29));
        if(I%2==0) Palms(P+Up(.69)+East*8.,9.);
        Light(P-East*20.-North*8.,-North,9.3);
    }
    for(double X:{-2030.,-1300.})
    {
        const FVector Site=Flat(X,-660.);
        Building(Site,FVector(103.,35.,36.),2);
        Board(Site-North*18.42+Up(30.),-North,68.,6.,TEXT("AIRPORT HOTEL"),Ink,Pearl);
    }
}

void FCity::GrandPrix()
{
    const FColor Pearl=RGB(0xE8ECE8),Ink=RGB(0x2B4058),Red=RGB(0xEC563A),Teal=RGB(0x2BCBB8);
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    Slab(FVector(-1450.,431.,3.90),FVector(492.,90.,.18),RGB(0x59626A),EMat::Road);
    Stripe(FVector(-1760.,395.,4.017),FVector(-1660.,411.,4.017),19.,RGB(0x515961),EMat::Road);
    Stripe(FVector(-1220.,411.,4.017),FVector(-1140.,337.,4.017),19.,RGB(0x515961),EMat::Road);
    Stripe(FVector(-1664.,397.,4.013),FVector(-1225.,397.,4.013),.42,Pearl);
    Paint(FVector(-1655.,415.,4.021),East,TEXT("PIT"),4.48,Pearl);
    Solid(FVector(-1450.,393.,4.65),FVector(372.,.8,1.38),Pearl);
    for(int32 I=0;I<12;++I)
    {
        const double X=-1626.+I*32.;
        const FColor Sponsor=I%2?Teal:Red;
        Solid(FVector(X,454.,11.),FVector(31.9,41.,14.),Pearl);
        Box(FVector(X,433.4,8.43),FVector(26.,.34,8.92),Ink);
        Box(FVector(X,433.45,15.),FVector(30.,.42,4.),Sponsor);
        Box(FVector(X,454.,18.17),FVector(32.,44.,.95),Ink);
        Box(FVector(X,429.,11.8),FVector(31.5,9.4,.47),Ink,EMat::Matte,East,true);
        const FString Number=FString::Printf(TEXT("BOX  %02d"),I+1);
        Text(FVector(X,433.11,15.),-South,*Number,2.1,Pearl,EMat::Matte);
        Box(FVector(X,392.48,4.68),FVector(31.,.17,1.06),Sponsor);
        Text(FVector(X,392.31,4.7),-South,TEXT("OVERDRIVE"),.61,Pearl,EMat::Matte);
        for(double S:{-1.,1.})
            Stripe(FVector(X+S*6.,419.,4.016),FVector(X+S*6.,432.,4.016),.24,Pearl);
    }

    // Sloped grandstand with coloured seat blocks and a cantilevered roof.
    for(int32 I=0;I<5;++I)
    {
        const double X=-1580.+I*68.;
        for(int32 J=0;J<10;++J)
        {
            const double H=2.4+J*.82,Y=332.-J*2.54;
            Box(FVector(X,Y,3.91+H*.5),FVector(66.,2.55,H),Ink);
            for(double S:{-1.,1.})
                Box(FVector(X+S*16.,Y,4.+H),FVector(30.,2.35,.42),(I+J/3)%2 ? Red:Pearl);
        }
        D.Wall(FVector(X,320.,7.55),FVector(66.,26.,7.2),East,false);
        Solid(FVector(X-32.,307.,13.7),FVector(1.1,1.1,19.6),Pearl);
        Solid(FVector(X+32.,307.,13.7),FVector(1.1,1.1,19.6),Pearl);
        Pole(FVector(X,305.,16.),FVector(X,330.,23.),.48,.48,Pearl,5);
        Box(FVector(X,317.,23.8),FVector(67.5,33.,.86),Ink,EMat::Matte,East,true);
        Board(FVector(X,333.85,23.7),South,67.,3.2,I%2?TEXT("PORT AURORA"):TEXT("GRAND PRIX"),Ink,Teal);
    }

    for(double Y:{350.,389.})
        Solid(FVector(-1480.,Y,9.04),FVector(1.1,1.1,10.4),Ink);
    Box(FVector(-1480.,369.5,14.),FVector(2.,40.,2.),Ink,EMat::Matte,East,true);
    Board(FVector(-1481.2,369.5,14.),-East,38.7,3.6,TEXT("CLUB AURORA"),Ink,Pearl);
    for(int32 I=0;I<8;++I)
        Box(FVector(-1481.2,361.5+I*2.28,11.8),FVector(.45,.91,.91),Teal,EMat::Lamp);
}
}
