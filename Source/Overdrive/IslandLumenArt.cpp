#include "IslandLumen.h"

namespace OD::Aurora::Lumen
{
namespace
{
struct FHarbor
{
    FCity& City;
    FIslandData& Data;
    const FNetwork& Plan;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Pink=RGB(0xFF367F),Mint=RGB(0x24F4D2),Gold=RGB(0xFFB638),Violet=RGB(0x7B64FB);
    const FColor Navy=RGB(0x202D48),Coal=RGB(0x161F31),Steel=RGB(0x4C6078),Silver=RGB(0xBECCD3);
    const FColor Cream=RGB(0xFFF0D1),Coral=RGB(0xFF593A),Sky=RGB(0x49B9FF),Grape=RGB(0x4D4577);
    const FColor Brass=RGB(0xB78145),Stone=RGB(0xC8C3B8),Ivory=RGB(0xEDEDE9),Sea=RGB(0x15757F);
    const FColor Window=RGB(0x254D66),Ice=RGB(0x3E657C),Tarmac=RGB(0x808991);
    FRandomStream Random{946719};

    FHarbor(FCity& InCity,const FNetwork& InPlan):City(InCity),Data(City.D),Plan(InPlan){}

    void Panel(FVector P,FVector Face,double W,double H,FColor Hue,EMat Mat=EMat::Matte)
    {
        const FVector Across=Right(Face)*(.5*W),Lift=Up(H*.5);
        City.Quad(P-Across-Lift,P+Across-Lift,P+Across+Lift,P-Across+Lift,Hue,Mat);
    }

    void Circle(FVector C,FVector Face,double R,double W,FColor Hue)
    {
        const FVector Side=Right(Face);
        const auto Point=[&](int32 I)
        {
            const double T=I*PI/18.;
            return Side*FMath::Cos(T)+Up(FMath::Sin(T));
        };
        for(int32 I=0;I<36;++I)
        {
            const FVector A=Point(I),B=Point(I+1);
            City.Quad(C+A*R,C+B*R,C+B*(R-W),C+A*(R-W),Hue,EMat::Lamp);
        }
    }

    void Blade(FVector Base,FVector Out,const TCHAR* Word,FColor Color,double Size)
    {
        const int32 Count=FCString::Strlen(Word);
        const FVector Side=Right(Out);
        const double H=(Count*1.31+.91)*Size,W=1.7*Size;
        const FVector P=Base+Out*(W*.5+.31)+Up(.5*H);
        City.Box(P,FVector(W,.87,H),Coal,EMat::Metal,Out,true);
        for(double S:{-1.,1.})
        {
            City.Box(P+Out*(S*(.5*W-.09)),FVector(.19,.96,H-.21),Color,EMat::Lamp,Out);
            City.Box(P+Up(S*(H*.5-.15)),FVector(W,.91,.22),Color,EMat::Lamp,Out);
            for(int32 J=0;J<Count;++J)
            {
                const TCHAR Letter[]={Word[J],0};
                City.Text(P+Side*(S*.48)+Up(((Count-1)*.5-J)*Size*1.31),Side*S,Letter,Size,Color);
            }
        }
    }

    void Service()
    {
        // The slab spans the complete trailer turning area, including both
        // entrances from the harbor loop. All service props sit off the slab.
        City.Slab(FVector(4155.5,2938.,13.85),FVector(161.,76.,.36),Tarmac);
        const FVector Base(4153.,2994.,13.82);
        City.Solid(Base+Up(6.21),FVector(129.,29.,12.62),Navy);
        City.Box(Base+Up(12.48),FVector(132.,31.37,.81),Stone,EMat::Metal,East,true);
        for(int32 J=-4;J<=4;++J)
        {
            const FVector Shutter=Base+East*(J*14.)-South*14.54;
            Panel(Shutter+Up(5.32),-South,12.63,10.1,Steel,EMat::Metal);
            Panel(Shutter-South*.18+Up(7.17),-South,12.23,2.16,Ice,EMat::Glass);
            City.Box(Shutter-South*.21+Up(10.85),FVector(11.12,.53,.42),J%2?Mint:Gold,EMat::Lamp);
            City.Box(Shutter-East*6.67+Up(5.93),FVector(.43,.71,11.86),Silver);
            City.Detail=1;
            for(int32 K=0;K<9;++K)
                Panel(Shutter-South*.06+Up(.66+K*.62),-South,12.63,.069,Coal);
            City.Text(Shutter-South*.13+Up(3.56),-South,*FString::Printf(TEXT("0%d"),J+5),2.76,Cream);
            City.Detail=0;
            const FVector Street=Shutter+South*29.17;
            Panel(Street+Up(5.16),South,13.61,9.73,Window,EMat::Glass);
            City.Box(Street+Up(5.86),FVector(13.98,.46,.65),J%2?Gold:Coral);
            City.Box(Street-East*6.94+Up(5.92),FVector(.49,.76,11.84),Steel);
            for(double K:{-1.,1.})
                Panel(Street+East*(K*2.32)+South*.08+Up(5.14),South,.18,9.73,Navy);
        }
        const FVector Lobby=Base+Up(17.25);
        City.Solid(Lobby,FVector(59.,24.,9.29),Ice,EMat::Glass);
        for(double S:{-1.,1.})
        {
            City.Board(Lobby+South*(S*12.43),South*S,55.,6.31,TEXT("AURORA  /  TOW"),Coal,Gold);
            City.Box(Lobby+East*(S*30.),FVector(1.68,25.3,12.05),Steel);
            City.Box(Lobby+East*(S*30.)+Up(6.02),FVector(1.94,25.5,.45),Pink,EMat::Lamp);
            const FVector Tire=Base+East*(S*45.)+Up(18.63);
            City.Box(Tire,FVector(13.8,2.29,13.8),Coal,EMat::Metal,East,true);
            for(double K:{-1.,1.})
            {
                const FVector Face=South*K;
                Circle(Tire+Face*1.19,Face,5.82,.87,Gold);
                Circle(Tire+Face*1.21,Face,4.25,.21,Cream);
                City.Text(Tire+Face*1.34,Face,TEXT("24"),2.67,Pink);
            }
        }
        for(double X:{4091.,4154.,4215.})
        {
            const FVector Post(X,2898.,13.81);
            City.Solid(Post+Up(6.81),FVector(.34,.34,13.74),Steel,EMat::Metal);
            City.Box(Post+Up(13.69),FVector(6.32,1.36,.37),Coal,EMat::Metal);
            City.Box(Post+Up(13.47),FVector(6.22,1.31,.18),Cream,EMat::Lamp,East,true);
            if(City.Owner) Data.StreetLight(Post+Up(13.21)+South*5.,Cream,1258.f,43.f);
        }
        for(int32 J=-6;J<=6;++J)
        {
            const FVector P(4154.+J*11.61,2896.,13.83);
            City.Solid(P+Up(.43),FVector(11.47,1.01,.89),Stone);
            City.Box(P+Up(.88),FVector(11.61,1.02,.17),J%2?Gold:Coal);
            if(J%3==0) City.Loose(P-South*1.96,EProp::Crate);
        }
        City.Paint(FVector(4167.,3028.,14.149),East,TEXT("LUMEN"),2.23,Mint);
        City.Paint(FVector(4252.,3140.,14.122),-South,TEXT("HARBOR"),2.71,Pink);
    }

    void Cascade(FVector Edge,FVector Out,double Height,double Width,int32 Tier,FColor Hue)
    {
        // A recessed curtain wall with warm balcony fascias, stiffeners and
        // a crown. Both handednesses face the passing cable cars.
        const FVector Along=Right(Out),P=Edge+Out*.41;
        const int32 Rows=Tier==3?8:10;
        const int32 Bays=Tier==3?5:7;
        const double Pitch=Height/Rows,Step=Width/Bays;
        Panel(P+Up(Height*.5),Out,Width+.64,Height,Tier%2?Ice:Window,EMat::Glass);
        for(int32 J=0;J<=Bays;++J)
        {
            const FVector Joint=P+Along*(Step*J-Width*.5)+Up(Height*.5);
            const bool Column=J==0||J==Bays;
            City.Box(Joint+Out*.21,FVector(Column?.85:.32,Column?1.18:.65,Height),Column?Silver:Navy,EMat::Metal,Along);
        }
        for(int32 Row=0;Row<Rows;++Row)
        {
            const FVector Floor=P+Up(Pitch*Row);
            Panel(Floor+Out*.075+Up(.59),Out,Width,.96,Steel,EMat::Metal);
            Panel(Floor+Out*.118+Up(1.06),Out,Width,.135,Silver,EMat::Metal);
            Panel(Floor+Out*.124+Up(Pitch-.46),Out,Width,.17,Navy);
            for(int32 J=0;J<Bays;++J)
            {
                const FVector Center=Floor+Along*((J+.5)*Step-Width*.5)+Up(Pitch*.57);
                const int32 Code=(Row*43+Tier*29+J*41+int32(Out.X*2.)+31)%13;
                if(Code==3||Code==7||Code==9)
                    Panel(Center+Out*.138,Out,Step-.52,1.62,Code==9?Grape:Ice,EMat::Glass);
                if(Code<4)
                {
                    City.Detail=3;
                    Panel(Center+Out*.168,Out,Step-.74,1.72,Shade(Code%2?Cream:Gold,.69),EMat::Lamp);
                    City.Detail=0;
                }
            }
            if(Row%4==1)
            {
                const double Dir=(Tier+Row/4)%2?1.:-1.;
                const FVector Fin=Floor+Along*(Width*.085*Dir)+Out*1.21;
                City.Box(Fin,FVector(Width*.96,2.81,.34),Brass,EMat::Metal,Along,true);
                City.Box(Fin+Out*1.43,FVector(Width*.945,.18,.128),Hue,EMat::Lamp,Along);
                City.Box(Fin+Out*1.04+Up(.66),FVector(Width*.93,.13,1.03),Ice,EMat::Glass,Along);
                for(int32 J=-2;J<=2;++J)
                {
                    const FVector Tie=Fin+Along*(Width*J*.202);
                    City.Pole(Tie+Out*1.19,Tie-Out*1.02-Up(1.31),.129,.084,Silver,4,EMat::Metal);
                }
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector Foot=P+Along*(S*(Width*.5-1.26))+Out*.71;
            const FVector Knee=P+Along*(S*(Width*.5-4.86))+Out*1.29+Up(Height*.45);
            const FVector Cap=P+Along*(S*(Width*.5-1.26))+Out*.71+Up(Height);
            City.Pole(Foot,Knee,.33,.41,Silver,5,EMat::Metal);
            City.Pole(Knee,Cap,.41,.33,Silver,5,EMat::Metal);
            City.Pole(Foot+Out*.34,Knee+Out*.39,.11,.13,Hue,4,EMat::Lamp);
            City.Pole(Knee+Out*.39,Cap+Out*.34,.13,.11,Hue,4,EMat::Lamp);
        }
        if(Tier==3)
        {
            const FVector Logo=P+Out*3.27+Up(Height*.62);
            City.Box(Logo,FVector(12.42,.64,12.42),Navy,EMat::Metal,Along,true);
            Circle(Logo+Out*.36,Out,5.52,.37,Hue);
            City.Text(Logo+Out*.47,Out,TEXT("A"),6.36,Cream);
        }
    }

    void Lotus(FVector Hub,double Sign)
    {
        const FColor Water=RGB(0x288B95),Foam=RGB(0x7FCFC2);
        constexpr int32 Sides=48;
        for(int32 I=0;I<Sides;++I)
        {
            const FVector A=Az(I*2.*PI/Sides),B=Az((I+1)*2.*PI/Sides);
            const FVector Top=Hub+Up(.193);
            City.Tri(Top,Top+A*17.43,Top+B*17.43,Water,EMat::Gloss);
            const FVector U=Hub+A*18.09,V=Hub+B*18.09;
            City.Quad(U,V,V+Up(.38),U+Up(.38),Steel);
            for(int32 J=0;J<3;++J)
            {
                const double R=8.2+2.14*J+1.17*FMath::Sin(4.86*I+J)+Sign;
                if(I%5==J) continue;
                const FVector Wave=Top+Up(.031+J*.011);
                City.Quad(Wave+A*R,Wave+A*(R+.19),Wave+B*(R+.22),Wave+B*R,Foam,EMat::Gloss);
            }
        }
        City.Ring(Hub+Up(.38),17.43,.66,Ivory,Sides);
        City.Ring(Hub+Up(.31),18.12,.47,Mint,Sides,EMat::Lamp);
        City.Ring(Hub+Up(.04),19.47,.18,Brass,Sides,EMat::Metal);
        City.Pole(Hub,Hub+Up(1.31),5.38,4.88,Navy,24);
        City.Pole(Hub+Up(1.31),Hub+Up(1.36),4.88,.001,Silver,24,EMat::Metal);
        Data.Wall(Hub+Up(1.54),FVector(8.26,8.26,3.05),East,false);
        for(int32 I=0;I<12;++I)
        {
            const double Angle=I*PI/6.;
            const FVector R=Az(Angle),Across=Right(R);
            const double Lift=I%2?7.1:4.31,Span=I%2?3.41:5.81;
            const FVector Root=Hub+R*.61+Up(1.35);
            const FVector Peak=Root+R*Span+Up(Lift);
            const FVector Mid=Root+R*(Span*.73)+Up(Lift*.26);
            const FVector A=Mid-Across*1.29,B=Mid+Across*1.29,Q=Mid-R*.87+Up(1.28);
            const FColor Bloom=Sign>0.?Pink:Mint;
            City.Tri(Root,A,Q,Bloom,EMat::Metal);
            City.Tri(Root,Q,B,Brass,EMat::Metal);
            City.Tri(A,Peak,Q,Ivory,EMat::Metal);
            City.Tri(B,Q,Peak,Bloom,EMat::Metal);
            City.Pole(A,Peak,.073,.064,Bloom,4,EMat::Lamp);
            City.Pole(B,Peak,.073,.064,Gold,4,EMat::Lamp);
        }
    }

    void Gardens()
    {
        const FVector Ground(4155.,3138.,14.08);
        City.Slab(Ground-Up(.165),FVector(146.,181.,.33),RGB(0xB0B0AE));
        for(int32 I=-8;I<=8;++I)
        {
            const FVector P=Ground+East*(8.37*I)+Up(.021);
            City.Stripe(P-South*88.,P+South*88.,I%2?.088:.256,Steel);
        }
        for(int32 I=-10;I<=10;++I)
        {
            const FVector P=Ground+South*(8.37*I)+Up(.024);
            City.Stripe(P-East*71.,P+East*71.,I%2?.088:.256,Steel);
        }
        City.Stripe(Ground-East*72.+Up(.034),Ground+East*72.+Up(.034),8.21,Grape);
        City.Stripe(Ground-South*42.+Up(.034),Ground+South*42.+Up(.034),11.31,Navy);
        for(double K:{-1.,1.})
        {
            const FVector P=Ground+East*(K*38.6);
            Lotus(P,K);
            for(double S:{-1.,1.})
            {
                const FVector Row=P+South*(S*31.);
                City.Solid(Row+Up(.22),FVector(53.6,9.1,.48),Steel);
                City.Box(Row+Up(.48),FVector(52.84,8.51,.11),RGB(0x63A25B));
                City.Box(Row-South*(S*4.62)+Up(.34),FVector(51.86,.18,.14),K>0.?Mint:Pink,EMat::Lamp);
                for(int32 I=-2;I<=2;++I)
                {
                    const FVector Tree=Row+East*(I*10.4)+Up(.54);
                    const double H=8.36+1.45*FMath::Cos(I*1.82+S*K);
                    City.Pole(Tree,Tree+Up(H*.71),.36,.27,Brass,6);
                    City.ShadeTree(Tree,H,(K>0.?3.21:1.19)+5.*(I+3.)/13.);
                    if(I%2!=0)
                        City.Loose(Row+East*(I*10.4)-South*(S*6.26),EProp::Bench,East);
                }
            }
            for(double Y:{-73.,-38.,0.,38.,73.})
            {
                const FVector Foot=Ground+East*(K*68.14)+South*Y;
                City.Loose(Foot,EProp::Lamp,East*(-K));
            }
        }
        // A continuous paved approach from the lower cable station.
        City.Slab(FVector(3972.,3116.,13.91),FVector(128.,107.,.27),RGB(0xADA6A1));
        for(double Y:{3081.,3158.})
            for(double X:{3967.,3985.,4003.,4021.})
            {
                const FVector P(X,Y,14.059);
                City.Box(P+Up(.25),FVector(7.11,5.78,.56),Silver);
                City.Box(P+Up(.56),FVector(6.83,5.51,.094),RGB(0x5A9B55));
                City.Loose(P+Up(.59),EProp::Tree,East,TEXT(""),Ivory,11.53);
            }
    }

    // Twin stepped towers straddle the gliding cars. The inhabited walkway
    // crosses far above the cables, framing a view of the water on descent.
    void Atrium()
    {
        const FVector Hub(4150.,3138.,13.82);
        for(double S:{-1.,1.})
        {
            const FVector Base=Hub+South*(S*64.);
            const FVector Face=South*S;
            const FColor Hue=S>0.?Mint:Pink;
            City.Solid(Base+Up(5.22),FVector(94.,42.,10.64),Navy);
            City.Box(Base+Up(10.61),FVector(96.,43.58,.86),Silver,EMat::Metal,East,true);
            for(int32 I=-5;I<=5;++I)
            {
                const FVector Bay=Base+Face*21.19+East*(I*8.38);
                Panel(Bay+Up(5.36),Face,8.1,9.27,Ice,EMat::Glass);
                City.Box(Bay-East*4.08+Up(5.23),FVector(.41,.73,10.46),Stone);
                City.Box(Bay+Face*.48+Up(6.06),FVector(8.38,1.32,.51),Hue,EMat::Lamp,East,true);
            }
            City.Board(Base+Face*21.64+Up(8.24),Face,52.,3.52,TEXT("ASTRA  /  HOTEL"),Coal,Hue);
            for(double K:{-1.,1.})
            {
                Blade(Base+Face*21.29+East*(K*39.84)+Up(8.),Face,TEXT("ASTRA"),Hue,3.19);
                City.Box(Base+Face*22.61+East*(K*30.14)+Up(4.36),FVector(17.47,3.91,.58),Steel,EMat::Matte,East,true);
            }
            double Z=10.91;
            for(int32 Tier=0;Tier<4;++Tier)
            {
                const double W=72.-Tier*11.,D=36.-Tier*4.81;
                const double H=Tier==3?32.:42.;
                const FVector Foot=Base+Up(Z)+East*((Tier%2?1.:-1.)*Tier*2.63*S);
                City.Solid(Foot+Up(H*.5),FVector(W,D,H),Tier%2?Window:Ice,EMat::Glass);
                City.Box(Foot+Up(H),FVector(W+.8,D+.8,1.26),Navy,EMat::Metal,East,true);
                City.Box(Foot+Up(H-.85),FVector(W+.92,D+.92,.52),Hue,EMat::Lamp,East,true);
                for(double K:{-1.,1.})
                {
                    const FVector Edge=Foot+East*(K*(W*.5+.33));
                    Cascade(Edge,East*K,H,D,Tier,Hue);
                    for(double T:{-1.,1.})
                    {
                        const FVector Corner=Edge+South*(T*(D*.5+.71));
                        City.Box(Corner+Up(H*.5),FVector(1.16,.84,H+.91),Hue,EMat::Lamp);
                        if(K>0.) for(double Height=3.9;Height<H-1.;Height+=4.34)
                            Panel(Foot+South*(T*(D*.5+.046))+Up(Height),South*T,W,.37,Steel);
                    }
                    for(int32 J=-2;J<=2;++J)
                    {
                        const FVector Arm=Foot+East*(J*W/6.)+South*(K*(D*.5+.11));
                        City.Box(Arm+Up(H*.5),FVector(.61,.45,H),Navy);
                    }
                }
                Z+=H;
            }
            City.Pole(Base+Up(Z),Base+Up(Z+21.),.94,.31,Steel,8,EMat::Metal);
            City.Pole(Base+Up(Z+20.8),Base+Up(Z+22.81),.58,.49,Pink,7,EMat::Lamp);
        }
        const FVector Bridge=Hub+Up(109.23);
        City.Solid(Bridge,FVector(24.,114.,14.31),Ice,EMat::Glass);
        for(double S:{-1.,1.})
        {
            City.Box(Bridge+Up(7.11*S),FVector(24.61,115.,1.42),Silver,EMat::Metal,East,true);
            City.Box(Bridge+Up(6.07*S),FVector(24.79,115.,.49),S>0.?Pink:Mint,EMat::Lamp);
            City.Board(Bridge+East*(S*12.32),East*S,53.,9.74,TEXT("ASTRA"),Navy,Cream);
        }
    }

    void Storefront(FVector Base,FVector Out,double W,double Depth,FColor Hue,int32 Style)
    {
        static const TCHAR* Names[]={TEXT("KITE"),TEXT("MOMO"),TEXT("VINYL"),TEXT("COMET"),
            TEXT("LOTUS"),TEXT("PALM"),TEXT("CHILI"),TEXT("JUNO"),TEXT("SODA"),TEXT("MINT"),
            TEXT("SILK"),TEXT("KART"),TEXT("OSCAR"),TEXT("SWAY"),TEXT("BENTO"),TEXT("ARCADE")};
        const TCHAR* Word=Names[Style%UE_ARRAY_COUNT(Names)];
        const FVector Along=Right(Out),Front=Base+Out*(Depth*.5+.13);
        const double Pitch=W*.2;
        const int32 Sign=Style%2?-1:1;
        for(int32 J=-2;J<=2;++J)
        {
            const FVector P=Front+Along*(Pitch*J);
            Panel(P+Up(2.91),Out,Pitch-.43,5.14,J?Window:Ice,EMat::Glass);
            City.Box(P-Along*(Pitch*.5)+Up(3.57),FVector(.51,.68,7.21),Steel,EMat::Matte,Along);
            City.Box(P+Up(.39),FVector(Pitch,.57,.78),Navy,EMat::Matte,Along);
            if(J==0)
            {
                for(double K:{-1.,1.})
                    Panel(P+Along*(K*1.57)+Out*.19+Up(2.12),Out,.183,4.24,Silver);
                Panel(P+Out*.23+Up(4.24),Out,3.14,.14,Cream,EMat::Lamp);
            }
        }
        City.Box(Front+Out*1.36+Up(5.47),FVector(W+.22,3.01,.38),Navy,EMat::Metal,Along,true);
        City.Box(Front+Out*2.91+Up(5.43),FVector(W+.34,.21,.21),Hue,EMat::Lamp,Along,true);
        City.Board(Front+Out*.48+Up(7.22),Out,W*.7,2.99,Word,Coal,Hue);
        if(Style%3!=1)
            Blade(Front+Along*(W*.39*Sign)+Up(6.81),Out,Word,Hue,1.93);
        City.Detail=1;
        for(int32 J=-4;J<=4;++J)
        {
            const FVector Bulb=Front+Along*(J*W*.1)+Out*2.39+Up(4.27);
            if(Style%3==0)
            {
                City.Pole(Bulb+Up(.49),Bulb+Up(1.1),.045,.048,Coal,4);
                City.Pole(Bulb-Up(.53),Bulb-Up(.27),.23,.44,Pink,7,EMat::Lamp);
                City.Pole(Bulb-Up(.27),Bulb+Up(.29),.44,.45,J%2?Hue:Cream,7,EMat::Lamp);
                City.Pole(Bulb+Up(.29),Bulb+Up(.53),.45,.23,Pink,7,EMat::Lamp);
            }
            else
                City.Box(Bulb+Up(.98),FVector(1.62,.38,.12),Cream,EMat::Lamp,Along,true);
        }
        City.Detail=0;
        const FVector Tip=Front+Out*3.17-Along*(W*.32*Sign);
        if(!Plan.Near(Tip,5.58)&&Style%4==1)
        {
            City.Loose(Tip,EProp::Bench,Along);
            City.Loose(Tip+Along*2.07,EProp::Waste,Along);
        }
    }

    void Tower(FVector Base,double W,double D,int32 Floors,int32 Style,FVector Out,bool Public)
    {
        static const FColor Shell[]={RGB(0x5C6F86),RGB(0xA08D94),RGB(0xDDD5B7),RGB(0x454865),
            RGB(0x6F898E),RGB(0xA35F52),RGB(0x6D849E),RGB(0x8C8378)};
        const FColor Neon[]={Violet,Mint,Pink,Gold,Sky,Coral};
        const FColor Hue=Neon[(Style/3)%6],Wall=Shell[Style%8];
        const double H=8.76+Floors*3.67;
        City.Slab(Base+Up(.017),FVector(W+7.5,D+7.5,.224),Stone);
        City.Solid(Base+Up(4.39),FVector(W,D,8.91),Shade(Wall,.68));
        if(Public)
        {
            const bool EastWest=FMath::Abs(Out.X)>.6;
            Storefront(Base,Out,EastWest?D:W,EastWest?W:D,Hue,Style);
        }
        City.Box(Base+Up(8.61),FVector(W+1.29,D+1.29,.67),Wall,EMat::Matte,East,true);
        const FVector Origin=Base+Up(8.86);
        const double Inset=Style%4==0?3.67:1.49;
        const double SW=W-Inset,SD=D-Inset;
        const FColor Tint=Style%3?Window:Ice;
        City.Solid(Origin+Up(Floors*1.835),FVector(SW,SD,Floors*3.67),Tint,EMat::Glass);
        for(int32 J=0;J<4;++J)
        {
            const FVector Face=Az(J*.5*PI),Along=Right(Face);
            const double A=J%2?SW:SD,B=J%2?SD:SW;
            const FVector Edge=Origin+Face*(B*.5+.052);
            const int32 Span=2+Style%4;
            for(int32 K=0;K<Span;++K)
            {
                const double Pos=A*(K/double(Span)-.5)+.44;
                const FVector Beam=Edge+Along*Pos+Up(Floors*1.835);
                Panel(Beam+Face*.164,Face,Style%3==1?1.54:.74,Floors*3.67,Wall);
                if(K==0&&Public&&Style%3!=0)
                    Panel(Beam+Face*.186,Face,.19,Floors*3.67,Hue,EMat::Lamp);
            }
            for(int32 Row=0;Row<Floors;++Row)
            {
                const FVector Level=Edge+Up(Row*3.67+.36);
                Panel(Level,Face,A,Style%2?.77:1.01,Wall);
                if(Style%4==0&&Row%3==2)
                {
                    const FVector Balcony=Level+Face*.69;
                    City.Box(Balcony,FVector(A*.94,1.48,.37),Silver,EMat::Matte,Along,true);
                    Panel(Balcony+Face*.8+Up(.64),Face,A*.94,.82,Grape,EMat::Glass);
                }
                if((Style+Row*17+J*8)%5<2)
                {
                    const int32 WindowSlot=(Row+J+Style)%Span;
                    City.Detail=3;
                    const FVector Lit=Level+Along*(A*((WindowSlot+.5)/Span-.5))+Face*.09+Up(1.73);
                    Panel(Lit,Face,A/Span-1.54,1.97,Shade((Style+Row)%3?Cream:Mint,.51),EMat::Lamp);
                    City.Detail=0;
                }
            }
        }

        const FVector Roof=Base+Up(H+.2);
        City.Box(Roof,FVector(SW+.91,SD+.91,1.03),Shade(Wall,.71),EMat::Matte,East,true);
        if(Style%5==1)
        {
            City.Box(Roof+Up(3.11),FVector(SW*.71,SD*.71,6.1),Navy);
            City.Box(Roof+Up(6.12),FVector(SW*.74,SD*.74,.61),Hue,EMat::Lamp);
            City.Pole(Roof+Up(6.1),Roof+Up(14.9),.23,.11,Steel,6);
            City.Box(Roof+Up(15.),FVector(.48,.49,.67),Pink,EMat::Lamp);
        }
        else if(Style%5==3)
        {
            City.Pole(Roof,Roof+Up(3.86),5.33,5.42,Steel,12);
            City.Pole(Roof+Up(3.86),Roof+Up(4.36),5.42,5.45,Hue,12,EMat::Lamp);
            City.Pole(Roof+Up(4.36),Roof+Up(9.16),5.45,.01,Brass,12,EMat::Metal);
        }
        else
        {
            for(double K:{-1.,1.})
            {
                const FVector Plant=Roof+East*(K*SW*.22);
                City.Box(Plant+Up(1.62),FVector(SW*.27,SD*.48,3.2),Steel,EMat::Metal);
                City.Box(Plant+Up(3.18),FVector(SW*.28,SD*.5,.4),Silver,EMat::Metal);
                for(double S:{-1.,1.})
                    City.Pole(Plant+South*(S*SD*.13)+Up(3.4),Plant+South*(S*SD*.13)+Up(3.55),1.56,.016,Coal,9);
            }
        }
    }

    void Infill()
    {
        // Keep building footprints off graded road shoulders and leave the
        // entire tram corridor open through the skyline. Check the footprint
        // against each sampled right-of-way before placing a lot.
        const auto Plot=[&](double X,double Y,double W,double D,int32 Variant)
        {
            const auto Overlaps=[&](double U,double V,double A,double B)
            {
                return FMath::Abs(X-U)<.5*(W+A)+5.&&FMath::Abs(Y-V)<.5*(D+B)+5.;
            };
            if(Overlaps(4155.,2938.,165.,79.)||Overlaps(4153.,2993.,130.,34.)||
               Overlaps(3924.,3095.,106.,114.)||Overlaps(4160.,3128.,550.,41.)||
               Overlaps(4150.,3074.,94.,42.)||Overlaps(4150.,3202.,94.,42.)||
               Overlaps(3940.,3340.,94.,54.)||Overlaps(3735.,3312.,91.,14.)||
               Overlaps(3726.,3395.,48.,109.)) return;
            const double Z=Data.Bed(X,Y);
            if(Z<12.32||Z>14.67) return;
            double Closest=74.;
            FVector Out=East;
            for(const FPass& Street:Plan.Roads)
                for(int32 I=0;I<Street.Path.Num();I+=2)
                {
                    const FVector P=Street.Path[I];
                    const double DX=FMath::Max(0.,FMath::Abs(X-P.X)-W*.5);
                    const double DY=FMath::Max(0.,FMath::Abs(Y-P.Y)-D*.5);
                    if(DX>Closest+Street.Half||DY>Closest+Street.Half) continue;
                    const double Gap=FMath::Sqrt(DX*DX+DY*DY)-Street.Half;
                    if(Gap<6.16) return;
                    if(Gap<Closest)
                    {
                        Closest=Gap;
                        Out=DX>DY?East*FMath::Sign(P.X-X):South*FMath::Sign(P.Y-Y);
                    }
                }
            const bool Waterfront=X<3850.||Y>3500.||Y<2620.;
            const int32 Floors=Waterfront?3+Variant%7:5+Variant%16;
            const FVector Base(X,Y,13.83);
            if(Z<13.69) City.Box(Base-Up(3.41),FVector(W,D,6.81),Steel);
            Tower(Base,W,D,Floors,Variant,Out,Closest<54.);
        };
        for(int32 Y=2520;Y<3650;Y+=48)
            for(int32 X=3770;X<4390;X+=46)
            {
                const int32 Variant=Random.RandRange(1,7000);
                if(Variant%9==0||(X>4250&&X<4336&&Y>2810&&Y<3300)) continue;
                Plot(X,Y,Random.FRandRange(31.f,38.f),Random.FRandRange(30.f,39.f),Variant);
            }
        // Narrow plots between Cable Street and the harbor loop.
        for(int32 I=0;I<9;++I)
        {
            const double Y=2851.+I*49.;
            if(FMath::Abs(Y-3030.)<40.||FMath::Abs(Y-3250.)<42.) continue;
            Plot(4295.,Y,33.,36.,512+I*47);
        }
    }

    void Hall()
    {
        const FVector Base(3940.,3340.,13.8);
        City.Slab(Base+Up(.07),FVector(97.5,59.91,.24),Stone);
        City.Solid(Base+Up(4.31),FVector(87.,51.4,8.73),Coal);
        for(double S:{-1.,1.})
        {
            const FVector Face=South*S;
            const FVector Edge=Base+Face*25.92;
            City.Board(Edge+Up(7.9),Face,58.,4.82,TEXT("LOTUS   LIVE"),Navy,Gold);
            for(int32 J=-6;J<=6;++J)
            {
                const FVector Bay=Edge+East*(J*6.08);
                City.Box(Bay+Up(2.64),FVector(5.28,.69,5.21),Window,EMat::Glass);
                City.Box(Bay+Face*.38+Up(5.15),FVector(5.71,1.44,.33),J%2?Coral:Pink,EMat::Lamp);
            }
        }
        const auto Shell=[&](int32 I,double R,double Z)
        {
            const double A=PI*I/24.;
            const double Crest=FMath::Cos(A*6.)*.106;
            return Base+East*(43.*R*FMath::Cos(A))+South*(25.4*R*FMath::Sin(A))+
                   Up(Z+FMath::Square(1.-R)*21.+R*Crest*(Z-9.));
        };
        for(int32 I=0;I<48;++I)
        {
            const FColor Rim=I%8<4?Pink:Gold;
            for(int32 K=0;K<6;++K)
            {
                const double A=K*PI/12.,B=(K+1)*PI/12.;
                const double R=FMath::Cos(A),Next=FMath::Cos(B);
                const double H=8.82+28.*FMath::Sin(A),High=8.82+28.*FMath::Sin(B);
                const FVector P=Shell(I,R,H),Q=Shell(I+1,R,H),T=Shell(I+1,Next,High),U=Shell(I,Next,High);
                City.Quad(P,Q,T,U,I%8<4?Grape:Sea,EMat::Metal);
                Data.Floor(P,Q,T,U);
                if(I%4==0) City.Pole(P,U,.43,.31,Rim,6,EMat::Lamp);
                if(K==0||K==2||K==4) City.Pole(P,Q,.31,.31,Rim,6,EMat::Lamp);
            }
        }
        Data.Wall(Base+Up(17.3),FVector(63.,34.,27.94),East,false);
        Data.Wall(Base+Up(33.4),FVector(29.,17.,20.16),East,false);
    }

    void Lanterns()
    {
        for(double Y:{2800.,3400.})
            for(int32 I=0;I<4;++I)
            {
                const FVector P(4096.+I*39.,Y,14.);
                const FColor Hue=I%2?Gold:Pink;
                for(double S:{-1.,1.})
                {
                    const FVector Mast=P+South*(13.18*S);
                    City.Solid(Mast+Up(6.42),FVector(.34,.34,13.01),Steel,EMat::Metal,East,false);
                    City.Box(Mast+Up(7.41),FVector(.81,.74,3.07),Hue,EMat::Lamp);
                }
                const auto Strand=[&](double T)
                {
                    return P+South*(13.18*T)+Up(10.39+2.43*T*T);
                };
                for(int32 K=0;K<14;++K)
                {
                    const double A=K/7.-1.,B=(K+1)/7.-1.;
                    City.Pole(Strand(A),Strand(B),.044,.044,Coal,4);
                    const FVector Bulb=Strand((A+B)*.5)-Up(.78);
                    City.Pole(Bulb+Up(.41),Bulb+Up(.85),.061,.061,Coal,4);
                    City.Pole(Bulb-Up(.57),Bulb-Up(.27),.17,.52,Hue,7,EMat::Lamp);
                    City.Pole(Bulb-Up(.27),Bulb+Up(.27),.52,.52,K%3?Hue:Cream,7,EMat::Lamp);
                    City.Pole(Bulb+Up(.27),Bulb+Up(.55),.52,.21,Hue,7,EMat::Lamp);
                    City.Pole(Bulb-Up(.58),Bulb-Up(.73),.22,.17,Navy,6);
                }
                if(City.Owner) Data.StreetLight(P+Up(9.),Hue,520.f,25.f);
            }
    }

    void Build()
    {
        const int32 Saved=City.Detail;
        City.Detail=0;
        Service();
        Atrium();
        Hall();
        Infill();
        Gardens();
        Lanterns();
        City.Detail=Saved;
    }
};
}

void FNetwork::Art(FCity& City) const
{
    FHarbor Scene(City,*this);
    Scene.Build();
    YachtClub(City);
    Hillsides(City,*this);
}
}
