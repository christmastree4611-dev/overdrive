#include "IslandBelvederePrivate.h"

namespace OD::Aurora::Belvedere
{
namespace
{
struct FMuseum
{
    FDowns& V;
    FCity& City;
    FIslandData& Land;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FVector Hall=FVector(6240.,-206.,79.166);
    const FColor Tin=RGB(0xC4C8C4),Green=RGB(0x08493C),Light=RGB(0xFBEBBE),Gold=RGB(0xE3B363);
    const FColor Pine=RGB(0x0B302C),Ink=RGB(0x15242A),Cream=RGB(0xF5E6D2),Pearl=RGB(0xDDC19D);
    const FColor Copper=RGB(0xB77745),Coral=RGB(0xB73724),Velvet=RGB(0x7A2421),Glass=RGB(0x438499);
    const FColor Charcoal=RGB(0x192225),Jet=RGB(0x346991),Moss=RGB(0x517143);

    void RecordBoard()
    {
        const FVector C=Hall+South*14.46+Up(5.97),Out=-South;
        const FVector Across=-Right(Out);
        City.Solid(C,FVector(23.43,.84,9.91),Pine,EMat::Matte,East,false);
        City.Box(C+Out*.441,FVector(22.71,.12,9.32),Gold,EMat::Metal);
        City.Box(C+Out*.512,FVector(22.34,.14,8.96),Ink,EMat::Matte);
        City.Text(C+Out*.61+Up(3.29),Out,TEXT("CROSSWIND  RECORDS"),1.117,Light);
        for(double S:{-1.,1.})
        {
            City.Box(C+East*(S*11.44)+Out*.47,FVector(.49,.68,11.25),Tin,EMat::Metal);
            City.Box(C+East*(S*11.44)+Out*.91,FVector(.16,.21,10.79),Light,EMat::Lamp);
            City.Box(C+East*(S*11.44)+Up(5.7),FVector(.61,.94,.73),Copper,EMat::Metal);
        }
        if(!City.Owner) return;
        // The same seven-segment layout drives the twin speed traps. This
        // third screen stays on personal records when the live traps clear.
        for(int32 J=0;J<2;++J)
        {
            const FVector Row=C+Out*.628+Up(1.13-2.74*J);
            City.Text(Row-Across*6.06,Out,J?TEXT("WEST"):TEXT("EAST"),1.58,Light);
            City.Text(Row+Across*8.46,Out,TEXT("KMH"),.836,Gold);
            City.Detail=22;
            City.PropKey=2;
            for(int32 Digit=0;Digit<4;++Digit)
            {
                const FVector Mid=Row+Across*(2.02+2.06*(Digit-1.5));
                constexpr double DX[]={0.,1.,1.,0.,-1.,-1.,0.};
                constexpr double DZ[]={1.43,.715,-.715,-1.43,-.715,.715,0.};
                for(int32 K=0;K<7;++K)
                {
                    const bool Bar=K==0||K==3||K==6;
                    const FVector P=Mid+Across*(DX[K]*.735)+Up(DZ[K]*.735);
                    const FVector W=Across*(Bar?.624:.109),H=Up(Bar?.096:.404);
                    City.Quad(P-W-H,P-W+H,P+W+H,P+W-H,Digit==3&&K<6?V.Mint:Ink,EMat::Lamp);
                }
            }
            City.Detail=0;
            City.PropKey=0;
        }
    }

    void Cord(FVector Start,FVector End,int32 Bays)
    {
        FVector Last=Start;
        for(int32 I=0;I<=Bays;++I)
        {
            const FVector Foot=FMath::Lerp(Start,End,double(I)/Bays);
            City.Pole(Foot,Foot+Up(.108),.207,.079,Gold,8,EMat::Metal);
            City.Pole(Foot+Up(.091),Foot+Up(.947),.046,.032,Gold,6,EMat::Metal);
            City.Pole(Foot+Up(.93),Foot+Up(1.06),.072,.061,Tin,7,EMat::Metal);
            if(I)
                for(int32 K=0;K<7;++K)
                {
                    const auto Rope=[&](double T){return FMath::Lerp(Last,Foot,T)+Up(.947-.82*T*(1.-T));};
                    City.Pole(Rope(K/7.),Rope((K+1)/7.),.042,.042,Velvet,5);
                }
            Last=Foot;
        }
    }

    void Streamliner()
    {
        const FVector Platform=Hall+South*3.66,Base=Platform+Up(.43);
        City.Solid(Platform+Up(.18),FVector(15.46,6.1,.43),Pine);
        City.Box(Platform+Up(.394),FVector(15.87,6.42,.114),Tin,EMat::Metal);
        Land.Wall(Platform+Up(.92),FVector(14.9,5.81,2.11),East,false);
        for(double S:{-1.,1.})
        {
            Cord(Platform+South*(S*3.36)-East*7.94,Platform+South*(S*3.36)+East*7.94,6);
            Cord(Platform+East*(S*7.94)-South*3.36,Platform+East*(S*7.94)+South*3.36,3);
            City.Box(Platform+Up(.318)+South*(S*3.12),FVector(15.46,.14,.067),Light,EMat::Lamp);
        }
        // Original 1930s land-speed special. Vary the radii and the
        // waterline from nose to tail for a continuously tapered shell.
        struct FStation { double X,Y,Z,H; };
        constexpr FStation Shape[]={
            {-5.74,.034,.67,.041},{-5.53,.43,.69,.209},{-5.06,.786,.724,.42},
            {-4.43,.951,.77,.541},{-3.63,1.02,.814,.622},{-2.31,1.04,.891,.72},
            {-1.31,1.06,.925,.768},{-.46,1.02,.918,.726},{1.1,.949,.901,.68},
            {2.28,.853,.826,.615},{3.48,.811,.79,.541},{4.78,.624,.776,.389},
            {5.88,.297,.812,.184},{6.49,.02,.853,.031}
        };
        const auto Hull=[&](const FStation& Station,int32 I)
        {
            const double Angle=I*PI/12.;
            return Base+FVector(Station.X,FMath::Cos(Angle)*Station.Y,Station.Z+FMath::Sin(Angle)*Station.H);
        };
        for(int32 J=1;J<int32(UE_ARRAY_COUNT(Shape));++J)
            for(int32 K=0;K<24;++K)
            {
                const FColor Hue=K==1||K==10?Gold:K>11?Pine:Green;
                City.Quad(Hull(Shape[J-1],K),Hull(Shape[J-1],K+1),Hull(Shape[J],K+1),Hull(Shape[J],K),Hue,EMat::Gloss);
            }
        for(double D:{-1.,1.})
        {
            const FVector Out=South*D;
            // Split windscreen and twin anti-yaw fins.
            const FVector A=Base+Out*.563+Up(1.16);
            const FVector B=A+East*.64+Up(.826)-Out*.191;
            const FVector C=B+East*.98-Up(.081),Tail=A+East*2.51-Up(.177);
            City.Quad(A,B,C,Tail,Glass,EMat::Glass);
            City.Pole(A,B,.059,.046,Tin,6,EMat::Metal);
            City.Pole(B,C,.043,.035,Tin,6,EMat::Metal);
            City.Pole(C,Tail,.048,.083,Green,5,EMat::Metal);
            City.Pole(B,B-Out*.383,.042,.049,Tin,5,EMat::Metal);
            City.Quad(A,A-Out*.571,B-Out*.383,B,Glass,EMat::Glass);
            City.Quad(C,C-Out*.383,Tail-Out*.571,Tail,Green,EMat::Gloss);
            City.Quad(B,B-Out*.383,C-Out*.383,C,Cream,EMat::Gloss);
            const FVector Root=Base+Out*.514+East*3.46+Up(1.04);
            const FVector Tip=Root+East*1.73+Up(1.27);
            City.Quad(Root,Tip,Tip+East*.53,Root+East*2.45-Up(.24),Green,EMat::Gloss);
            City.Pole(Tip,Tip+East*.53,.078,.078,Gold,6,EMat::Metal);
            const FVector Disk=Base+Out*1.048-East*1.81+Up(.929);
            City.Pole(Disk,Disk+Out*.047,.452,.001,Cream,24);
            City.Text(Disk+Out*.073,Out,TEXT("31"),.453,Ink,EMat::Matte);
            for(int32 K=0;K<6;++K)
            {
                const FVector Exhaust=Base+Out*(.866+.022*K)-East*(3.83-.199*K)+Up(1.03);
                City.Pole(Exhaust,Exhaust+Out*.286+East*.321,.081,.076,Copper,7,EMat::Metal);
                City.Pole(Exhaust+Out*.286+East*.321,Exhaust+Out*.291+East*.332,.062,.002,Ink,7);
            }
            for(double Axle:{-3.52,3.57})
            {
                const FVector W=Base+East*Axle+Out*.912+Up(.61);
                City.Pole(W-Out*.212,W+Out*.31,.61,.61,Charcoal,24,EMat::Rubber);
                City.Pole(W+Out*.31,W+Out*.39,.608,.51,Charcoal,24,EMat::Rubber);
                City.Pole(W+Out*.39,W+Out*.431,.512,.427,Tin,24,EMat::Metal);
                City.Pole(W+Out*.431,W+Out*.526,.427,.001,Green,24,EMat::Gloss);
                City.Pole(W+Out*.51,W+Out*.616,.152,.076,Gold,14,EMat::Metal);
                for(int32 I=0;I<13;++I)
                {
                    const auto Arc=[&](int32 K)
                    {
                        return W+East*(.792*FMath::Cos(K*PI/13.))+Up(.719*FMath::Sin(K*PI/13.));
                    };
                    const FVector L=Arc(I),R=Arc(I+1);
                    City.Quad(L-Out*.361,L+Out*.436,R+Out*.436,R-Out*.361,Green,EMat::Gloss);
                    City.Pole(L+Out*.437,R+Out*.437,.049,.049,Gold,5,EMat::Metal);
                }
            }
        }
        const FVector Plaque=Platform-South*3.83+East*5.61;
        City.Box(Plaque+Up(.43),FVector(.103,.107,.92),Pine);
        City.Board(Plaque+Up(1.1),-South,3.66,.69,TEXT("AURORA  31"),Green,Light);
        const FVector Record=Platform-South*3.83-East*5.61;
        City.Box(Record+Up(.43),FVector(.103,.107,.92),Pine);
        City.Board(Record+Up(1.1),-South,3.66,.69,TEXT("3 KM  AVERAGE"),Green,Gold);
    }

    void Portico()
    {
        City.Slab(Hall-Up(.184),FVector(103.,49.,.368),Pearl);
        City.Slab(Hall-Up(.097),FVector(82.11,36.6,.21),Cream);
        for(double D:{-1.,1.})
        {
            const FVector Back=South*D,Side=East*D;
            const FVector Edge=Hall+Back*18.19;
            for(double S:{-1.,1.})
            {
                const FVector Wing=Edge+East*(24.36*S);
                City.Solid(Wing+Up(1.12),FVector(33.28,.72,2.42),Green,EMat::Matte,East,false);
                City.Solid(Wing+Up(5.96),FVector(33.28,.41,7.54),Glass,EMat::Glass,East,false);
                for(int32 J=0;J<9;++J)
                {
                    const FVector Pillar=Wing+East*((J-4)*3.94);
                    City.Box(Pillar+Up(5.87),FVector(.31,.88,7.39),Tin,EMat::Metal);
                }
                City.Box(Wing+Up(2.31),FVector(33.36,.84,.24),Gold,EMat::Metal);
                City.Box(Wing+Up(7.88),FVector(33.36,.79,.31),Pine);
                const FVector Leg=Edge+East*(7.73*S);
                City.bMasonry=true;
                City.Solid(Leg+Up(5.06),FVector(1.86,2.04,10.27),Cream,EMat::Matte,East,false);
                City.bMasonry=false;
                City.Box(Leg+Up(1.41),FVector(2.41,2.56,2.97),Pine);
                City.Box(Leg+Back*1.12+Up(6.25),FVector(.337,.214,6.76),Gold,EMat::Metal);
                City.Box(Leg+Back*1.24+Up(6.14),FVector(.094,.087,5.91),Light,EMat::Lamp);
            }
            City.Box(Edge+Up(8.2),FVector(15.82,2.29,3.54),Green,EMat::Matte,East,true);
            City.Box(Edge+Up(6.41),FVector(15.99,2.4,.22),Gold,EMat::Metal,East,true);
            City.Text(Edge+Back*1.17+Up(8.17),Back,TEXT("THE  RECORD  HALL"),1.014,Light);
            City.Text(Edge-Back*1.17+Up(8.04),-Back,TEXT("BELVEDERE"),1.27,Light);
            City.Box(Edge+Up(10.32),FVector(84.,2.09,1.21),Pine,EMat::Matte,East,true);
            City.Box(Edge+Up(11.03),FVector(84.38,2.42,.34),Copper,EMat::Metal,East,true);
            City.Box(Edge+Up(9.72),FVector(84.41,2.21,.179),Light,EMat::Lamp,East,true);
            // Winged enamel roundel over the entry.
            const FVector Crest=Edge+Back*1.36+Up(14.38);
            City.Pole(Crest,Crest+Back*.19,3.33,3.37,Gold,32,EMat::Metal);
            City.Pole(Crest+Back*.19,Crest+Back*.23,3.11,.012,Green,28);
            City.Text(Crest+Back*.26,Back,TEXT("31"),2.54,Light);
            for(double S:{-1.,1.})
                for(int32 K=0;K<3;++K)
                {
                    const double Span=5.43+K*1.74;
                    City.Box(Crest+East*(S*(2.79+Span*.5))+Up((K-1)*.82),FVector(Span,.36,.57),Gold,EMat::Metal);
                }
            const FVector Wall=Hall+Side*40.88;
            City.bMasonry=true;
            City.Solid(Wall+Up(4.88),FVector(.83,36.94,10.12),Pearl,EMat::Matte,East,false);
            City.bMasonry=false;
            City.Box(Wall+Up(10.18),FVector(2.01,38.22,.72),Pine);
            City.Box(Wall+Up(10.71),FVector(2.46,38.34,.42),Copper,EMat::Metal);
            City.Solid(Hall+Side*28.93+Up(10.31),FVector(24.67,37.97,.811),Cream);
            for(int32 J=-2;J<=2;++J)
            {
                const FVector Beam=Hall+Side*16.53+South*(J*8.91);
                City.Solid(Beam+Up(4.88),FVector(.83,.84,9.95),Pine,EMat::Matte,East,false);
                City.Box(Beam+Up(1.3),FVector(1.19,1.24,2.68),Copper,EMat::Metal);
                City.Box(Beam+Up(8.83),FVector(1.28,1.26,1.1),Gold,EMat::Metal);
                City.Pole(Beam+Up(9.57),Beam+Side*22.41+Up(9.58),.23,.18,Green);
                City.Box(Beam+Side*11.11+Up(9.24),FVector(6.16,.38,.28),Light,EMat::Lamp,East,true);
            }
            City.Box(Edge+Back*3.61+Up(6.21),FVector(16.91,6.24,.39),Copper,EMat::Metal,East,true);
            City.Box(Edge+Back*6.67+Up(6.03),FVector(16.91,.41,.186),Light,EMat::Lamp,East,true);
            City.Box(Edge+Back*3.62+Up(5.94),FVector(12.27,.69,.112),Light,EMat::Lamp,East,true);
            if(City.Owner)
            {
                Land.StreetLight(Edge+Back*2.11+Up(5.68),Light,567.f,16.f);
                Land.StreetLight(Hall+Side*26.02+Up(8.9),Light,1182.f,26.f,INDEX_NONE,true);
                Land.StreetLight(Hall+Side*4.87+Up(8.54),Cream,1269.f,24.f,INDEX_NONE,true);
            }
        }
        const auto Rib=[&](int32 I)
        {
            const double T=I*PI/22.;
            return Hall+East*(16.77*FMath::Cos(T))+Up(10.72+7.43*FMath::Sin(T));
        };
        for(int32 I=0;I<22;++I)
        {
            const FVector A=Rib(I),B=Rib(I+1),E=South*18.97;
            const FColor Hue=I%4==0?Copper:Glass;
            City.Quad(A+E,B+E,B-E,A-E,Hue,EMat::Metal);
            City.Quad(A-E-Up(.21),B-E-Up(.21),B+E-Up(.21),A+E-Up(.21),I%4==0?Pine:Cream);
            City.Pole(A+E,A-E,.179,.179,Pine);
            for(double S:{-1.,1.})
            {
                const FVector L=A+E*S,Q=B+E*S;
                City.Quad(L,Q,FVector(Q.X,Q.Y,Hall.Z+10.59),FVector(L.X,L.Y,Hall.Z+10.59),Glass,EMat::Glass);
                City.Pole(L,Q,.261,.261,Gold,6,EMat::Metal);
            }
            for(int32 J=-2;J<=2;++J)
            {
                const FVector Shift=South*(J*8.92)-Up(.31);
                City.Pole(A+Shift,B+Shift,.179,.179,Copper,5);
            }
        }
        for(double X:{-8.,8.})
        {
            City.Pole(Hall+East*X+Up(15.94)+South*17.32,Hall+East*X+Up(15.94)-South*17.32,.113,.113,Light,6,EMat::Lamp);
            for(int32 J=-3;J<=3;++J)
            {
                const FVector Lamp=Hall+East*X+South*(4.74*J)+Up(11.36);
                City.Pole(Lamp,Lamp+Up(4.63),.036,.039,Pine,5);
                City.Pole(Lamp+Up(.46),Lamp,.17,.774,Green,12);
                City.Pole(Lamp,Lamp-Up(.124),.766,.01,Light,12,EMat::Lamp);
            }
        }
    }

    void Galleries()
    {
        // On one side, the old timing trophies. Across the hall a
        // suspended radial engine sits within its original propeller ring.
        for(double S:{-1.,1.})
        {
            const FVector Out=East*S,Platform=Hall+Out*28.;
            City.Solid(Platform+Up(.42),FVector(8.46,16.92,.841),Green);
            City.Box(Platform+Up(.854),FVector(8.59,17.04,.081),Gold,EMat::Metal);
            Land.Wall(Platform+Up(.86),FVector(8.46,16.99,1.93),East,false);
            City.Board(Hall+Out*40.14+Up(6.74),-Out,26.,3.3,S<0.?TEXT("THE  TROPHY  ROOM"):TEXT("AIR  AND  SPEED"),Pine,Light);
            if(S<0.)
            {
                for(int32 J=-2;J<=2;++J)
                {
                    const double Height=J?2.81-.55*FMath::Abs(J):3.68;
                    const FVector P=Platform+South*(J*3.23)+Up(.91);
                    const FColor Metal=J%2?Tin:Gold;
                    City.Box(P+Up(.117),FVector(1.67,1.67,.244),Ink);
                    City.Pole(P+Up(.19),P+Up(.46),.71,.461,Metal,12,EMat::Metal);
                    City.Pole(P+Up(.46),P+Up(Height*.49),.253,.112,Metal,12,EMat::Metal);
                    City.Pole(P+Up(Height*.49),P+Up(Height*.69),.12,.79,Metal,16,EMat::Metal);
                    City.Pole(P+Up(Height*.69),P+Up(Height),.79,1.01,Metal,16,EMat::Metal);
                    City.Pole(P+Up(Height),P+Up(Height-.161),1.01,.888,Metal,16,EMat::Metal);
                    for(double D:{-1.,1.})
                        for(int32 K=0;K<10;++K)
                        {
                            const auto Handle=[&](int32 L)
                            {
                                const double T=PI*L/10.;
                                return P+South*(D*(.744+.512*FMath::Sin(T)))+Up(Height*(.77+.17*FMath::Cos(T)));
                            };
                            City.Pole(Handle(K),Handle(K+1),.066,.066,Metal,5,EMat::Metal);
                        }
                    City.Text(P+East*.855+Up(.12),East,*FString::FromInt(1934+J),.131,Light);
                }
                continue;
            }
            const FVector Hub=Platform+Up(4.71);
            for(int32 J=0;J<9;++J)
            {
                const double T=2.*PI*J/9.;
                const FVector Radius=South*FMath::Cos(T)+Up(FMath::Sin(T));
                City.Pole(Hub,Hub+Radius*1.84,.341,.46,Ink,8,EMat::Metal);
                for(int32 K=0;K<7;++K)
                {
                    const FVector Start=Hub+Radius*(.82+.148*K);
                    City.Pole(Start,Start+Radius*.073,.502,.502,Tin,10,EMat::Metal);
                }
                City.Pole(Hub+Radius*1.8,Hub+Radius*2.,.471,.111,Copper,8,EMat::Metal);
                City.Pole(Hub+Radius*1.97+East*.17,Hub+East*.73,.116,.132,Gold);
            }
            City.Pole(Hub+East,Hub-East*1.24,.74,.68,Green,16,EMat::Metal);
            City.Pole(Hub-East*1.23,Hub-East*1.82,.674,.01,Coral,16,EMat::Gloss);
            for(int32 J=0;J<3;++J)
            {
                const double T=2.*PI*J/3.+.18;
                const FVector R=South*FMath::Cos(T)+Up(FMath::Sin(T));
                const FVector Root=Hub-East*.922,Edge=South*FMath::Sin(T)-Up(FMath::Cos(T));
                const FVector Tip=Root+R*3.51;
                City.Quad(Root-Edge*.129,Tip-Edge*.164,Tip+Edge*.176,Root+Edge*.24,Pine,EMat::Metal);
                City.Quad(Tip-Edge*.164,Tip+Edge*.176,Tip+Edge*.103+R*.31,Tip-Edge*.08+R*.31,Gold);
            }
            for(double D:{-1.,1.})
                City.Pole(Platform+South*(D*1.4)+Up(.9),Hub,.173,.14,Green);
        }
        for(double D:{-1.,1.})
        {
            const FVector P=Hall+East*(D*46.);
            City.Solid(P+Up(4.81),FVector(4.71,36.,9.83),Green);
            City.Box(P+Up(10.18),FVector(4.84,37.,1.01),Tin,EMat::Metal);
            City.Pole(P+Up(10.58),P+Up(24.81),.128,.081,Gold,7,EMat::Metal);
            City.Quad(P+Up(24.8),P+East*6.13+Up(24.48),P+East*6.13+Up(20.72),P+Up(21.06),D<0.?Coral:Green);
            const FVector Forecourt=Hall+East*(D*62.)-South*14.;
            City.Board(Forecourt+Up(3.12),-South,19.,2.89,TEXT("MOTOR  MUSEUM"),Pine,Light);
            for(double S:{-1.,1.})
                City.Solid(Forecourt+East*(S*8.67)+Up(1.93),FVector(.28,.31,4.51),Copper);
            for(int32 J=0;J<7;++J)
            {
                const FVector Line=Hall+East*(D*(50.61+3.87*J))-South*29.49-Up(.117);
                City.Stripe(Line,Line-South*10.31,.179,Cream);
                City.Stripe(Line,Line+East*(D*1.31),.192,Cream);
            }
            for(int32 J=0;J<4;++J)
            {
                const FVector Base=Hall+East*(D*(27.8+J*5.8))-South*22.31;
                City.Solid(Base+Up(.45),FVector(3.22,1.56,.92),Pine);
                City.Box(Base+Up(1.11),FVector(3.13,1.42,.6),Moss);
                City.Box(Base+Up(1.422),FVector(2.97,1.31,.194),Coral);
            }
        }
    }
};
}

void Museum(FDowns& V)
{
    FMuseum Exhibit{V,V.City,V.Land};
    Exhibit.Portico();
    Exhibit.Streamliner();
    Exhibit.RecordBoard();
    Exhibit.Galleries();
}
}
