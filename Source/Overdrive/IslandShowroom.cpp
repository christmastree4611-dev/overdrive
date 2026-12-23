#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FGallery
{
    FCity& City;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Ink=RGB(0x162738),Slate=RGB(0x33485D),White=RGB(0xECF0EE),Silver=RGB(0x9DAEBD);
    const FColor Glass=RGB(0x2A556A),Lime=RGB(0xD8F94C),Ice=RGB(0x45F6D5),Orange=RGB(0xFC4B28);
    explicit FGallery(FCity& InCity):City(InCity) {}

    void Frame()
    {
        // Two drive-in openings, with a clear line from the north entrance
        // to the service bay. The west side remains visible from the street.
        City.Slab(FVector(-59.,-341.,4.09),FVector(60.,50.,.18),RGB(0x637481),EMat::Gloss);
        City.Slab(FVector(-55.,-377.,4.09),FVector(17.,22.,.18),Slate,EMat::Road);
        City.Slab(FVector(-20.5,-341.,4.09),FVector(17.,14.,.18),Slate,EMat::Road);
        City.Solid(FVector(-88.55,-341.,12.),FVector(.85,50.,15.65),Slate);
        City.Solid(FVector(-59.,-316.42,12.),FVector(60.,.85,15.65),Slate);
        for(double Y:{-357.,-325.})
        {
            City.Solid(FVector(-29.42,Y,10.71),FVector(.85,17.97,13.02),Glass,EMat::Glass);
            for(int32 I=-2;I<=2;++I)
                City.Box(FVector(-29.5,Y+I*3.56,10.71),FVector(1.12,.21,13.03),Silver,EMat::Metal);
        }
        for(double X:{-88.,-64.86,-45.14,-29.88})
        {
            City.Solid(FVector(X,-365.,11.29),FVector(1.23,1.27,14.4),Ink);
            City.Box(FVector(X,-365.67,10.31),FVector(.24,.12,11.81),Ice,EMat::Lamp);
        }
        City.Solid(FVector(-37.4,-365.41,9.52),FVector(14.84,.6,10.66),Glass,EMat::Glass);
        for(double X:{-42.31,-37.4,-32.49})
            City.Box(FVector(X,-365.47,9.52),FVector(.16,.84,10.65),Silver,EMat::Metal);
        // High fascia and overhanging illuminated eaves on the street faces.
        City.Solid(FVector(-59.,-365.,17.1),FVector(60.,2.,5.66),Ink);
        City.Solid(FVector(-29.8,-341.,17.1),FVector(1.76,50.,5.66),Ink);
        City.Box(FVector(-59.,-367.2,14.18),FVector(62.,6.16,.45),White,EMat::Matte,East,true);
        City.Box(FVector(-27.9,-341.,14.18),FVector(5.8,52.,.45),White,EMat::Matte,East,true);
        City.Box(FVector(-59.,-370.31,14.08),FVector(62.,.21,.31),Ice,EMat::Lamp);
        City.Box(FVector(-24.94,-341.,14.08),FVector(.21,52.,.31),Lime,EMat::Lamp);
        City.Text(FVector(-59.,-366.13,17.19),-South,TEXT("AURORA / MOTOR GALLERY"),2.37,White);
        City.Text(FVector(-28.86,-341.,17.19),East,TEXT("GALLERY    01"),2.68,Ice);
        City.Text(FVector(-37.4,-365.8,11.),-South,TEXT("WORKS"),2.02,Lime);
        City.Text(FVector(-37.4,-365.8,8.8),-South,TEXT("PORT AURORA"),.85,White);
        City.Box(FVector(-59.,-366.14,19.39),FVector(60.,.26,.36),Ice,EMat::Lamp);
        City.Box(FVector(-28.83,-341.,19.39),FVector(.26,50.,.36),Lime,EMat::Lamp);

        // Open skylights over the car gallery. Recessed beams cast changing
        // shadows across the floor and retain room for a third-person camera.
        for(const auto& Span:{FVector(-85.,8.,0.),FVector(-60.,18.,0.),FVector(-36.,14.,0.)})
        {
            const FVector C(Span.X,-341.,19.64),Size(Span.Y,50.,.82);
            City.Box(C,Size,Ink,EMat::Matte,East,true);
            City.D.Wall(C,Size);
            for(double S:{-1.,1.})
            {
                const FVector Strip=C+East*(S*(Span.Y*.5-.39));
                City.Box(Strip-Up(.53),FVector(.24,48.,.21),White,EMat::Lamp,East,true);
            }
        }
        for(int32 I=0;I<8;++I)
        {
            const FVector C(-59.,-365.+I*6.86,19.15);
            City.Box(C,FVector(59.,.41,.65),Slate,EMat::Metal,East,true);
            City.D.Wall(C,FVector(59.,.41,.65));
        }
        for(double X:{-63.25,-46.75})
        {
            City.RoadLine(FVector(X,-388.,4.21),FVector(X,-364.,4.21),.27,White);
            for(int32 J=0;J<7;++J)
            {
                const double Y=-385.+J*3.19;
                City.Box(FVector(X,Y,4.23),FVector(.48,.94,.078),Ice,EMat::Lamp);
            }
        }
        for(double Y:{-347.65,-334.35})
            City.RoadLine(FVector(-29.,Y,4.21),FVector(-12.,Y,4.21),.32,White);
        for(int32 J=0;J<3;++J)
            for(double S:{-1.,1.})
            {
                const FVector Tip(-55.,-383.+J*5.,4.224);
                City.Stripe(Tip,Tip-South*2.14+East*(S*4.02),.51,Ice);
            }
        City.Paint(FVector(-55.,-361.,4.207),South,TEXT("WELCOME"),1.78,White);
        City.Paint(FVector(-20.,-341.,4.216),East,TEXT("EXIT"),2.46,Lime);
        for(int32 J=0;J<6;++J)
            City.Stripe(FVector(-65.,-358.+J*6.,4.198),FVector(-30.,-358.+J*6.,4.198),.052,Silver);
        for(int32 J=0;J<6;++J)
            City.Stripe(FVector(-62.+J*6.,-365.,4.198),FVector(-62.+J*6.,-319.,4.198),.052,Silver);
    }

    void Cars()
    {
        constexpr int32 Sides=48;
        const FColor Colors[]={Ice,Lime,Orange};
        for(int32 I=0;I<3;++I)
        {
            const FVector P=FShowroom::Stand(I),Console=FShowroom::Switch(I);
            const FColor Accent=Colors[I];
            const double Radius=5.12;
            City.Pole(P-Up(.22),P-Up(.05),5.62,5.53,Ink,Sides,EMat::Metal);
            City.Ring(P-Up(.046),Radius,.42,Slate,Sides,EMat::Metal);
            City.Ring(P-Up(.04),5.27,.17,Accent,Sides,EMat::Lamp);
            City.Ring(P-Up(.164),5.68,.077,White,Sides);
            City.Ring(P-Up(.164),5.91,.046,White,Sides);
            for(int32 K=0;K<Sides;++K)
            {
                const FVector U=Az(K*2.*PI/Sides),V=Az((K+1)*2.*PI/Sides);
                City.D.Face(P,P+U*5.52,P+V*5.52,ESurface::Asphalt);
                if(K%4==0)
                    City.Quad(P+U*5.98-Up(.16),P+V*5.98-Up(.16),P+V*6.24-Up(.16),P+U*6.24-Up(.16),Accent);
            }
            City.Detail=10;
            City.PropKey=I;
            const FVector Origin=FVector::ZeroVector;
            for(int32 K=0;K<Sides;++K)
            {
                const FVector U=Az(K*2.*PI/Sides),V=Az((K+1)*2.*PI/Sides);
                City.Tri(Origin,U*Radius,V*Radius,RGB(0x445462),EMat::Gloss);
                if(K%12<5)
                    City.Quad(U*4.74+Up(.012),U*5.+Up(.012),V*5.+Up(.012),V*4.74+Up(.012),Accent,EMat::Lamp);
            }
            City.Ring(Up(.015),4.46,.06,Silver,Sides,EMat::Metal);
            for(double S:{-1.,1.})
            {
                const FVector Tip=East*4.19+Up(.017);
                City.Stripe(Tip,Tip-East*.52+South*(S*.64),.17,White);
                City.Stripe(-East*3.1+South*S+Up(.012),East*3.1+South*S+Up(.012),.10,Slate);
            }
            City.Detail=0;
            // Raised circular luminaire on three slender suspension stays.
            const FVector Halo=P+Up(8.1);
            City.Ring(Halo,4.14,.62,White,Sides,EMat::Lamp);
            City.Pole(Halo,Halo+Up(.53),4.77,4.77,Ink,Sides,EMat::Metal);
            City.Pole(Halo+Up(.07),Halo+Up(.24),4.81,4.81,Accent,Sides,EMat::Lamp);
            City.Ring(Halo+Up(.54),4.14,.64,Silver,Sides);
            for(int32 K=0;K<3;++K)
            {
                const FVector Start=Halo+Az(K*PI*2./3.)*4.4;
                City.Pole(Start,Start+Up(6.75),.065,.065,Slate,5,EMat::Metal);
            }
            City.D.StreetLight(Halo-Up(.23),White,685.f,16.f,INDEX_NONE,true);
            City.Solid(Console+Up(.64),FVector(.68,1.38,1.28),Ink,EMat::Metal);
            City.Box(Console+Up(1.29),FVector(.74,1.45,.14),Accent,EMat::Lamp);
            City.Box(Console+Up(1.65),FVector(.4,1.34,.62),Ink);
            const FString Label=FString::Printf(TEXT("0%d"),I+1);
            City.Text(Console+East*.215+Up(1.66),East,*Label,.43,White);
            City.Text(Console-East*.215+Up(1.66),-East,*Label,.43,White);
            City.Ring(Console+Up(.033),1.31,.098,Accent,24,EMat::Lamp);
            City.Paint(Console+East*2.48+Up(.04),-East,*Label,1.34,White);
            const FVector Mark(-88.03,P.Y,10.7+1.06*I);
            City.Text(Mark,East,*Label,3.57,Accent);
            City.Box(Mark+Up(3.85),FVector(.13,11.63,.29),Accent,EMat::Lamp);
        }
    }

    void Workshop()
    {
        const FVector Bay=FShowroom::Garage();
        City.Quad(Bay-East*6.-South*7.+Up(.012),Bay+East*6.-South*7.+Up(.012),
                  Bay+East*6.+South*7.+Up(.012),Bay-East*6.+South*7.+Up(.012),Ink,EMat::Metal);
        for(double S:{-1.,1.})
        {
            const FVector Edge=East*(S*5.95);
            City.Stripe(Bay+Edge-South*7.+Up(.04),Bay+Edge+South*7.+Up(.04),.26,Lime,EMat::Lamp);
            City.Stripe(Bay+South*(S*7.)-East*6.+Up(.04),Bay+South*(S*7.)+East*6.+Up(.04),.26,Lime,EMat::Lamp);
            City.Stripe(Bay+East*S-South*4.+Up(.05),Bay+East*S+South*4.+Up(.05),.81,Slate);
            City.Stripe(Bay+East*S-South*4.+Up(.064),Bay+East*S+South*4.+Up(.064),.09,Silver);
            const FVector Pillar=Bay+East*(5.69*S);
            City.Solid(Pillar+Up(2.53),FVector(.66,1.2,5.06),Slate,EMat::Metal);
            City.Box(Pillar+Up(4.26),FVector(.76,1.26,.64),Orange);
            City.Box(Pillar-East*(S*.36)+Up(2.12),FVector(.16,.74,3.64),White,EMat::Lamp);
        }
        for(int32 J=-3;J<=3;++J)
        {
            const FVector C=Bay+South*8.28+East*(2.1*J);
            City.Solid(C+Up(.62),FVector(2.03,1.04,1.24),J%2?Orange:Slate);
            City.Box(C+Up(1.26),FVector(2.08,1.13,.09),Silver,EMat::Metal);
            for(int32 K=0;K<5;++K)
                City.Box(C-South*.54+Up(.33+K*.19),FVector(1.52,.09,.047),White);
            City.Box(C+Up(2.54),FVector(2.01,.62,1.55),Ink,EMat::Gloss);
            City.Box(C-South*.31+Up(2.76),FVector(1.86,.074,.059),Lime,EMat::Lamp);
        }
        City.Board(Bay+South*8.64+Up(4.35),-South,17.,1.61,TEXT("SERVICE / 01"),Slate,Lime);
        City.Paint(Bay-South*9.9+Up(.051),South,TEXT("GARAGE"),1.76,White);
        City.D.StreetLight(Bay+Up(8.),White,740.f,15.f,INDEX_NONE,true);
    }

    void Balcony()
    {
        // The visible stair nosings meet a continuous walkable profile. At
        // 19.5 cm rise per tread the discrepancy is under ten centimetres.
        const FVector Foot(-85.,-346.,4.18),Top(-85.,-330.,10.42),W=East*1.82;
        City.D.Floor(Foot-W,Foot+W,Top+W,Top-W);
        for(int32 I=0;I<32;++I)
        {
            const FVector Mid=FMath::Lerp(Foot,Top,(I+.5)/32.);
            City.Box(Mid-Up(.10),FVector(3.64,.50,.2),Slate,EMat::Metal,East,true);
            City.Box(Mid-South*.232-Up(.04),FVector(3.57,.066,.054),I%4?Silver:Ice,I%4?EMat::Metal:EMat::Lamp);
            if(I%2==0)
                for(double S:{-1.,1.})
                    City.Pole(Mid+W*S,Mid+W*S+Up(.98),.048,.044,Silver,5);
            if(I>2)
            {
                const double H=Mid.Z-4.55;
                City.Solid(Mid-Up(H*.5+.37),FVector(3.59,.50,H),Ink,EMat::Matte,East,false);
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector Start=Foot+W*S,End=Top+W*S;
            City.Pole(Start+Up(1.),End+Up(1.),.087,.087,Silver,6);
            for(int32 K=0;K<8;++K)
            {
                const FVector P=FMath::Lerp(Start,End,(K+.5)/8.);
                City.D.Wall(P,FVector(.17,2.01,2.64),East,false);
            }
        }
        const auto Slab=[&](FVector Center,double Length,double Width)
        {
            const FVector Size(Length,Width,.36);
            City.Box(Center,Size,Slate,EMat::Matte,East,true);
            City.D.Wall(Center,Size);
            City.Box(Center-Up(.196),FVector(Length-.17,Width-.17,.042),White,EMat::Matte,East,true);
        };
        Slab(FVector(-85.,-327.,10.24),4.18,6.);
        Slab(FVector(-72.,-320.,10.24),32.,8.);
        const auto Rail=[&](FVector A,FVector B)
        {
            const double Length=FVector::Dist(A,B);
            const FVector Axis=(B-A)/Length;
            City.Pole(A+Up(1.08),B+Up(1.08),.087,.087,Silver,6);
            City.Pole(A+Up(.42),B+Up(.42),.036,.036,Ice,5,EMat::Lamp);
            const int32 N=FMath::CeilToInt(Length/1.6);
            for(int32 K=0;K<=N;++K)
            {
                const FVector P=FMath::Lerp(A,B,double(K)/N);
                City.Pole(P,P+Up(1.1),.054,.054,Ink,5);
            }
            City.D.Wall((A+B)*.5+Up(.51),FVector(Length,.12,1.08),Axis,false);
        };
        Rail(FVector(-82.98,-329.96,10.42),FVector(-82.98,-324.,10.42));
        Rail(FVector(-82.98,-324.,10.42),FVector(-56.,-324.,10.42));
        Rail(FVector(-56.,-324.,10.42),FVector(-56.,-316.,10.42));
        City.Board(FVector(-70.,-317.04,13.7),-South,19.,3.6,TEXT("DRIVERS CLUB"),Ink,Ice);
        City.Paint(FVector(-85.,-348.7,4.22),South,TEXT("UP"),1.25,Ice);
        for(int32 I=0;I<3;++I)
        {
            const FVector Chair(-78.+I*8.,-318.5,10.42);
            City.Solid(Chair+Up(.28),FVector(5.38,1.32,.56),I==1?Orange:Ink);
            City.Box(Chair+South*.52+Up(.77),FVector(5.38,.20,.72),I==1?Orange:Ink);
            City.Solid(Chair-South*2.35+Up(.2),FVector(3.,1.03,.41),Ink);
            City.Box(Chair-South*2.35+Up(.43),FVector(3.14,1.14,.13),Silver,EMat::Gloss);
        }
        City.D.StreetLight(FVector(-68.,-321.,17.9),White,308.f,12.f,INDEX_NONE,true);
    }
};
}

void FCity::Showroom()
{
    FGallery Gallery(*this);
    Gallery.Frame();
    Gallery.Cars();
    Gallery.Workshop();
    Gallery.Balcony();
}
}
