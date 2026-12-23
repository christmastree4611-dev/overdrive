#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
// Bespoke lots around the two main downtown approaches. Dimensions here
// are in metres relative to the existing sidewalk, independent of lot RNG.
struct FSunsetLots
{
    FCity& City;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Ink=RGB(0x182B3D),Rail=RGB(0x42576A),Pearl=RGB(0xE8E5DB),Cream=RGB(0xE8D2AF);
    const FColor Coral=RGB(0xFA593E),Amber=RGB(0xFFB244),Lime=RGB(0xCAFB74),Aqua=RGB(0x38E9CF);
    const FColor Azure=RGB(0x38799B),Teal=RGB(0x29666E),Brass=RGB(0xB38154),Dark=RGB(0x1E2630);
    const FColor Wine=RGB(0x8E3344),Rose=RGB(0xFF5579),Steel=RGB(0x899FAB);

    explicit FSunsetLots(FCity& Maker):City(Maker) {}

    void Disc(FVector C,FVector Out,double Rad,double Border,FColor Hue,EMat Material=EMat::Lamp)
    {
        const FVector Side=Right(Out);
        const auto Point=[&](int32 I)
        {
            const double A=I*PI/24.;
            return Side*FMath::Cos(A)+Up(FMath::Sin(A));
        };
        for(int32 I=0;I<48;++I)
        {
            const FVector A=Point(I),B=Point(I+1);
            if(Border>=Rad) City.Tri(C,C+A*Rad,C+B*Rad,Hue,Material);
            else City.Quad(C+A*Rad,C+B*Rad,C+B*(Rad-Border),C+A*(Rad-Border),Hue,Material);
        }
    }

    void Blade(FVector Origin,FVector Out,const TCHAR* Name,FColor Hue,double Letter)
    {
        const FVector Side=Right(Out);
        const int32 Count=FCString::Strlen(Name);
        const double W=Letter*1.61,H=(1.31*Count+.92)*Letter;
        const FVector Center=Origin+Out*(.5*W+.28)+Up(H*.5);
        City.Box(Center,FVector(W,.71,H),Ink,EMat::Metal,Out,true);
        for(double S:{-1.,1.})
        {
            City.Box(Center+Up(S*(H*.5-.22)),FVector(W+.16,.84,.23),Hue,EMat::Lamp,Out);
            City.Box(Center+Out*(S*(W*.5-.18)),FVector(.18,.85,H-.34),Hue,EMat::Lamp,Out);
            for(int32 I=0;I<Count;++I)
            {
                const TCHAR Glyph[]={Name[I],0};
                City.Text(Center+Side*(S*.42)+Up(((Count-1)*.5-I)*1.31*Letter),Side*S,Glyph,Letter,Hue);
            }
        }
    }

    void Arcade(FVector Base,double Half,FColor Hue,FColor Stone,const TCHAR* Name,int32 Variant)
    {
        City.Solid(Base+Up(4.25),FVector(Half*2.,Half*2.,8.5),Ink);
        City.Box(Base+Up(8.43),FVector(Half*2.+2.3,Half*2.+2.3,.84),Stone,EMat::Matte,East,true);
        for(int32 I=0;I<4;++I)
        {
            const FVector Face=Az(I*PI*.5),Side=Right(Face);
            const FVector Front=Base+Face*(Half+.045);
            const double Bay=Half*.25;
            const FVector Block(200.*FMath::RoundToInt(Base.X/200.),200.*FMath::RoundToInt(Base.Y/200.),Base.Z);
            const bool Public=((Block-Base)|Face)>0.;
            City.Detail=1;
            for(int32 J=-4;J<4;++J)
            {
                const FVector Origin=Front+Side*(Bay*J);
                const FVector Window=Origin+Up(.36);
                City.ShopGlass(Window+Side*.16,Window+Side*(Bay-.16),4.92,Teal,(Variant+I+J+4)%4);
                City.Box(Origin+Up(4.07)+Face*.12,FVector(.38,.38,8.23),Stone,EMat::Matte,Side);
                City.Box(Origin+Side*(Bay*.5)+Up(2.75)+Face*.12,FVector(.104,.24,4.95),Rail,EMat::Metal,Side);
                if(!Public) continue;
                City.Box(Origin+Face*.22+Side*(Bay*.5)+Up(5.46),FVector(Bay-.37,.19,.12),Hue,EMat::Lamp,Side);
                if(J%2==0)
                {
                    const FVector Root=Origin+Face*.51;
                    City.Pole(Root+Up(.19),Root+Up(6.21),.49,.28,Brass,8,EMat::Metal);
                    City.Box(Root+Up(.41),FVector(1.26,1.26,.82),Stone,EMat::Matte,Side);
                }
            }
            if(Public)
            {
                City.Box(Front+Face*1.86+Up(5.91),FVector(2.*Half+1.38,4.29,.41),Rail,EMat::Metal,Side,true);
                City.Box(Front+Face*4.02+Up(5.94),FVector(2.*Half+1.43,.19,.18),Hue,EMat::Lamp,Side,true);
                City.Board(Front+Face*.46+Up(7.12),Face,Half*1.23,1.96,Name,Ink,Hue);
                for(double S:{-1.,1.})
                {
                    const FVector C=Front+Face*2.02+Side*(S*Half*.47)+Up(5.68);
                    City.Box(C,FVector(5.41,.42,.09),Cream,EMat::Lamp,Side,true);
                    if(City.Owner) City.D.StreetLight(C-Up(.09),Cream,146.f,16.f);
                }
            }
            City.Detail=0;
        }
    }


    void MillPass(FVector Base,FVector Face,FColor Hue)
    {
        // The east and tram-side loading bays are connected below a 10 m
        // soffit. Mirror the same turning radius on the opposite block.
        const auto P=[&](double X,double Y,double Z)
        {
            return Base+East*X+Face*Y+Up(Z);
        };
        City.bMasonry=true;
        City.Solid(P(0.,-14.,5.12),FVector(58.,30.,10.24),RGB(0x915243));
        City.Solid(P(-14.,15.,5.12),FVector(30.,28.,10.24),RGB(0x995945));
        City.bMasonry=false;
        City.Solid(P(24.86,24.86,5.12),FVector(8.28,8.28,10.24),Rail,EMat::Metal);
        City.Box(P(15.,15.,10.21),FVector(28.,28.,.28),Ink,EMat::Metal,East,true);
        for(int32 I=0;I<2;++I)
        {
            const FVector Out=I==0?East:Face,Side=I==0?Face:East;
            const FVector Portal=Base+Out*29.+Side*10.;
            City.Box(Portal+Up(9.72),FVector(1.11,19.65,.88),Ink,EMat::Metal,Out,true);
            City.Board(Portal+Up(10.8)+Out*.62,Out,19.69,2.47,TEXT("WEST   MILL"),Ink,Hue);
            for(double S:{-1.,1.})
            {
                const FVector Post=Portal+Side*(S*9.64);
                City.Box(Post+Up(4.62),FVector(1.08,1.37,9.24),Ink,EMat::Metal,Out);
                City.Box(Post+Out*.59+Up(5.34),FVector(.16,.29,7.91),Hue,EMat::Lamp,Out);
                for(int32 K=0;K<4;++K)
                    City.Box(Post+Up(.48+.72*K),FVector(1.14,1.48,.32),K%2?Amber:Dark,EMat::Matte,Out);
                const FVector Inside=Base+Out*16.+Side*1.16;
                if(S>0.) continue;
                City.Box(Inside+Up(3.51),FVector(25.4,.36,.97),Hue,EMat::Matte,Out);
                City.Box(Inside+Up(1.01),FVector(25.4,.56,.54),Rail,EMat::Metal,Out);
                for(int32 J=-2;J<=2;++J)
                {
                    const FVector Support=Inside+Out*(J*5.87);
                    City.Box(Support+Up(5.07),FVector(.26,.67,10.14),Rail,EMat::Metal,Out);
                    City.Box(Support+Side*.39+Up(5.14),FVector(.18,.13,7.43),Amber,EMat::Lamp,Out);
                }
            }
            for(int32 K=0;K<3;++K)
            {
                const FVector C=Portal-Out*(K*6.17+2.88)+Up(9.82);
                City.Box(C,FVector(.48,15.13,.34),Steel,EMat::Metal,Out,true);
                City.Box(C-Up(.19),FVector(.25,11.63,.09),Pearl,EMat::Lamp,Out,true);
                if(City.Owner&&K%2==0) City.D.StreetLight(C-Up(.39),Cream,539.f,19.f,INDEX_NONE,true);
            }
            const FVector Entry=Portal+Out*9.83+Up(.041);
            for(double S:{-1.,1.})
            {
                City.RoadLine(Entry-Out*19.36+Side*(S*7.06),Entry+Out*7.12+Side*(S*7.06),.23,Amber);
                for(int32 J=0;J<6;++J)
                {
                    const FVector C=Entry-Out*(J*1.34)+Side*(S*6.86);
                    City.RoadLine(C,C+Out*.76-Side*(S*1.73),.33,Amber);
                }
            }
            City.Paint(Entry+Out*4.26,-Out,TEXT("07"),2.92,Pearl);
        }
        // Inner corner buffers and reflected chevrons show the turn from
        // either approach, even when the street beyond the gate is bright.
        const FVector Inner=P(1.63,1.63,0.);
        const FVector Axis=(East+Face).GetSafeNormal(),Side=Right(Axis);
        const FVector Arrow=Inner+Axis*3.2+Up(4.62);
        City.Box(Arrow,FVector(.53,9.82,2.81),Ink,EMat::Metal,Axis,true);
        City.Text(Arrow+Axis*.32,Axis,TEXT("<<<   >>>"),1.02,Amber);
        City.Pole(Inner+Axis*3.,Arrow,.17,.17,Steel,6);
        for(int32 I=-2;I<=2;++I)
            City.Loose(Inner+Axis*3.34+Side*(I*1.48),EProp::Drum,East);
        for(int32 J=0;J<10;++J)
        {
            const auto Bend=[&](int32 K,double R)
            {
                const double A=K*PI/20.;
                return P(26.-R*FMath::Sin(A),26.-R*FMath::Cos(A),.042);
            };
            for(double R:{9.03,23.06}) City.RoadLine(Bend(J,R),Bend(J+1,R),.23,Amber);
            if(J%2==0) City.RoadLine(Bend(J,16.),Bend(J+1,16.),.18,Pearl);
        }
    }

    void TowerTank(FVector Base)
    {
        const FVector Foot=Base+Up(23.14),Hub=Foot+Up(14.42);
        for(int32 I=0;I<6;++I)
        {
            const FVector A=Az(I*PI/3.)*6.3,B=Az((I+1)*PI/3.)*6.3;
            City.Pole(Foot+A,Hub+A,.38,.32,Ink,6,EMat::Metal);
            City.Pole(Foot+A+Up(.71),Hub+B-Up(.86),.13,.13,Rail,5,EMat::Metal);
            City.Pole(Foot+B+Up(.71),Hub+A-Up(.86),.13,.13,Rail,5,EMat::Metal);
        }
        City.Pole(Hub-Up(1.63),Hub,4.4,8.38,Ink,16,EMat::Metal);
        City.Pole(Hub,Hub+Up(9.87),8.43,8.39,Brass,16);
        City.Pole(Hub+Up(9.87),Hub+Up(13.84),9.2,.07,Teal,16,EMat::Metal);
        for(int32 I=0;I<5;++I)
            City.Pole(Hub+Up(I*2.42),Hub+Up(I*2.42+.24),8.58,8.58,Rail,16,EMat::Metal);
        for(int32 I=0;I<4;++I)
        {
            const FVector Out=Az(I*PI*.5);
            City.Board(Hub+Out*8.61+Up(5.),Out,9.82,4.16,TEXT("07"),Ink,Amber);
        }
        City.D.Wall(Hub+Up(4.1),FVector(13.83,13.83,13.14));
        City.Box(Hub+Up(13.93),FVector(.47,.47,.71),Coral,EMat::Lamp);
    }

    void UtilityBridge(FVector Street)
    {
        // Paired trunk lines in a riveted steel carrier over the elevated tram.
        const FVector A=Street-South*34.,B=Street+South*34.;
        City.Box(Street,FVector(6.11,68.1,.81),Ink,EMat::Metal,East,true);
        City.D.Wall(Street+Up(1.71),FVector(6.23,68.,4.36));
        for(double S:{-1.,1.})
        {
            City.Pole(A+East*(S*1.31)+Up(1.83),B+East*(S*1.31)+Up(1.83),1.14,1.14,S>0.?Brass:Teal,10,EMat::Metal);
            const FVector Start=A+East*(S*3.05);
            City.Pole(Start+Up(4.17),Start+South*68.+Up(4.17),.28,.28,Rail,6,EMat::Metal);
            for(int32 J=0;J<16;++J)
            {
                const FVector P=Start+South*(4.25*J),Q=P+South*4.25;
                City.Pole(P+Up(J%2?4.:.14),Q+Up(J%2?.14:4.),.17,.17,Rail,5,EMat::Metal);
                City.Pole(P,P+Up(4.15),.14,.14,Steel,5,EMat::Metal);
                City.Box(P+Up(.2),FVector(.16,.43,.41),Amber,EMat::Lamp);
                const FVector Tube=P-East*(S*1.74)+Up(1.83);
                City.Pole(Tube,Tube+South*.31,1.23,1.23,Steel,10,EMat::Metal);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector Base=Street+South*(S*31.29);
            for(double T:{-1.,1.})
                City.Pole(Base+East*(T*2.79)-Up(13.29),Base+East*(T*2.79),.52,.46,Rail,6,EMat::Metal);
            City.Box(Base-Up(9.66),FVector(7.39,6.63,4.42),Ink,EMat::Metal);
        }
    }

    void Mill(FVector Base,bool North)
    {
        const FVector Face=North?South:-South;
        const FColor Brick=North?RGB(0x954C39):RGB(0xA15F47),Hue=North?Amber:Aqua;
        MillPass(Base,Face,Hue);
        City.bMasonry=true;
        City.Solid(Base+Up(15.71),FVector(58.,58.,10.95),Brick);
        City.bMasonry=false;
        City.Box(Base+Up(21.15),FVector(59.82,59.82,.76),Cream,EMat::Matte,East,true);
        for(int32 I=0;I<4;++I)
        {
            const FVector Out=Az(I*.5*PI),Along=Right(Out),Front=Base+Out*29.12;
            const bool Opening=(Face|Out)>.9||I==0;
            City.Detail=1;
            for(int32 K=-4;K<=4;++K)
            {
                const FVector Q=Front+Along*(K*6.35);
                const FVector W=Along*2.54;
                City.Quad(Q-W+Up(12.68),Q+W+Up(12.68),Q+W+Up(19.33),Q-W+Up(19.33),Teal,EMat::Glass);
                City.Box(Q+Up(12.51),FVector(5.53,.68,.34),Cream,EMat::Matte,Along,true);
                City.Box(Q+Out*.14+Up(15.73),FVector(5.11,.21,.23),Rail,EMat::Metal,Along);
                for(double V:{-1.32,0.,1.32})
                    City.Box(Q+Out*.13+Along*V+Up(16.01),FVector(.14,.18,6.68),Ink,EMat::Metal,Along);
                if(Opening&&((Q-Front)|(I==0?Face:East))> -3.) continue;
                City.Box(Q+Up(4.52),FVector(4.97,.21,7.86),Rail,EMat::Metal,Along);
                City.Box(Q+Up(8.43),FVector(5.46,.66,.43),Ink,EMat::Metal,Along,true);
                for(int32 J=0;J<7;++J)
                    City.Box(Q+Out*.13+Up(1.84+J*.88),FVector(4.93,.19,.088),Steel,EMat::Metal,Along);
                City.Box(Q+Out*.17+Up(5.32),FVector(3.55,.31,.77),Teal,EMat::Glass,Along);
                if(Opening&&K%2==0)
                    City.Loose(Q+Out*1.61+Up(.01),EProp::Crate,Along);
            }
            City.Detail=0;
            if(Opening)
            {
                const FVector Sign=Front-(I==0?Face:East)*14.68;
                City.Board(Sign+Out*.56+Up(10.47),Out,23.64,3.12,North?TEXT("FOUNDRY   07"):TEXT("RIVER   WORKS"),Ink,Hue);
                Blade(Front-(I==0?Face:East)*23.42+Up(6.33),Out,North?TEXT("STEEL"):TEXT("MILL"),Hue,1.64);
            }
        }
        if(North)
        {
            const FVector Roof=Base+Up(21.44);
            for(int32 I=0;I<5;++I)
            {
                const FVector A=Roof-East*29.12+South*(I*11.62-29.05);
                const FVector B=A+South*11.62,Ridge=B+Up(5.47);
                const FVector Width=East*58.24;
                City.Quad(A,Ridge,Ridge+Width,A+Width,I%2?Rail:Teal,EMat::Metal);
                City.Quad(B+Width,Ridge+Width,Ridge,B,Azure,EMat::Glass);
                City.Tri(A,B,Ridge,Brick);
                City.Tri(A+Width,Ridge+Width,B+Width,Brick);
                City.Pole(Ridge,Ridge+Width,.22,.22,Cream,5);
                for(int32 J=0;J<=10;++J)
                {
                    const FVector Shift=Width*(J*.10);
                    City.Pole(B+Shift,Ridge+Shift,.16,.16,Ink,5,EMat::Metal);
                }
                City.D.Floor(A,A+Width,Ridge+Width,Ridge);
            }
            for(double S:{-1.,1.})
            {
                const FVector Root=Roof-South*14.27+East*(S*13.32);
                const double H=S>0.?43.65:57.4;
                for(int32 K=0;K<8;++K)
                {
                    const double T=K/8.,U=(K+1)/8.;
                    City.Pole(Root+Up(T*H),Root+Up(U*H),5.12-T*2.14,5.12-U*2.14,
                              K<4?Brick:K%2?Cream:Wine,12);
                }
                City.Pole(Root+Up(H-.27),Root+Up(H+.61),3.18,3.29,Rail,12,EMat::Metal);
                City.Ring(Root+Up(H+.61),0.,3.29,Ink,12);
                City.Box(Root+East*2.99+Up(H+.88),FVector(.72,.59,.61),Coral,EMat::Lamp);
                City.D.Wall(Root+Up(H*.5),FVector(6.18,6.18,H));
            }
            UtilityBridge(Base+South*59.-East*9.2+Up(30.96));
        }
        else
        {
            City.Solid(Base+Up(22.33),FVector(51.5,52.6,1.71),Rail,EMat::Metal);
            TowerTank(Base+East*10.6+South*5.83);
            for(int32 I=-1;I<=1;++I)
            {
                const FVector Ridge=Base-East*13.+South*(I*11.)+Up(24.23);
                City.Box(Ridge,FVector(13.2,8.12,2.19),Steel,EMat::Metal);
                for(double S:{-1.,1.})
                    City.Ring(Ridge+East*(3.22*S)+Up(1.14),.14,2.33,Ink,10);
            }
        }
    }


    void Orrery(FVector Base)
    {
        const FVector Hub=Base+Up(15.49);
        City.Pole(Base,Base+Up(.81),8.94,8.42,Ink,42,EMat::Metal);
        City.Pole(Base+Up(.82),Base+Up(1.05),8.42,8.36,Aqua,42,EMat::Lamp);
        City.Ring(Base+Up(1.05),0.,8.37,Dark,42);
        City.Pole(Base+Up(1.05),Base+Up(6.74),3.84,1.69,Steel,16,EMat::Metal);
        for(int32 I=0;I<3;++I)
            City.Pole(Base+Up(4.71+I*.71),Base+Up(4.95+I*.71),3.05-.2*I,3.03-.2*I,Amber,16,EMat::Lamp);
        City.D.Wall(Base+Up(3.55),FVector(4.33,4.33,7.1));
        City.D.Wall(Hub,FVector(14.41,14.41,14.41));
        for(int32 I=0;I<24;++I)
        {
            const FVector F=Az((I+.5)*PI/12.);
            City.D.Wall(Base+F*8.32+Up(.49),FVector(2.42,.82,1.02),Right(F));
        }
        if(!City.Owner) return;
        // The lacquered globe turns inside fixed copper rings. Bands and
        // storm eyes are drawn on the sphere so they travel with its surface.
        City.Detail=5;
        City.PropKey=City.D.Attractions.Add({nullptr,Hub,0.,0.,.117});
        const auto Planet=[&](int32 I,int32 J)
        {
            const double Latitude=(J-12)*PI/24.,Longitude=I*PI/20.;
            const double Cos=FMath::Cos(Latitude);
            const double Tide=Cos*.069*FMath::Sin(3.*Longitude+2.*Latitude);
            const double Radius=8.42*FMath::Cos(Latitude+Tide);
            return Az(Longitude)*Radius+Up(8.42*FMath::Sin(Latitude+Tide));
        };
        const FColor Palette[]={RGB(0x395B94),Teal,Azure,RGB(0x71AAAD),RGB(0x72C6C3),Pearl,Azure,Teal,
            RGB(0xD39358),RGB(0xDEA569),Cream,RGB(0x83CABA),Azure,Teal,RGB(0x2D587B),
            RGB(0x5899C9),Pearl,RGB(0xCE7F51),Cream,Teal,Azure,RGB(0x6279AF),Teal,Rail};
        for(int32 J=0;J<24;++J)
            for(int32 I=0;I<40;++I)
            {
                const FColor Hue=Shade(Palette[J],.98+.071*FMath::Cos(I*.5+J*1.3));
                City.Quad(Planet(I,J),Planet(I+1,J),Planet(I+1,J+1),Planet(I,J+1),Hue,EMat::Gloss);
            }
        City.Detail=0;
        const FVector Axis=(East+Up(.36)).GetSafeNormal();
        const FVector Across=(South+Up(.22)-East*.0792).GetSafeNormal();
        const auto Orbit=[&](int32 I,double Rad)
        {
            const double Angle=I*PI/32.;
            return Hub+(Axis*FMath::Cos(Angle)+Across*FMath::Sin(Angle))*Rad;
        };
        for(int32 I=0;I<64;++I)
        {
            City.Quad(Orbit(I,10.2),Orbit(I+1,10.2),Orbit(I+1,13.92),Orbit(I,13.92),Brass,EMat::Metal);
            City.Pole(Orbit(I,14.),Orbit(I+1,14.),.159,.159,Amber,6,EMat::Lamp);
            City.Pole(Orbit(I,15.13),Orbit(I+1,15.13),.107,.107,Aqua,5,EMat::Lamp);
            City.Pole(Orbit(I,10.14),Orbit(I+1,10.14),.19,.19,Cream,6);
        }
        for(double S:{-1.,1.})
        {
            City.D.StreetLight(Hub+Up(12.3)+East*(7.1*S),S<0.?Aqua:Cream,1264.f,38.f,INDEX_NONE,true);
            City.D.StreetLight(Hub-East*(18.4*S),S<0.?Rose:Aqua,687.f,31.f,INDEX_NONE,true);
        }
    }

    void DriftFloor(FVector Base)
    {
        const FVector Ground=Base+Up(.028);
        const FColor Tarmac=RGB(0x475363),Rubber=RGB(0x2B384B);
        for(int32 I=0;I<80;++I)
        {
            const FVector F=Az(I*PI/40.),G=Az((I+1)*PI/40.);
            City.Quad(Ground+F*8.62,Ground+F*28.88,Ground+G*28.88,Ground+G*8.62,Tarmac,EMat::Road);
            City.D.Floor(Ground+F*8.62,Ground+F*28.88,Ground+G*28.88,Ground+G*8.62);
            for(int32 J=0;J<4;++J)
            {
                const auto Mark=[&](int32 K)
                {
                    return 15.2+J*2.31+1.28*FMath::Cos(K*PI*.05+J*1.21);
                };
                if((I+9*J)%32<7) continue;
                City.RoadLine(Ground+F*Mark(I)+Up(.016),Ground+G*Mark(I+1)+Up(.016),.28,Rubber);
            }
            if(I%2==0)
                City.RoadLine(Ground+F*19.92+Up(.029),Ground+G*19.92+Up(.029),.24,Pearl);
            if(I<11||I>29)
                City.Quad(Ground+F*27.11+Up(.025),Ground+F*28.23+Up(.025),
                         Ground+G*28.23+Up(.025),Ground+G*27.11+Up(.025),I%2?Ink:Aqua);
            City.Quad(Ground+F*9.37+Up(.025),Ground+F*10.42+Up(.025),
                     Ground+G*10.42+Up(.025),Ground+G*9.37+Up(.025),I%2?Amber:Dark);
        }
        City.Ring(Ground+Up(.042),11.61,.19,Amber,80,EMat::Lamp);
        City.Ring(Ground+Up(.048),26.32,.19,Steel,80);
        for(double S:{-1.,1.})
        {
            const FVector Entry=Base+East*(S*11.4)+South*31.+Up(.038);
            for(double V:{-1.,1.})
                City.RoadLine(Entry+East*(V*6.1),Entry+East*(V*6.1)+South*13.6,.26,Aqua);
            City.Paint(Entry+South*9.44,-South,TEXT("DRIFT"),1.72,Pearl);
            for(int32 J=0;J<4;++J)
                City.Loose(Entry+East*(S*(8.4+J*1.81)),EProp::Cone);
        }
    }

    void OrbitHall(FVector Base)
    {
        DriftFloor(Base);
        Orrery(Base);
        // A clear-span glazed vault. Keep the entire south elevation open
        // to the street, including both entry and exit lanes at ground level.
        const double Width=31.8;
        const FVector Front=Base+South*31.;
        const FVector Back=Base-South*31.;
        const auto Roof=[&](int32 I,double Y,double Increase=0.)
        {
            const double A=I*PI/28.;
            return Base+South*Y+East*((Width+Increase)*FMath::Cos(A))+Up(9.4+(27.2+Increase)*FMath::Sin(A));
        };
        for(double S:{-1.,1.})
        {
            const FVector Mid=Base+East*(S*Width);
            City.Solid(Mid+Up(4.73),FVector(1.31,62.,9.46),Teal,EMat::Glass);
            City.Box(Mid+Up(1.34),FVector(1.67,62.,2.68),Ink);
            City.Box(Mid+Up(9.42),FVector(1.77,62.,.67),Steel,EMat::Metal,East,true);
            City.Box(Mid+Up(2.64),FVector(1.83,62.,.21),Aqua,EMat::Lamp);
            for(int32 J=0;J<9;++J)
            {
                const FVector Q=Mid+South*((J-4)*7.75);
                City.Pole(Q,Q+Up(9.41),.96,.89,Pearl,8);
                City.Pole(Q-East*(S*.99)+Up(1.28),Q-East*(S*.99)+Up(8.81),.12,.12,Amber,5,EMat::Lamp);
            }
            City.Board(Mid+East*(S*1.49)+Up(7.17),East*S,33.8,4.46,TEXT("ORBIT   HALL"),Ink,Aqua);
            Blade(Front+East*(S*30.91)+Up(.84),South,TEXT("ORBIT"),S>0.?Aqua:Amber,2.26);
            City.Loose(Front+East*(S*30.88)+South*5.74+Up(.01),EProp::Urn,East,TEXT(""),Rose);
        }
        City.Solid(Back+Up(4.72),FVector(63.63,1.48,9.44),Ink,EMat::Metal);
        City.Box(Back+South*.91+Up(3.3),FVector(63.64,.52,.33),Amber,EMat::Lamp);
        City.Box(Back+South*.91+Up(4.11),FVector(63.64,.52,.19),Aqua,EMat::Lamp);
        City.Board(Back+South*1.11+Up(7.13),South,26.98,3.97,TEXT("AURORA   /   01"),Ink,Aqua);
        for(int32 I=0;I<28;++I)
        {
            const FVector A=Roof(I,-31.),B=Roof(I,31.),C=Roof(I+1,31.),D=Roof(I+1,-31.);
            City.Quad(A,B,C,D,I%3?RGB(0x1E465D):Azure,I%3?EMat::Glass:EMat::Metal);
            City.D.Floor(A,D,C,B);
            City.Tri(A,D,Back+Up(9.34),I%4?Rail:Teal);
            City.Pole(A,D,.47,.47,Steel,6,EMat::Metal);
            City.Pole(B,C,1.02,1.02,Pearl,8);
            City.Pole(B+South*1.08,C+South*1.08,.26,.26,I%4?Aqua:Amber,6,EMat::Lamp);
            if(I%4==0)
            {
                City.Pole(A,B,.37,.37,Brass,6,EMat::Metal);
                City.Pole(A-Up(.49),B-Up(.49),.12,.12,Aqua,5,EMat::Lamp);
            }
            for(int32 J=-3;J<=3;++J)
            {
                const FVector L=Roof(I,J*7.75),R=Roof(I+1,J*7.75);
                City.Pole(L,R,.58,.58,J%2?Rail:Pearl,6);
                if(J%2==0)
                    City.Pole(Roof(I,J*7.75,-.71),Roof(I+1,J*7.75,-.71),.12,.12,Amber,5,EMat::Lamp);
            }
        }
        City.D.Wall(Back+Up(17.11),FVector(52.84,1.38,17.46));
        City.D.Wall(Back+Up(28.91),FVector(34.8,1.28,9.88));
        for(double S:{-1.,1.})
            City.Pole(Front+East*(S*12.5)+Up(34.4),Front+East*(S*12.5)+Up(28.4),.24,.24,Ink,6,EMat::Metal);
        City.Board(Front+South*.18+Up(28.16),South,31.37,5.26,TEXT("ORBIT   HALL"),Dark,Aqua);
    }

    void Cinema(FVector Base)
    {
        // Stepped auditorium, brass fins and a two-sided roof blade are
        // the first landmark on the drive east from the motor gallery.
        City.bMasonry=true;
        City.Solid(Base+Up(9.7),FVector(56.,55.,19.4),Wine);
        City.bMasonry=false;
        City.Solid(Base-South*3.+Up(21.37),FVector(49.,43.,4.16),Cream);
        City.Solid(Base-South*5.+Up(25.13),FVector(39.,34.,3.47),Ink,EMat::Metal);
        City.Roof(Base-South*5.+Up(26.91),FVector(39.,34.,26.91),1);
        for(int32 I=0;I<4;++I)
        {
            const FVector Out=Az(I*PI*.5),Along=Right(Out);
            const FVector Front=Base+Out*(I%2?27.57:28.07);
            City.Box(Front+Up(1.01),FVector(55.36,.31,2.04),Rail,EMat::Metal,Along);
            City.Box(Front+Up(19.23),FVector(57.19,1.3,.86),Cream,EMat::Matte,Along,true);
            City.Box(Front+Out*.7+Up(19.03),FVector(57.,.12,.22),Coral,EMat::Lamp,Along);
            const bool Entry=I==1;
            for(int32 J=-3;J<=3;++J)
            {
                const FVector Post=Front+Along*(J*7.);
                if(Entry && FMath::Abs(J)<3)
                {
                    City.Box(Post+Out*.29+Up(11.06),FVector(7.02,1.04,22.12),Ink,EMat::Metal,Along);
                    City.ShopGlass(Post+Out*.84-Along*3.31+Up(.17),Post+Out*.84+Along*3.31+Up(.17),4.65,Teal,1);
                    for(double K:{-1.,1.})
                    {
                        const FVector Q=Post+Out*.91+Along*(K*3.43);
                        City.Box(Q+Up(11.11),FVector(.21,.46,22.3),Brass,EMat::Metal,Along);
                        City.Box(Q+Out*.25+Up(14.79),FVector(.11,.12,14.27),Amber,EMat::Lamp,Along);
                    }
                }
                else
                {
                    City.Box(Post+Up(10.14),FVector(5.16,.18,13.38),Ink,EMat::Metal,Along);
                    City.Box(Post+Out*.21+Up(10.14),FVector(4.82,.17,12.92),J%2?Teal:Wine,EMat::Matte,Along);
                    Disc(Post+Out*.37+Up(12.9),Out,1.77,J%2?.32:1.77,J%2?Amber:Rose);
                    for(int32 K=0;K<4;++K)
                    {
                        const FVector C=Post+Out*.4+Up(6.1+.43*K);
                        City.Box(C,FVector(3.7-.55*K,.11,.14),K%2?Coral:Cream,EMat::Matte,Along);
                    }
                }
            }
        }
        const FVector Front=Base+South*28.63;
        const FVector Trim=Front+South*2.74+Up(5.64);
        City.Box(Trim,FVector(41.46,6.84,1.85),Dark,EMat::Metal,East,true);
        for(int32 J=0;J<3;++J)
            City.Box(Trim+Up((J-1)*.68),FVector(41.77,7.11,.16),J==1?Amber:Rose,EMat::Lamp,East,true);
        for(double S:{-1.,1.})
        {
            const FVector Side=Trim+East*(20.96*S);
            City.Board(Side,East*S,6.67,1.71,TEXT("NOW"),Wine,Cream);
            for(double K:{4.1,9.8,15.5})
            {
                const FVector Q=Trim+East*(S*K)-Up(.992);
                City.Box(Q,FVector(3.84,.91,.11),Cream,EMat::Lamp,East,true);
                if(City.Owner) City.D.StreetLight(Q-Up(.14),Amber,143.f,15.f);
            }
        }
        City.Board(Trim+South*3.68,South,32.15,1.84,TEXT("MIDNIGHT   /   THE   LAST   LAP"),Ink,Cream);
        City.Text(Front+South*.39+Up(10.24),South,TEXT("SUNSET"),3.71,Coral);
        const FVector Sun=Front+South*.48+Up(17.4);
        Disc(Sun,South,4.05,.21,Amber);
        Disc(Sun,South,3.36,3.36,Coral);
        for(int32 J=0;J<6;++J)
            City.Box(Sun+South*.08-Up(.37+J*.48),FVector(6.62-.49*J,.12,.21),Ink,EMat::Metal,East);
        for(double S:{-1.,1.})
        {
            Blade(Front+East*(22.*S)-South*.89+Up(4.9),South,TEXT("CINEMA"),Amber,2.02);
            for(int32 J=0;J<4;++J)
                City.Box(Front+East*(S*(24.+J*.8))-South*1.01+Up(10.27-J*.49),
                         FVector(.59,.86,20.54-J*.98),Cream);
        }
    }

    void MarketBridge(FVector Street)
    {
        // The crescent and suspended gallery form a landmark visible down
        // Sunset. All transverse members clear the pavement by over 13 m.
        const FVector Hub=Street+Up(13.78);
        City.Box(Hub,FVector(9.81,62.12,1.12),Ink,EMat::Metal,East,true);
        City.Box(Hub+Up(5.89),FVector(9.8,62.1,.62),Cream,EMat::Matte,East,true);
        City.Box(Hub+Up(3.04),FVector(8.61,62.,5.12),Teal,EMat::Glass,East,true);
        City.D.Wall(Hub+Up(2.81),FVector(9.57,62.1,6.74));
        for(double S:{-1.,1.})
        {
            const FVector Face=East*S;
            const FVector Center=Hub+Face*4.82;
            City.Box(Center+Up(.16),FVector(.38,62.19,.22),Amber,EMat::Lamp);
            City.Box(Center+Up(5.93),FVector(.38,62.19,.24),Aqua,EMat::Lamp);
            const auto Arch=[&](int32 I)
            {
                const double V=I/15.;
                return Center+Up(3.52+21.5*(1.-V*V))+South*(V*30.04);
            };
            const int32 Count=15;
            for(int32 J=-Count;J<=Count;++J)
            {
                const FVector A=Arch(J);
                const FVector P=Center+South*(J*2.);
                City.Box(P-Face*.21+Up(3.04),FVector(.38,.13,5.26),Cream,EMat::Matte);
                if(J<Count)
                {
                    const FVector B=Arch(J+1);
                    City.Pole(A,B,.77,.77,Pearl,8);
                    City.Pole(A+Face*.81,B+Face*.81,.162,.162,Coral,6,EMat::Lamp);
                    City.Pole(A-Up(.97),B-Up(.97),.28,.28,Brass,6,EMat::Metal);
                }
                if(J%2==0)
                {
                    City.Pole(A,P+Up(6.),.178,.178,Brass,5,EMat::Metal);
                    City.Box(A+Face*.89,FVector(.29,.49,.56),Amber,EMat::Lamp);
                }
                if(S>0.&&J%5==0)
                    City.Pole(A,A-East*9.64,.29,.29,Rail,6,EMat::Metal);
            }
            City.Board(Center+Face*.48+Up(2.98),Face,33.76,4.87,TEXT("SUNSET  MARKET"),Ink,Amber);
            for(double Dir:{-1.,1.})
            {
                const FVector Sun=Center+South*(Dir*22.16)+Face*.34+Up(3.05);
                Disc(Sun,Face,2.13,.22,Coral);
                Disc(Sun,Face,1.56,1.56,Amber);
                for(int32 J=0;J<4;++J)
                    City.Box(Sun+Face*.12-Up(.19+.36*J),FVector(.14,3.23-.31*J,.18),Ink);
            }
        }
        for(int32 J=-3;J<=3;++J)
        {
            const FVector C=Hub+South*(J*7.8)-Up(.72);
            City.Box(C,FVector(7.81,.34,.18),Amber,EMat::Lamp,East,true);
            if(J%2==0&&City.Owner) City.D.StreetLight(C-Up(.23),RGB(0xFFEAB0),835.f,28.f);
        }
    }

    void Bazaar(FVector Base,FVector Face,bool North)
    {
        const FVector Along=-Right(Face);
        static const TCHAR* Fruit[]={TEXT("CITRUS"),TEXT("MANGO"),TEXT("LIMES"),TEXT("DATES")};
        const FColor Tint[]={Coral,Teal,RGB(0xBF5442),RGB(0x307590)};
        const FVector Edge=Base+Face*37.94+Up(.01);
        City.Detail=1;
        for(int32 J=0;J<4;++J)
        {
            const double Shift=J<2?-22.+J*5.5:16.5+(J-2)*5.5;
            const int32 Type=(J+(North?0:2))%4;
            const FVector Cart=Edge+Along*Shift;
            City.Loose(Cart,EProp::Barrow,Along,Fruit[Type],Tint[Type]);
            City.Loose(Cart-Along*2.28-Face*.82,EProp::Crate,Along);
            if(City.Owner) City.D.StreetLight(Cart+Up(3.8),RGB(0xFFA95B),83.f,11.f);
        }
        for(double S:{-1.,1.})
        {
            const FVector Root=Edge+Along*(S*24.8)+Face*2.54;
            const FVector End=Base+Along*(S*7.01)+Face*29.78+Up(7.12);
            City.Pole(Root,Root+Up(5.43),.084,.08,Rail,6,EMat::Metal);
            const auto Cord=[&](int32 J)
            {
                const double T=J/19.;
                return FMath::Lerp(Root+Up(5.26),End,T)-Up(5.47*T*(1.-T));
            };
            for(int32 J=0;J<19;++J)
            {
                const FVector A=Cord(J),B=Cord(J+1);
                City.Pole(A,B,.027,.027,Ink,4);
                const FVector Tail=(A+B)*.5+Face*.37-Up(1.03);
                City.Tri(FMath::Lerp(A,B,.083),FMath::Lerp(A,B,.917),Tail,
                         J%4==0?Rose:J%4==1?Amber:J%4==2?Aqua:Pearl);
            }
        }
        City.Detail=0;
    }

    void Market(FVector Base,bool North)
    {
        const FVector Face=North?South:-South;
        const FColor Hue=North?Amber:Aqua;
        Arcade(Base,28.9,Hue,Cream,TEXT("SUNSET   /   MARKET"),North?1:3);
        Bazaar(Base,Face,North);
        Bazaar(Base,-East,!North);
        City.Solid(Base+Up(15.79),FVector(57.2,57.2,14.01),North?Azure:Teal,EMat::Glass);
        City.Box(Base+Up(22.78),FVector(59.28,59.28,1.19),Cream,EMat::Matte,East,true);
        const double Extent=North?24.3:22.6;
        const int32 Floors=North?6:9;
        const FVector High=Base+Up(23.29)-Face*(North?3.1:5.);
        City.Solid(High+Up(Floors*2.1),FVector(2.*Extent,2.*Extent,Floors*4.2),North?Teal:Azure,EMat::Glass);
        for(int32 I=0;I<4;++I)
        {
            const FVector Out=Az(I*.5*PI),Along=Right(Out);
            const FVector Front=Base+Out*28.69;
            const bool Lane=(Out|Face)>.9;
            for(int32 K=-7;K<=7;++K)
            {
                if(Lane&&FMath::Abs(K)<2) continue;
                const FVector Pillar=Front+Along*(K*4.02);
                City.Box(Pillar+Up(15.58),FVector(.58,1.42,13.96),K%2?Brass:Cream,EMat::Matte,Along);
                if(K%2==0)
                    City.Box(Pillar+Up(15.58)+Out*.77,FVector(.16,.17,12.74),Hue,EMat::Lamp,Along);
            }
            for(int32 K=0;K<Floors;++K)
            {
                const double Half=Extent+(K%3?.54:1.47);
                const FVector Shelf=High+Out*(Extent+.43)+Up(4.2*K+.16);
                City.Box(Shelf,FVector(Half*2.,(Half-Extent)*2.+1.,.44),K%3?Pearl:Brass,EMat::Matte,Along,true);
                if(K%3==0)
                    City.Box(Shelf+Out*2.43,FVector(Half*2.,.18,.14),Hue,EMat::Lamp,Along);
            }
            const FVector Crest=High+Out*(Extent+.22);
            for(int32 K=-3;K<=3;++K)
            {
                const FVector Q=Crest+Along*(K*(Extent-.34)/3.);
                City.Box(Q+Up(2.1*Floors),FVector(.49,.82,4.2*Floors),Cream,EMat::Matte,Along);
            }
            if(I==2)
            {
                City.Board(Front+Out*.93+Up(16.),Out,36.,4.5,North?TEXT("CRESCENT"):TEXT("NIGHT   MARKET"),Ink,Hue);
                Blade(Front+Along*(North?-21.:21.)+Up(4.4),Out,North?TEXT("HOTEL"):TEXT("CAFE"),Hue,1.86);
            }
        }
        const FVector Roof=High+Up(Floors*4.2);
        City.Solid(Roof,FVector(2.*Extent+2.,2.*Extent+2.,.96),Cream);
        City.Roof(Roof+Up(.5),FVector(2.*Extent,2.*Extent,48.),1);
        City.Solid(Roof-Face*5.+Up(1.88),FVector(22.,16.,3.5),Ink,EMat::Metal);
        if(North) MarketBridge(Base+South*59.);
    }

    void Exchange(FVector Base)
    {
        Arcade(Base,29.84,Aqua,Pearl,TEXT("BEACON  EXCHANGE"),2);
        constexpr int32 Count=36;
        constexpr double Pitch=4.16;
        const auto Axis=[&](double K)
        {
            const double T=K/Count;
            return Base+Up(8.73+K*Pitch)+South*(4.6*FMath::Sin(T*PI));
        };
        const auto Point=[&](double I,double K)
        {
            const double T=K/Count;
            const double Width=24.86-.109*K+2.82*FMath::Cos(T*PI*2.);
            const double Radius=Width*(1.+.128*FMath::Sin(I*PI*.5));
            return Axis(K)+Az(I*PI/6.+T*1.69)*Radius;
        };
        FRandomStream Rooms(171093);
        for(int32 J=0;J<Count;++J)
        {
            const bool Belt=J%6==0;
            for(int32 I=0;I<12;++I)
            {
                const FVector A=Point(I,J),B=Point(I+1,J),C=Point(I+1,J+1),D=Point(I,J+1);
                const FVector Out=(A+B-2.*Axis(J)).GetSafeNormal2D();
                const FColor Tint=I%4==0?Azure:I%2?Teal:RGB(0x365A74);
                City.Quad(A,B,C,D,Tint,EMat::Glass);
                const FVector BF=Out*.08;
                City.Quad(A+BF,B+BF,FMath::Lerp(B,C,Belt?.24:.075)+BF,
                    FMath::Lerp(A,D,Belt?.24:.075)+BF,Belt?Pearl:Rail);
                const FVector U=(A-Axis(J)).GetSafeNormal2D(),V=(D-Axis(J+1)).GetSafeNormal2D();
                if(I%2==0)
                {
                    City.Pole(A+U*.09,D+V*.09,.59,.59,Pearl,6);
                    if(I%4==0)
                        City.Pole(A+U*.73,D+V*.73,.19,.19,Aqua,5,EMat::Lamp);
                }
                else City.Pole(A,D,.23,.23,Brass,5,EMat::Metal);
                if(Belt) City.Pole(A+BF*3.,B+BF*3.,.12,.12,Aqua,5,EMat::Lamp);
                for(int32 L=0;L<3;++L)
                {
                    if(Rooms.FRand()>.31f) continue;
                    const auto Window=[&](double U0,double V0)
                    {
                        return FMath::Lerp(FMath::Lerp(A,B,U0),FMath::Lerp(D,C,U0),V0)+Out*.19;
                    };
                    const double Min=(L+.12)/3.,Max=(L+.87)/3.;
                    City.Detail=3;
                    City.Quad(Window(Min,.35),Window(Max,.35),Window(Max,.78),Window(Min,.78),
                        L==2?RGB(0x82A8BA):RGB(0xDDAB76),EMat::Lamp);
                    City.Detail=0;
                }
            }
            if(J%6==0)
            {
                const double Radius=FVector::Dist2D(Axis(J+3),Point(0.,J+3));
                const FVector F=Az(1.69*(J+3)/Count);
                const FVector Body=Axis(J+3);
                City.D.Wall(Body,FVector(Radius*1.71,Radius*1.36,6.*Pitch),F);
                City.D.Wall(Body,FVector(Radius*1.72,Radius*1.36,6.*Pitch),Right(F));
            }
        }
        const FVector Top=Axis(Count);
        for(int32 I=0;I<12;++I)
        {
            const FVector A=Point(I,Count),B=Point(I+1,Count);
            const FVector C=Top+(A-Top)*.64+Up(7.9),D=Top+(B-Top)*.64+Up(7.9);
            City.Quad(A,B,D,C,Ink,EMat::Metal);
            City.Pole(A,C,.42,.31,Aqua,5,EMat::Lamp);
            City.Pole(A,B,.36,.36,Pearl,6);
            City.Pole(C,D,.41,.41,Amber,6,EMat::Lamp);
            City.Tri(C,D,Top+Up(8.02),Rail,EMat::Metal);
        }
        City.D.Wall(Top+Up(3.95),FVector(26.8,26.8,7.9));
        City.Pole(Top+Up(7.9),Top+Up(26.6),3.26,.16,Steel,8,EMat::Metal);
        City.Pole(Top+Up(26.6),Top+Up(28.5),.36,.23,Rose,7,EMat::Lamp);
        Blade(Base-South*29.84+East*18.+Up(5.7),-South,TEXT("BEACON"),Aqua,1.71);
    }

    void Sails(FVector Base)
    {
        Arcade(Base,28.47,Amber,Cream,TEXT("MARINER"),3);
        for(int32 Wing=0;Wing<2;++Wing)
        {
            const FVector Face=East*(Wing?1.:-1.);
            const FVector Center=Base+Face*13.82+Up(8.79);
            const int32 Floors=Wing?22:28;
            const auto Point=[&](double Side,double Layer,double Along)
            {
                const double T=Layer/Floors;
                const double Reach=26.72-42.2*T*T;
                const double Y=FMath::Lerp(-27.12,Reach,Along);
                return Center+Face*(Side*(11.44-3.7*T))+South*(Wing?-Y:Y)+Up(Layer*3.89);
            };
            for(int32 J=0;J<Floors;++J)
            {
                for(double S:{-1.,1.})
                {
                    const FVector A=Point(S,J,0.),B=Point(S,J,1.),C=Point(S,J+1,1.),D=Point(S,J+1,0.);
                    City.Quad(A,B,C,D,Wing?RGB(0x396E83):RGB(0x457CA4),EMat::Glass);
                    const FVector Out=Face*(.13*S);
                    City.Quad(A+Out,B+Out,FMath::Lerp(B,C,.11)+Out,FMath::Lerp(A,D,.11)+Out,Pearl);
                    City.Pole(B,C,1.04,1.04,Pearl,7);
                    City.Pole(A,D,.59,.59,Brass,6,EMat::Metal);
                    City.Pole(B+Out*9.,C+Out*9.,.17,.17,Amber,5,EMat::Lamp);
                    for(int32 K=1;K<=3;++K)
                    {
                        const double V=K*.25;
                        const FVector Start=FMath::Lerp(A,B,V)+Out,End=FMath::Lerp(D,C,V)+Out;
                        City.Pole(Start,End,K==2?.32:.14,K==2?.32:.14,K==2?Cream:Steel,5);
                    }
                    if(J%4==0)
                        City.Pole(A+Out*4.,B+Out*4.,.14,.14,Wing?Aqua:Amber,5,EMat::Lamp);
                }
                for(double Y:{0.,1.})
                {
                    const FVector A=Point(-1.,J,Y),B=Point(1.,J,Y),C=Point(1.,J+1,Y),D=Point(-1.,J+1,Y);
                    City.Quad(A,B,C,D,Y>.5?Teal:Ink,Y>.5?EMat::Glass:EMat::Metal);
                    City.Pole(A,B,.41,.41,Pearl,5);
                }
                if(J%2==0)
                {
                    const FVector A=Point(-1.,J+1.,0.),B=Point(1.,J+1.,1.);
                    City.D.Wall((A+B)*.5,FVector(FMath::Abs(B.X-A.X),FMath::Abs(B.Y-A.Y),7.78));
                }
            }
            const FVector A=Point(-1.,Floors,0.),B=Point(1.,Floors,1.);
            const FVector Tip=(A+B)*.5;
            City.Solid(Tip,FVector(17.4,13.9,1.07),Pearl);
            City.Pole(Tip,Tip+Up(10.8),1.45,.18,Brass,7,EMat::Metal);
            City.Box(Tip+Up(10.85),FVector(.76,.76,1.16),Coral,EMat::Lamp);
        }
        Blade(Base-East*28.47-South*19.+Up(5.98),-East,TEXT("PIER"),Amber,2.27);
    }
};
}

bool FCity::Skyline(FVector Base)
{
    const int32 X=FMath::RoundToInt(Base.X),Y=FMath::RoundToInt(Base.Y);
    FSunsetLots Site(*this);
    if(X==-59&&Y==-459) Site.Cinema(Base);
    else if(X==59&&(Y==-459||Y==-341)) Site.Market(Base,Y==-459);
    else if(X==-141&&Y==-141) Site.Exchange(Base);
    else if(X==259&&Y==-141) Site.Sails(Base);
    else if(X==-459&&(Y==141||Y==259)) Site.Mill(Base,Y==141);
    else if(X==459&&Y==-59) Site.OrbitHall(Base);
    else return false;
    return true;
}
}
