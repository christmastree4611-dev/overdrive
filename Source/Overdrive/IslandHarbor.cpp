#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::Terminal()
{
    const FColor Concrete=RGB(0x868D90), Steel=RGB(0x465361), White=RGB(0xE3E1D8);
    const FColor Safety=RGB(0xFFAF3B), Orange=RGB(0xED5535);
    const FColor Boxes[]={
        RGB(0x276187),RGB(0xD8442B),RGB(0x1B766F),RGB(0xF4972C),
        RGB(0x63465D),RGB(0xB2C8C4),RGB(0x415E70),RGB(0xDB6754)
    };
    Slab(FVector(2854.,32.,3.89),FVector(459.,1180.,.155),Concrete);
    Box(FVector(3082.,32.,-.6),FVector(7.,1180.,9.12),Steel);
    Stripe(Flat(3078.,-550.),Flat(3078.,616.),.49,Safety);
    for(double Y=-538.;Y<=610.;Y+=16.)
    {
        if(FMath::Abs(Y-201.)<17.||FMath::Abs(Y-550.)<17.) continue; // Northstar boarding ramps
        const FVector P=Flat(3082.,Y);
        Pole(P,P+Up(1.2),.50,.62,Steel,8);
        Pole(P+Up(1.2),P+Up(1.48),.78,.77,Safety,8);
        D.Wall(P+Up(.62),FVector(1.,1.,1.38),FVector::ForwardVector,false);
    }

    FRandomStream Loads(302392);
    static const TCHAR* Labels[]={TEXT("NORTH"),TEXT("SEA"),TEXT("MKO"),TEXT("OD"),TEXT("PACIFIC")};
    const auto Container=[&](FVector P,FVector F)
    {
        const FColor Color=Boxes[Loads.RandRange(0,UE_ARRAY_COUNT(Boxes)-1)];
        const FVector Side=Right(F);
        Solid(P+Up(1.31),FVector(12.,2.52,2.59),Color,EMat::Matte,F);
        Detail=1;
        for(double S:{1.,-1.})
        {
            const FVector Face=P+Side*(S*1.29)+Up(1.35);
            Box(Face+Up(1.13),FVector(12.,.09,.15),Shade(Color,.62),EMat::Matte,F);
            Box(Face-Up(1.22),FVector(12.,.09,.15),Shade(Color,.65),EMat::Matte,F);
            for(int32 I=-5;I<=5;++I)
            {
                const FVector A=Face+F*I;
                Quad(A-Up(1.14),A+F*.12-Up(1.14),A+F*.12+Up(1.1),A+Up(1.1),Shade(Color,.73));
            }
            Text(Face+Side*S*.10,Side*S,Labels[Loads.RandRange(0,UE_ARRAY_COUNT(Labels)-1)],.95,White,EMat::Matte);
        }
        Detail=0;
    };

    for(int32 Row=0;Row<8;++Row)
        for(int32 K=0;K<4;++K)
        {
            const FVector Stack=Flat(2755.+24.*K,-310.+Row*84.);
            if(Row==2&&K>=2) continue;
            const int32 Count=Loads.RandRange(1,4);
            for(int32 Level=0;Level<Count;++Level)
                Container(Stack+Up(Level*2.63),FVector::RightVector);
            if(K==2 || K==3)
                Container(Stack+FVector(4.,0.,0.),FVector::RightVector);
        }
    for(int32 Row=0;Row<5;++Row)
    {
        if(Row==2) continue; // keep the motorway access lane open
        const double Y=-403.+Row*197.;
        const FVector P=Flat(2655.,Y);
        Solid(P+Up(8.),FVector(41.,143.,16.),Shade(White,.88));
        Box(P+Up(16.4),FVector(44.,147.,.86),Steel);
        for(double Offset:{-46.,-20.,6.,32.,58.})
        {
            const FVector Gate=P+FVector(20.62,Offset,4.2);
            Box(Gate,FVector(.35,16.,8.4),Steel);
            Box(Gate+Up(4.5),FVector(.76,17.,.65),Orange);
            const FVector Loadout=Gate+FVector(3.8,-5.,-4.23);
            if(Open(Loadout,6.5,29))
            {
                Loose(Loadout,EProp::Crate);
                Loose(Loadout+FVector(0.,1.66,0.),EProp::Crate);
                Loose(Loadout+FVector(2.2,0.,0.),EProp::Drum);
            }
        }
        Board(P+FVector(20.85,0.,12.45),FVector::ForwardVector,52.,4.5,TEXT("EASTPORT"),Steel,RGB(0xD9DCCE));
    }

    // Gantry rails run parallel to the quay. Their spans are clear of the race line.
    for(double X:{3050.,3070.})
        Stripe(Flat(X,-550.),Flat(X,602.),.38,Steel);
    for(double Y:{-352.,32.,348.})
    {
        for(double X:{3050.,3070.})
        {
            for(double S:{-1.,1.})
            {
                const FVector Foot=Flat(X,Y+S*19.);
                Solid(Foot+Up(1.85),FVector(5.,13.,3.8),Steel);
                Solid(Foot+Up(17.5),FVector(3.5,4.6,31.5),Orange);
                Box(Foot+Up(7.),FVector(3.65,4.75,1.),White);
            }
            Pole(FVector(X,Y-18.,10.),FVector(X,Y+18.,31.),.64,.64,Orange,5);
            Pole(FVector(X,Y+18.,10.),FVector(X,Y-18.,31.),.64,.64,Orange,5);
        }
        for(double YSide:{Y-19.,Y+19.})
        {
            Box(FVector(3080.,YSide,37.),FVector(130.,4.,5.),Orange,EMat::Matte,FVector::ForwardVector,true);
            Box(FVector(3069.,YSide,52.),FVector(4.8,4.,32.),White);
            for(double FX:{3018.,3107.,3144.})
                Pole(FVector(FX,YSide,39.),FVector(3069.,YSide,67.),.3,.3,Steel,4);
            Pole(FVector(3129.,YSide,37.),FVector(3129.,YSide,21.),.13,.13,Steel,4);
        }
        Box(FVector(3129.,Y,21.),FVector(7.,42.,1.7),Safety,EMat::Matte,FVector::ForwardVector,true);
        Box(FVector(3069.,Y,67.),FVector(7.,43.,3.3),Orange,EMat::Matte,FVector::ForwardVector,true);
        Box(FVector(3040.,Y,36.),FVector(12.,41.,2.),White,EMat::Matte,FVector::ForwardVector,true);
        Board(FVector(3074.,Y-21.25,37.),-FVector::RightVector,32.,4.2,TEXT("AURORA"),Steel,White);
    }

    // Berthed freighter. Low side walls keep the bows visible while boating.
    const FVector Hull(3124.,31.,2.5);
    Solid(Hull,FVector(42.,171.,11.),Steel);
    Box(Hull-Up(1.2),FVector(42.4,171.5,1.4),Orange);
    Box(Hull+Up(5.15),FVector(43.,172.,.87),White);
    Solid(Hull+FVector(0.,60.,11.),FVector(33.,34.,12.),White);
    Box(Hull+FVector(0.,60.,17.5),FVector(38.,36.,4.),RGB(0x2D5866),EMat::Glass);
    Box(Hull+FVector(0.,60.,19.75),FVector(39.,37.,.7),White);
    for(double X:{3112.,3124.,3136.})
        for(int32 I=0;I<6;++I)
        {
            const double Y=-34.+I*13.;
            const int32 Tiers=Loads.RandRange(1,3);
            for(int32 J=0;J<Tiers;++J)
                Solid(FVector(X,Y,9.43+J*2.7),FVector(11.6,12.75,2.61),Boxes[Loads.RandRange(0,7)]);
        }
    Text(Hull+FVector(21.22,-50.,2.84),FVector::ForwardVector,TEXT("MERIDIAN"),2.4,White,EMat::Matte);
}
}
