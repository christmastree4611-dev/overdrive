#include "IslandWhitepine.h"

namespace OD::Aurora::Whitepine
{
namespace
{
struct FChalet
{
    double X,Y,W,D;
    int32 Floors;
    const TCHAR* Sign;
};

struct FVillage
{
    FCity& City;
    FIslandData& World;
    const FNetwork& Map;
    FRandomStream Rand{326713};
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Red=RGB(0xA93132),Evergreen=RGB(0x265441),Sky=RGB(0x22759D),Amber=RGB(0xFFD063);
    const FColor Pine=RGB(0x985137),Cedar=RGB(0x613729),Coal=RGB(0x1E273A),White=RGB(0xF2E4CA);
    const FColor Snow=RGB(0xE3F0FA),Shadow=RGB(0xB0CADA),Window=RGB(0x305165),Iron=RGB(0x49586A);
    explicit FVillage(FCity& In,const FNetwork& Network):City(In),World(In.D),Map(Network){}

    void Gable(FVector Base,double W,double D,double Rise,FColor Timber,bool Contact=true)
    {
        const FVector Ridge=Base+Up(Rise);
        for(double S:{-1.,1.})
        {
            const FVector Side=East*S,Face=South*S;
            const FVector Eave=Base+Side*W;
            const FVector A=Ridge-Face*D,B=Ridge+Face*D,C=Eave+Face*D,E=Eave-Face*D;
            City.Quad(A,B,C,E,Timber);
            City.Quad(A+Up(.43),E+Up(.43),C+Up(.43),B+Up(.43),S>0.?Snow:Shadow);
            City.Quad(C,E,E+Up(.43),C+Up(.43),Snow);
            if(Contact) World.Floor(A+Up(.43),B+Up(.43),C+Up(.43),E+Up(.43));
            const FVector Apex=Ridge+Face*(D-1.21);
            City.Tri(Base+Face*(D-1.21)+Side*W,Base+Face*(D-1.21)-Side*W,Apex,Timber);
            City.Pole(C-Up(.23),E-Up(.23),.17,.17,Coal,5);
            for(double K:{-1.,1.})
            {
                const FVector R=Ridge+Face*(D*K),T=Eave+Face*(D*K);
                City.Quad(T,R,R+Up(.43),T+Up(.43),Snow);
                City.Pole(R-Up(.22),T-Up(.22),.29,.29,Cedar,5);
            }
        }
    }

    void Pane(FVector P,FVector Face,double Width,double Height,FColor Hue,int32 Style)
    {
        const FVector Across=Right(Face);
        City.Box(P+Up(Height*.5),FVector(Width+.34,.32,Height+.31),Cedar,EMat::Matte,Across);
        const FVector Corner=P-Across*(Width*.5)+Face*.18;
        City.ShopGlass(Corner,Corner+Across*Width,Height,Window,Style);
        if(Rand.FRand()>.42f)
        {
            City.Detail=3;
            const FVector A=Corner+Face*.038,B=A+Across*Width;
            City.Quad(A,B,B+Up(Height),A+Up(Height),Shade(Amber,Rand.FRandRange(.39f,.88f)),EMat::Lamp);
            City.Detail=1;
        }
        City.Box(P+Face*.26+Up(Height*.5),FVector(.12,.13,Height+.22),White,EMat::Matte,Across);
        City.Box(P+Face*.26+Up(Height*.65),FVector(Width+.06,.13,.13),White,EMat::Matte,Across);
        City.Box(P+Face*.22-Up(.15),FVector(Width+.82,.61,.24),Snow,EMat::Matte,Across);
        if(Width<3.)
            for(double K:{-1.,1.})
                City.Box(P+Across*(K*(Width*.5+.46))+Up(Height*.46),FVector(.54,.28,Height*.97),Hue,EMat::Matte,Across);
    }

    void Lodge(FChalet Plot,int32 Index)
    {
        const FVector Base(Plot.X,Plot.Y,ValleyZ+.14);
        const FVector Face=Plot.Y< -3370.?South:-South,Across=-Right(Face);
        const FColor Colors[]={Red,Evergreen,Sky,RGB(0xA56434),RGB(0x674659)};
        const FColor Hue=Colors[Index%5];
        const double H=4.65+3.7*(Plot.Floors-1),Rise=FMath::Min(8.3,Plot.W*.29);
        const FVector Roof=Base+Up(H);
        const FVector Front=Base+Face*(Plot.D*.5+.14);
        City.bMasonry=true;
        City.Solid(Base+Up(1.49),FVector(Plot.W,Plot.D,6.26),Index%2?White:RGB(0xD4C3A9));
        City.bMasonry=false;
        City.Solid(Base+Up((H+4.6)*.5),FVector(Plot.W+.24,Plot.D+.24,H-4.6),Index%4?White:Pine);
        Gable(Roof,Plot.W*.5+1.39,Plot.D*.5+1.84,Rise,Index%3?Pine:Hue);
        const FVector Flue=Roof+East*(Plot.W*.25)-Face*(Plot.D*.21);
        City.Box(Flue+Up(Rise*.56),FVector(1.48,1.69,Rise*.89),Iron);
        City.Box(Flue+Up(Rise),FVector(1.92,2.09,.52),White);
        City.Box(Flue+Up(Rise+.31),FVector(.84,.91,.22),Coal);
        City.Box(Front+Up(4.74),FVector(Plot.W+1.7,3.29,.36),Cedar,EMat::Matte,East,true);
        City.Box(Front+Up(4.98),FVector(Plot.W+1.8,3.47,.19),Snow);
        City.Detail=1;
        const int32 Bays=FMath::Max(3,FMath::RoundToInt(Plot.W/5.4));
        const double Bay=(Plot.W-1.1)/Bays;
        for(int32 I=0;I<=Bays;++I)
        {
            const FVector Anchor=Front+Across*((I-Bays*.5)*Bay);
            City.Box(Anchor+Up(H*.5),FVector(.26,.44,H),Cedar);
            City.Pole(Anchor+Up(H-.89),Anchor+Up(H-.13)+Face*1.24,.147,.111,Pine,5);
            if(I==Bays) continue;
            const FVector Q=Anchor+Across*(Bay*.5);
            if(I==Bays/2)
            {
                City.Solid(Q+Up(1.63),FVector(2.56,.54,3.34),Hue);
                City.Box(Q+Face*.29+Up(2.02),FVector(2.13,.14,1.73),Window,EMat::Glass);
                City.Box(Q+Face*.4+Up(1.68),FVector(.11,.09,3.25),Cedar);
                City.Box(Q+Face*.52+Up(1.08),FVector(.64,.13,.092),Amber,EMat::Metal);
            }
            else Pane(Q+Up(.68),Face,Bay*.68,2.38,Hue,Index+I);
            for(int32 Level=1;Level<Plot.Floors;++Level)
                Pane(Q+Up(5.61+(Level-1)*3.7),Face,2.26,1.83,Hue,Level+I);
        }
        for(int32 Level=1;Level<Plot.Floors;++Level)
        {
            const FVector Rail=Front+Up(4.86+(Level-1)*3.7)+Face*1.39;
            City.Box(Rail-Face*.69,FVector(Plot.W+.27,1.72,.21),Pine,EMat::Matte,East,true);
            City.Box(Rail+Up(.99),FVector(Plot.W,.24,.22),Hue);
            City.Box(Rail+Up(1.15),FVector(Plot.W+.12,.31,.14),Snow);
            for(int32 K=0;K<2*Bays;++K)
            {
                const FVector Post=Rail+East*((K-Bays+.5)*Plot.W/(2.*Bays));
                City.Box(Post+Up(.51),FVector(.18,.18,1.03),Cedar);
                if(K%2==0)
                    City.Pole(Post+Up(.09),Post+Up(.96)+East*(Bay*.5),.095,.089,Cedar,4);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector Side=East*S,End=Base+Side*(Plot.W*.5+.14);
            City.Box(End+Up(4.48),FVector(.48,Plot.D+.18,.34),Cedar);
            for(int32 J=0;J<Plot.Floors;++J)
            {
                const FVector P=End+Up(J?5.61+(J-1)*3.7:.92);
                for(int32 K=-1;K<=1;++K) Pane(P+South*(K*5.12),Side,2.29,1.79,Hue,J+K+2);
            }
            const FVector Light=Front+East*((Plot.W*.5-.66)*S)+Up(3.46)+Face*.59;
            City.Box(Light,FVector(.49,.47,.75),Amber,EMat::Lamp);
            City.Box(Light+Up(.44),FVector(.72,.61,.16),Coal);
        }
        City.Board(Front+Face*1.74+Up(4.17),Face,FMath::Min(Plot.W*.79,16.2),1.54,Plot.Sign,Hue,White);
        const FVector Peak=Front+Up(H+Rise*.29)+Face*.91;
        City.Box(Peak,FVector(3.51,.21,1.67),Window,EMat::Glass);
        City.Box(Peak+Face*.19,FVector(.22,.16,1.73),White);
        City.Box(Peak+Face*.19,FVector(3.57,.16,.18),White);
        City.Pole(Peak-Up(Rise*.27),Peak+Up(Rise*.66),.19,.19,Cedar,5);
        if(Index%3==0&&City.Owner)
            World.StreetLight(Front+Face*2.58+Up(4.54),Amber,164.f,15.5f);
        City.Detail=0;
    }

    void BellTower()
    {
        const FVector P(-3823.,-3413.,ValleyZ+.14);
        const FVector Clock=P+Up(28.41);
        const FVector Hall=P-South*20.63;
        City.bMasonry=true;
        City.Solid(P+Up(15.42),FVector(15.,15.,34.2),White);
        City.Solid(Hall+Up(4.51),FVector(25.28,27.,12.1),White);
        City.bMasonry=false;
        Gable(Hall+Up(10.46),14.35,14.77,8.14,Evergreen);
        City.Solid(P+Up(22.6),FVector(16.36,16.36,.79),Coal);
        City.Box(P+Up(23.08),FVector(16.41,16.41,.26),Snow);
        City.Box(P+Up(33.19),FVector(16.94,16.94,1.64),Cedar);
        City.Box(P+Up(34.1),FVector(17.64,17.64,.31),Snow);
        for(int32 I=0;I<4;++I)
        {
            const FVector F=Az(I*.5*PI),R=Right(F);
            const FVector Edge=P+F*7.54,C=Clock+F*7.63;
            for(double S:{-1.,1.})
            {
                City.Box(Edge+R*(S*7.24)+Up(16.46),FVector(.72,.88,33.),Pine);
                City.Box(Edge+R*(S*6.48)+Up(15.12),FVector(.22,.26,27.),Cedar);
                City.Box(Edge+R*(S*3.57)+Up(15.75),FVector(2.11,.42,8.85),Window,EMat::Glass,R);
                City.Box(Edge+R*(S*3.57)+F*.26+Up(15.61),FVector(.59,.13,8.24),Amber,EMat::Lamp,R);
            }
            City.Pole(C,C+F*.28,4.28,4.28,Coal,32);
            City.Pole(C+F*.28,C+F*.33,4.28,.01,Amber,32,EMat::Lamp);
            City.Pole(C+F*.34,C+F*.35,3.93,.01,Coal,32);
            City.Pole(C+F*.37,C+F*.78,.42,.19,Red,8);
            for(int32 J=0;J<12;++J)
            {
                const FVector U=-R*FMath::Sin(J*PI/6.)+Up(FMath::Cos(J*PI/6.));
                City.Pole(C+U*(J%3?3.24:2.93)+F*.44,C+U*3.77+F*.44,
                          J%3?.092:.16,J%3?.091:.15,White,5,EMat::Lamp);
            }
            if(I==1&&City.Owner)
            {
                // Hands share the island clock, so they keep time through
                // streaming changes and replay seeks without accumulating drift.
                for(int32 Hand=0;Hand<3;++Hand)
                {
                    City.Detail=5;
                    const double Period=Hand==0?43200.:Hand==1?3600.:60.;
                    const double Size=Hand==0?2.38:Hand==1?3.04:3.56;
                    const double Radius=Hand==0?.19:Hand==1?.14:.064;
                    City.PropKey=World.Attractions.Add({nullptr,C+F*(.59+.15*Hand),0.,
                        Hand==0?-1.:Hand==1?.88:0.,2.*PI/Period});
                    City.Pole(-Up(.55),Up(Size),Radius,Radius*.71,Hand==2?Red:White,6,EMat::Lamp);
                }
                City.Detail=0;
            }
            else
            {
                City.Pole(C+F*.55,C+F*.55+Up(1.3)+R*2.09,.21,.16,White,6,EMat::Lamp);
                City.Pole(C+F*.57,C+F*.57+Up(2.78)-R*1.43,.18,.11,White,6,EMat::Lamp);
            }
        }
        const FVector Spire=P+Up(34.27);
        City.Pole(Spire,Spire+Up(9.7),10.86,5.48,Evergreen,8);
        City.Pole(Spire+Up(9.51),Spire+Up(10.39),5.96,5.27,Snow,8);
        City.Pole(Spire+Up(10.39),Spire+Up(13.65),4.28,4.28,Coal,8);
        for(int32 I=0;I<8;++I)
        {
            const FVector F=Az(I*.25*PI),C=Spire+F*4.26+Up(10.41);
            City.Pole(C,C+Up(3.19),.49,.49,Amber,6,EMat::Lamp);
        }
        City.Pole(Spire+Up(13.67),Spire+Up(25.98),5.48,.28,Evergreen,8);
        City.Pole(Spire+Up(25.78),Spire+Up(29.38),.32,.12,White,6);
        City.Pole(Spire+Up(28.67),Spire+Up(29.99),.71,.28,Amber,6,EMat::Lamp);
        City.Solid(P+South*7.62+Up(2.66),FVector(5.72,.71,5.33),Cedar);
        City.Board(P+South*8.14+Up(7.41),South,12.27,2.37,TEXT("WHITEPINE"),Evergreen,White);
        for(double S:{-1.,1.})
        {
            const FVector Post=P+East*(S*4.63)+South*9.51;
            City.Pole(Post,Post+Up(5.94),.29,.22,Coal,6);
            City.Box(Post+Up(5.4),FVector(1.,1.,1.57),Amber,EMat::Lamp);
        }
    }

    void Avenue()
    {
        // Two separated sidewalks leave a snow chute down to the lakes.
        for(double Sign:{-1.,1.})
        {
            const double Y=-3370.+Sign*29.;
            const FVector Walk(-3785.,Y,ValleyZ+.066);
            City.Slab(Walk,FVector(316.,26.,.15),Shadow);
            City.Stripe(Walk-South*(Sign*12.7)-East*158.+Up(.097),
                        Walk-South*(Sign*12.7)+East*158.+Up(.097),.49,Snow);
            for(int32 J=0;J<8;++J)
            {
                const FVector A(-3924.+J*38.,Y-Sign*10.72,ValleyZ+.15);
                City.Solid(A+Up(.37),FVector(.79,.79,.76),Iron);
                City.Pole(A,A+Up(6.31),.131,.103,Coal,7);
                City.Pole(A+Up(5.11),A+Up(6.29),.44,.53,Amber,6,EMat::Lamp);
                City.Pole(A+Up(6.29),A+Up(6.84),.75,.09,Coal,6);
                City.Pole(A+Up(6.37),A+Up(6.91),.69,.001,Snow,6);
                City.Box(A+East*.79+Up(3.97),FVector(1.49,.09,2.37),J%2?Evergreen:Red);
                for(double S:{-1.,1.})
                {
                    const FVector C=A+East*.79+Up(4.18)+South*(S*.081);
                    for(int32 K=0;K<3;++K)
                    {
                        const FVector F=Az(K*PI/3.);
                        const FVector V=East*F.X+Up(F.Y);
                        City.Pole(C-V*.476,C+V*.476,.034,.034,White,4);
                    }
                }
                if(J%2==0&&City.Owner) World.StreetLight(A+Up(5.21)-South*Sign,Amber,163.f,16.f);
                if(J%2==0) City.Loose(A+East*3.58,EProp::Bench,East);
            }
        }
        City.Slab(FVector(-4055.,-3399.,ValleyZ+.066),FVector(128.,26.,.15),Shadow);
        const FVector Base(-3970.,-3400.,ValleyZ);
        for(double S:{-1.,1.})
        {
            const FVector A=Base+East*(12.9*S);
            City.Solid(A+Up(3.91),FVector(.72,.72,8.46),Pine);
            City.Box(A+Up(7.42),FVector(1.11,1.09,1.29),Red);
        }
        City.Board(Base+Up(7.82),South,27.,2.42,TEXT("TWIN LAKES"),Sky,White);
        City.Board(Base+Up(7.82)-South*.35,-South,27.,2.42,TEXT("WHITEPINE"),Red,White);
        for(double X:{-3901.,-3823.,-3745.})
        {
            const auto Cable=[&](int32 J)
            {
                const double U=J/28.;
                return FVector(X,-3399.+U*58.,ValleyZ+11.61-11.4*U*(1.-U));
            };
            for(int32 J=0;J<28;++J)
            {
                const FVector A=Cable(J),B=Cable(J+1),Q=(A+B)*.5;
                City.Pole(A,B,.036,.036,Coal,4);
                City.Pole(Q,Q-Up(.24),.04,.046,Coal,4);
                City.Pole(Q-Up(.26),Q-Up(.69),.186,.219,J%5?Amber:Snow,6,EMat::Lamp);
                City.Pole(Q-Up(.68),Q-Up(.85),.219,.031,J%5?Amber:Snow,6,EMat::Lamp);
            }
            for(int32 J:{0,28})
            {
                const FVector P=Cable(J);
                City.Pole(P-Up(11.72),P+Up(.25),.17,.11,Cedar,6);
            }
        }
    }

    void Town()
    {
        static const FChalet Lots[]={
            {-4102.,-3417.,27.,21.,3,TEXT("NORTHWIND")},
            {-4068.,-3410.,28.,19.,2,TEXT("LAKE VIEW")},
            {-4030.,-3411.,34.,19.,3,TEXT("ALPINE")},
            {-3999.,-3406.,17.,18.,2,TEXT("SKIS")},
            {-3936.,-3408.,24.,17.,2,TEXT("GLIDE")},
            {-3905.,-3409.,25.,21.,3,TEXT("JUNIPER")},
            {-3866.,-3413.,38.,22.,4,TEXT("LAKE HOTEL")},
            {-3783.,-3410.,25.,18.,2,TEXT("TOURS")},
            {-3745.,-3410.,34.,20.,4,TEXT("BLANC")},
            {-3708.,-3410.,25.,19.,2,TEXT("TORTE")},
            {-3673.,-3417.,22.,18.,2,TEXT("POLAR")},
            {-3932.,-3331.,27.,17.,3,TEXT("SKI SCHOOL")},
            {-3892.,-3331.,35.,20.,2,TEXT("ELK LODGE")},
            {-3847.,-3330.,37.,20.,3,TEXT("DEER RUN")},
            {-3809.,-3334.,24.,18.,2,TEXT("COCOA")},
            {-3774.,-3330.,34.,21.,4,TEXT("CHAMOIS")},
            {-3737.,-3328.,26.,18.,2,TEXT("CHEESE")},
            {-3706.,-3325.,23.,21.,2,TEXT("FOUNDRY")},
            {-3674.,-3314.,27.,21.,3,TEXT("NORTHERN")}
        };
        Avenue();
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Lots));++I) Lodge(Lots[I],I);
        BellTower();
    }
};
}

void Village(FCity& City,const FNetwork& Network)
{
    FVillage Set(City,Network);
    Set.Town();
}
}
