#include "IslandBelvederePrivate.h"

namespace OD::Aurora::Belvedere
{
namespace
{
struct FClub
{
    FDowns& Palette;
    FCity& City;
    FIslandData& Land;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Porcelain=RGB(0xEEE4CC),Chalk=RGB(0xC5AE85),Green=RGB(0x145544),Pine=RGB(0x102D2E);
    const FColor Copper=RGB(0xA86F48),Brass=RGB(0xD9B369),Red=RGB(0xBD3728),Night=RGB(0x192832);
    const FColor Light=RGB(0xFFE8AC),Glass=RGB(0x33666B),Chrome=RGB(0xBFC9C8);

    void Streamline(FVector C,double Length,double Width,double Height,FColor Hue,EMat Surface)
    {
        const double Span=.5*(Length-Width),R=Width*.5;
        City.Box(C,FVector(2.*Span,Width,Height),Hue,Surface,East,true);
        for(double S:{-1.,1.})
        {
            const FVector End=C+East*(S*Span),Z=Up(Height*.5);
            for(int32 J=0;J<12;++J)
            {
                const FVector A=End+Az(PI*(S>0.?-.5:.5)+PI*J/12.)*R;
                const FVector B=End+Az(PI*(S>0.?-.5:.5)+PI*(J+1)/12.)*R;
                City.Quad(A-Z,B-Z,B+Z,A+Z,Hue,Surface);
                City.Tri(End+Z,A+Z,B+Z,Hue,Surface);
                City.Tri(End-Z,B-Z,A-Z,Hue,Surface);
            }
        }
    }

    void Dial(FVector O,FVector F,double R)
    {
        const FVector L=-Right(F);
        City.Pole(O,O+F*.23,R,R*.91,Brass,36,EMat::Metal);
        City.Pole(O+F*.23,O+F*.27,R*.91,.01,Porcelain,36);
        for(int32 I=0;I<12;++I)
        {
            const double Angle=I*PI/6.;
            const FVector D=L*FMath::Sin(Angle)+Up(FMath::Cos(Angle));
            City.Pole(O+F*.28+D*R*.68,O+F*.28+D*R*.84,.144,.126,Night,5);
        }
        City.Pole(O+F*.31,O+F*.31+L*(R*.59)+Up(R*.29),.17,.092,Pine,5);
        City.Pole(O+F*.35,O+F*.35-L*(R*.43)+Up(R*.32),.21,.119,Night,5);
        City.Pole(O+F*.39,O+F*.39+L*(R*.207)-Up(R*.81),.064,.044,Red,4);
        City.Pole(O+F*.37,O+F*.54,.28,.22,Red,9);
    }

    void Tower()
    {
        // Projecting observation rooms above a glazed public gallery.
        const FVector O(6868.,1030.,32.);
        City.Slab(FVector(6887.,1043.,31.15),FVector(205.,83.,1.7),Chalk);
        Land.Wall(O+Up(4.51),FVector(49.61,14.81,9.44),East,false);
        City.bMasonry=true;
        City.Box(O+Up(4.81),FVector(47.74,14.71,9.71),Porcelain);
        City.bMasonry=false;
        Streamline(O+Up(.39),52.,17.4,.82,Green,EMat::Matte);
        Streamline(O+Up(5.84),53.,18.6,.61,Brass,EMat::Metal);
        Streamline(O+Up(7.54),51.7,17.7,2.81,Glass,EMat::Glass);
        Streamline(O+Up(9.4),53.7,19.22,1.07,Porcelain,EMat::Matte);
        Streamline(O+Up(10.02),54.3,19.48,.196,Light,EMat::Lamp);
        City.Box(O+Up(17.41),FVector(12.42,13.62,15.13),Green);
        City.Box(O+Up(24.15),FVector(14.21,15.41,1.04),Porcelain);
        City.Box(O+Up(25.58),FVector(13.43,14.68,1.86),Pine);
        City.Box(O+Up(26.82),FVector(16.28,17.22,.63),Brass,EMat::Metal,East,true);
        City.Box(O+Up(29.01),FVector(15.4,16.21,3.92),Glass,EMat::Glass,East,true);
        City.Box(O+Up(31.01),FVector(17.51,18.72,.82),Porcelain,EMat::Matte,East,true);
        for(int32 K=0;K<4;++K)
            City.Box(O+Up(31.87+K*.83),FVector(11.22-2.11*K,12.42-2.11*K,.83),K%2?Green:Porcelain);
        City.Pole(O+Up(34.41),O+Up(46.74),.236,.084,Brass,8,EMat::Metal);
        City.Box(O+Up(46.89),FVector(.39,.39,.53),Red,EMat::Lamp);
        for(double D:{-1.,1.})
        {
            const FVector Out=South*D;
            const FVector Side=O+Out*7.4;
            for(int32 K=-6;K<=6;++K)
            {
                const FVector Bay=Side+East*(K*3.45);
                City.Box(Bay+Up(3.22),FVector(3.16,.212,3.44),Glass,EMat::Glass);
                City.Box(Bay+Out*.13+Up(4.62),FVector(3.33,.316,.144),Brass,EMat::Metal);
                City.Box(Bay+Out*1.47+Up(7.54),FVector(.149,.198,2.89),Brass,EMat::Metal);
            }
            City.Box(Side+Out*1.47+Up(3.41),FVector(18.27,.72,3.6),Green);
            City.Text(Side+Out*1.89+Up(3.45),Out,TEXT("MOTOR  CLUB"),1.56,Light);
            for(double Sign:{-1.,1.})
            {
                const FVector Roof=O+Out*7.12+East*(Sign*5.71)+Up(17.19);
                City.Box(Roof,FVector(1.06,1.3,15.07),Porcelain);
                City.Box(Roof+Out*.683,FVector(.191,.088,14.58),Light,EMat::Lamp);
                City.Box(O+Out*8.12+East*(Sign*6.83)+Up(29.01),FVector(.32,.34,4.),Green);
            }
            Dial(O+Out*6.95+Up(17.37),Out,4.72);
            Dial(O+East*(D*6.43)+Up(17.37),East*D,4.66);
            City.Text(O+Out*7.41+Up(25.6),Out,TEXT("1931"),1.24,Light);
            City.Text(O+East*(6.81*D)+Up(25.6),East*D,TEXT("B A C"),1.19,Light);
        }
    }

    void TimingLine()
    {
        using B=FBelvedere;
        const FVector O(B::StripeX,B::MainY,B::GradeZ);
        for(int32 K=-17;K<17;++K)
            for(int32 J=0;J<3;++J)
            {
                const FVector A=O+East*(.751*(J-1))+South*(.75*K)+Up(.092);
                City.Stripe(A,A+South*.752,.752,(K+J)&1?Palette.White:Night);
            }
        for(int32 K=0;K<22;++K)
        {
            const double Side=K%2?1.:-1.;
            const FVector Base=O+East*(2.82-9.*(K/2))+South*(Side*2.05)+Up(.087);
            City.Stripe(Base-South*1.75,Base+South*1.75,.204,Porcelain);
            for(double D:{-1.,1.})
            {
                const FVector Tip=Base+South*(D*1.65);
                City.Stripe(Tip,Tip-East*(K<2?1.59:4.27),.194,Porcelain);
            }
            City.Paint(Base+South*(Side*3.63)-East*.87,East,*FString::FromInt(K+1),1.15,Porcelain);
        }
        for(double Side:{-1.,1.})
        {
            const FVector Leg=O+South*(Side*20.12);
            City.Solid(Leg+Up(6.),FVector(1.93,1.84,12.32),Green);
            City.Box(Leg+Up(1.31),FVector(2.91,2.74,2.87),Porcelain);
            for(double T:{-1.,1.})
            {
                City.Box(Leg+East*(T*.97)+Up(6.41),FVector(.19,.28,8.24),Light,EMat::Lamp);
                City.Pole(Leg+East*(T*.82)+Up(6.1),O+South*(Side*13.)+East*(T*.82)+Up(10.7),.248,.242,Brass);
            }
            City.Pole(Leg+Up(12.),Leg+Up(16.),.093,.081,Chrome,6);
            City.Quad(Leg+Up(15.9),Leg+East*3.21+Up(15.63),Leg+East*3.21+Up(14.24),Leg+Up(14.57),Red);
        }
        City.Box(O+Up(10.61),FVector(1.86,43.12,2.86),Green,EMat::Matte,East,true);
        City.Box(O+Up(12.26),FVector(2.3,43.91,.49),Porcelain,EMat::Matte,East,true);
        City.Box(O+Up(9.11),FVector(2.,43.49,.21),Light,EMat::Lamp,East,true);
        City.StartBoard(O+Up(8.19),1);
        for(double D:{-1.,1.})
        {
            const FVector F=East*D;
            City.Text(O+Up(10.64)+F*.947,F,TEXT("BELVEDERE  DOWNS"),1.53,Light);
            for(double Side:{-1.,1.})
            {
                for(int32 K=0;K<3;++K)
                {
                    const FVector Bar=O+South*(Side*16.94)+Up(10.1+K*.53)+F*.987;
                    City.Box(Bar,FVector(.164,4.36+K*.62,.18),Brass,EMat::Metal);
                }
            }
        }
        if(City.Owner) Land.StreetLight(O+Up(7.27),Light,1230.f,28.f);
    }

    void RaceBays()
    {
        using B=FBelvedere;
        const FVector O(6435.,1052.,32.);
        Streamline(O+Up(7.22),221.,22.76,.59,Porcelain,EMat::Matte);
        Streamline(O+Up(7.64),221.72,23.12,.212,Brass,EMat::Metal);
        Streamline(O+Up(9.21),218.,19.07,3.18,Glass,EMat::Glass);
        Streamline(O+Up(10.97),222.,23.05,.447,Porcelain,EMat::Matte);
        Streamline(O+Up(11.37),219.33,21.1,.37,Green,EMat::Matte);
        for(int32 K=0;K<=B::Count;++K)
        {
            const FVector Base=O+East*((K-8)*13.);
            City.bMasonry=true;
            City.Solid(Base+Up(3.41),FVector(.681,18.31,6.83),Chalk,EMat::Matte,East,false);
            City.bMasonry=false;
            for(double D:{-1.,1.})
            {
                const FVector Out=South*D;
                City.Box(Base+Out*9.26+Up(3.41),FVector(.876,.548,6.86),Porcelain);
                City.Box(Base+Out*9.66+Up(3.63),FVector(.58,.348,4.03),Green);
                City.Box(Base+Out*9.96+Up(3.77),FVector(.202,.29,2.97),Light,EMat::Lamp);
                if(K==B::Count) continue;
                const FVector Bay=Base+East*6.5;
                City.Box(Bay+Out*9.37+Up(6.08),FVector(12.16,.86,1.82),Green,EMat::Matte,East,true);
                City.Box(Bay+Out*9.76+Up(5.21),FVector(12.19,.28,.17),Brass,EMat::Metal);
                City.Text(Bay+Out*9.86+Up(6.12),Out,*FString::Printf(TEXT("B  %02d"),K+1),1.041,Light);
                for(int32 Mullion=0;Mullion<4;++Mullion)
                    City.Box(Bay+East*((Mullion-1.5)*3.25)+Out*9.57+Up(9.21),FVector(.137,.146,3.37),Porcelain);
                City.Box(Bay+Out*6.77+Up(6.81),FVector(8.1,.23,.13),Light,EMat::Lamp,East,true);
            }
            if(K==B::Count) continue;
            const FVector Center=Base+East*6.5;
            for(double S:{-1.,1.})
            {
                const FVector Tool=Center+East*(S*5.35);
                City.Solid(Tool+Up(.64),FVector(1.26,4.73,1.31),S>0.?Green:Red,EMat::Metal);
                City.Box(Tool+Up(1.33),FVector(1.32,4.82,.11),Chrome,EMat::Metal);
                City.Detail=2;
                for(int32 I=0;I<4;++I)
                    City.Box(Tool-East*(S*.65)+Up(.37+I*.241),FVector(.1,4.52,.054),Chrome,EMat::Metal);
                for(int32 I=0;I<3;++I)
                {
                    const FVector Rim=Tool+South*(3.49+I*.442)+Up(.461);
                    City.Pole(Rim-South*.205,Rim+South*.205,.468,.468,Night,10,EMat::Rubber);
                    City.Pole(Rim-South*.206,Rim-South*.22,.285,.001,Chrome,9,EMat::Metal);
                }
                City.Detail=0;
                City.Stripe(Center+East*(S*4.11)-South*8.6+Up(.037),
                            Center+East*(S*4.11)+South*9.4+Up(.037),.167,Porcelain);
            }
            if(City.Owner) Land.StreetLight(Center+Up(5.44)-South*9.77,Light,706.f,19.f);
        }
        for(double D:{-1.,1.})
        {
            const FVector Side=South*D;
            City.Box(O+Side*9.83+Up(9.46),FVector(44.28,.34,2.88),Green);
            City.Text(O+Side*10.03+Up(9.48),Side,TEXT("BELVEDERE  AUTOMOBILE  CLUB"),1.49,Light);
            for(int32 K=-5;K<=5;++K)
            {
                const FVector Foot=O+East*(18.11*K)+Side*6.13+Up(11.48);
                City.Pole(Foot,Foot+Up(6.1),.112,.061,Chrome,5);
                City.Quad(Foot+Up(5.9),Foot+East*2.94+Up(5.22),
                          Foot+East*2.94+Up(3.62),Foot+Up(4.3),K%2?Red:Green);
                City.Quad(Foot+Up(4.34),Foot+East*2.94+Up(3.66),
                          Foot+East*2.94+Up(3.41),Foot+Up(4.09),Porcelain);
            }
        }
    }

    void Display()
    {
        // An unobstructed eighteen metre centre aisle connects both rows
        // to the public road west of the club. Keep exhibit bays walkable.
        const FVector O(6420.,1140.,32.);
        for(double D:{-1.,1.})
        {
            const FVector Back=South*D;
            const FVector End=O+Back*28.;
            City.Stripe(End-East*46.+Up(.048),End+East*46.+Up(.048),.334,Brass);
            for(int32 K=0;K<5;++K)
            {
                const FVector P=O+East*((K-2)*10.)+Back*16.;
                const FVector L=P-East*4.2,A=P+East*4.2;
                const FColor Hue=K%2?Porcelain:Chalk;
                City.Quad(L-South*7.+Up(.029),A-South*7.+Up(.029),
                          A+South*7.+Up(.029),L+South*7.+Up(.029),Green);
                for(double S:{-1.,1.})
                {
                    const FVector Edge=P+East*(S*4.18)+Up(.052);
                    City.Stripe(Edge-South*7.,Edge+South*7.,.163,Hue);
                    for(double Y:{-1.,1.})
                    {
                        const FVector Tip=Edge+South*(Y*6.91);
                        City.Stripe(Tip,Tip-East*(S*2.11),.169,Hue);
                    }
                }
                City.Paint(P-Back*6.09+Up(.052),Back,*FString::Printf(TEXT("%02d"),(D>0.?6:1)+K),1.27,Light);
            }
            const FVector Board=O+Back*31.07;
            for(double S:{-1.,1.})
            {
                const FVector Leg=Board+East*(11.43*S);
                City.Solid(Leg+Up(2.63),FVector(.41,.41,5.31),Pine,EMat::Metal);
                City.Box(Leg+Up(5.33),FVector(.65,.64,.39),Brass,EMat::Metal);
                City.Box(Leg+Up(5.83),FVector(.49,.49,.53),Light,EMat::Lamp);
                City.Pole(Leg+Up(4.86),Leg-Back*7.83+Up(7.21),.137,.093,Copper,6);
                City.Box(Leg-Back*7.83+Up(7.01),FVector(.62,1.47,.292),Light,EMat::Lamp);
                if(City.Owner) Land.StreetLight(Leg-Back*8.+Up(6.87),Light,1221.f,24.f);
            }
            City.Board(Board+Up(3.38),-Back,22.16,2.86,D>0.?TEXT("CONCOURS"):TEXT("HISTORIC  PADDOCK"),Green,Light);
            City.Text(Board+Back*.164+Up(3.38),Back,TEXT("BELVEDERE  DOWNS"),1.08,Porcelain);
            for(int32 I=0;I<21;++I)
            {
                const FVector Edge=O+Back*9.11-East*(55.+I*12.)+Up(.051);
                City.Stripe(Edge,Edge-East*8.84,.154,Porcelain);
            }
        }
        City.Paint(O-East*78.+Up(.036),East,TEXT("CONCOURS"),2.6,Porcelain);
        City.Paint(O-East*264.+Up(.036),East,TEXT("BELVEDERE"),2.6,Porcelain);
        for(double X:{6132.,6308.,6488.,6660.})
        {
            const FVector P(X,1140.,32.08);
            for(double D:{-1.,1.})
            {
                const FVector Arrow=P+South*(D*4.24),Tail=Arrow+East*(D*3.14);
                City.Stripe(Tail,Arrow-East*(D*3.2),.348,Porcelain);
                for(double S:{-1.,1.})
                    City.Stripe(Tail,Tail-East*(D*1.84)+South*(S*1.21),.36,Porcelain);
            }
        }
    }
};
}

void Clubhouse(FDowns& Venue)
{
    FClub Buildings{Venue,Venue.City,Venue.Land};
    Buildings.Tower();
    Buildings.TimingLine();
    Buildings.RaceBays();
    Buildings.Display();
}
}
