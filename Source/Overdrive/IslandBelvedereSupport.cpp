#include "IslandBelvederePrivate.h"

namespace OD::Aurora::Belvedere
{
namespace
{
struct FSupport
{
    FDowns& V;
    FCity& City;
    FIslandData& Land;
    const FVector E=FVector::ForwardVector,S=FVector::RightVector;
    const FColor Chalk=RGB(0xFFEED0),Sky=RGB(0x679BAB),Cherry=RGB(0xB3342A);
    const FColor Bronze=RGB(0xBD894F),Ink=RGB(0x1B2834),Light=RGB(0xFFE5BC),Teal=RGB(0x255653);
    const FColor Tin=RGB(0xB7C3C0),Black=RGB(0x212528),Olive=RGB(0x687446);

    void Coach(FVector Base,FVector F,FColor Hue,const TCHAR* Team)
    {
        const FVector R=Right(F);
        Land.Wall(Base+F*.84+Up(1.69),FVector(15.11,3.22,3.83),F,false);
        City.Detail=1;
        City.Box(Base+Up(.92),FVector(13.26,2.54,.44),Ink,EMat::Metal,F,true);
        City.Box(Base+Up(2.22),FVector(12.71,3.03,2.46),Hue,EMat::Gloss,F,true);
        City.Box(Base+Up(3.48),FVector(12.85,3.11,.169),Chalk,EMat::Matte,F);
        City.Box(Base+Up(3.62),FVector(12.71,2.56,.19),Chalk,EMat::Matte,F);
        City.Box(Base+F*7.41+Up(1.48),FVector(2.17,2.89,1.24),Hue,EMat::Gloss,F);
        City.Box(Base+F*7.26+Up(2.61),FVector(2.08,2.86,1.12),V.Glass,EMat::Glass,F);
        City.Box(Base+F*7.19+Up(3.24),FVector(2.38,2.91,.21),Chalk,EMat::Matte,F);
        City.Box(Base+F*8.47+Up(1.16),FVector(.21,2.83,.42),Tin,EMat::Metal,F);
        City.Box(Base+F*8.51+Up(1.68),FVector(.067,1.73,.56),Black,EMat::Matte,F);
        City.Box(Base+F*8.328+Up(2.61),FVector(.08,.083,1.09),Tin,EMat::Metal,F);
        City.Box(Base-F*6.391+Up(2.27),FVector(.12,2.38,2.17),Teal,EMat::Matte,F);
        for(int32 I=-4;I<=4;++I)
            City.Box(Base+F*8.568+R*(I*.195)+Up(1.67),FVector(.034,.088,.49),Tin,EMat::Metal,F);
        for(double D:{-1.,1.})
        {
            const FVector Side=R*D;
            const FVector Head=Base+F*8.55+Side*1.121+Up(1.71);
            City.Pole(Head,Head+F*.09,.223,.178,Tin,8,EMat::Metal);
            City.Pole(Head+F*.092,Head+F*.109,.172,.01,Chalk,8,EMat::Lamp);
            City.Box(Base+F*7.26+Side*1.446+Up(2.59),FVector(.109,.096,1.12),Hue,EMat::Gloss,F);
            City.Box(Base+F*7.72+Side*1.68+Up(2.39),FVector(.14,.15,.41),Tin,EMat::Metal,F);
            City.Box(Base+Side*1.538+Up(1.51),FVector(12.76,.086,.174),Chalk,EMat::Matte,F);
            City.Box(Base+Side*1.538+Up(1.74),FVector(12.76,.083,.074),Bronze,EMat::Metal,F);
            City.Box(Base+Side*1.541+Up(3.24),FVector(12.76,.084,.073),Tin,EMat::Metal,F);
            City.Text(Base+Side*1.553+Up(2.57),Side,Team,.771,Chalk,EMat::Matte);
            for(double Axle:{-4.76,-3.34,6.86})
            {
                const FVector Wheel=Base+F*Axle+Side*1.28+Up(.598);
                City.Pole(Wheel-Side*.11,Wheel+Side*.318,.59,.59,Black,14,EMat::Rubber);
                City.Pole(Wheel+Side*.319,Wheel+Side*.367,.589,.431,Black,14,EMat::Rubber);
                City.Pole(Wheel+Side*.367,Wheel+Side*.393,.439,.339,Chalk,14);
                City.Pole(Wheel+Side*.394,Wheel+Side*.523,.339,.013,Tin,14,EMat::Metal);
                City.Pole(Wheel+Side*.491,Wheel+Side*.557,.146,.013,Hue,12,EMat::Gloss);
            }
        }
        City.Detail=0;
    }

    void Tent(FVector O,FColor Hue,const TCHAR* Name)
    {
        const FVector Front=O+S*4.88,Rear=O-S*4.88;
        City.Detail=1;
        for(double Sign:{-1.,1.})
        {
            const FVector Tip=O+E*(Sign*7.11)+Up(5.76);
            const FVector FrontLeg=Front+E*(Sign*7.11),RearLeg=Rear+E*(Sign*7.11);
            for(const FVector& Root:{FrontLeg,RearLeg})
            {
                City.Pole(Root,Root+Up(3.74),.11,.076,V.Steel,6);
                City.Box(Root+Up(.16),FVector(.464,.488,.35),Ink);
                City.Pole(Root+Up(3.74),Tip,.076,.061,Tin,6);
            }
            City.Tri(FrontLeg+Up(3.74),Tip,RearLeg+Up(3.74),Hue);
        }
        for(int32 K=-7;K<7;++K)
        {
            for(const FVector& Edge:{Front,Rear})
            {
                const FVector A=Edge+E*(K*1.017)+Up(3.74);
                const FVector B=O+E*(K*1.017)+Up(5.76);
                const FColor Tone=K%2?Hue:Chalk;
                City.Quad(A,A+E*1.021,B+E*1.021,B,Tone);
                City.Quad(A,B,B+E*1.021,A+E*1.021,Shade(Tone,.86));
                City.Quad(A,A+E*1.021,A+E*1.021-Up(.512),A-Up(.512),Tone);
            }
        }
        City.Box(Rear+Up(1.91),FVector(14.22,.18,3.62),Teal);
        City.Text(Rear+S*.113+Up(2.23),S,Name,.868,Light);
        City.Box(Front-S*.57+Up(3.47),FVector(12.01,.23,.123),Light,EMat::Lamp,E,true);
        City.Box(O+S*1.62+Up(.734),FVector(9.22,1.29,1.48),Hue);
        City.Box(O+S*1.62+Up(1.53),FVector(9.45,1.46,.162),Chalk);
        City.Text(O+S*2.33+Up(.814),S,TEXT("BELVEDERE"),.564,Light);
        for(int32 K=-3;K<=3;++K)
        {
            const FVector P=O+E*(K*1.18)+S*1.63+Up(1.623);
            City.Pole(P,P+Up(.14),.208,.181,Ink,6);
            City.Pole(P+Up(.14),P+Up(.36),.036,.036,Bronze,6,EMat::Metal);
            City.Pole(P+Up(.36),P+Up(.567),.054,.192,Tin,8,EMat::Metal);
        }
        if(City.Owner) Land.StreetLight(O+S*2.11+Up(3.34),Light,389.f,14.f);
        City.Detail=0;
        Land.Wall(O+S*1.62+Up(.734),FVector(9.31,1.36,1.57),E,false);
        Land.Wall(Rear+Up(1.91),FVector(14.31,.244,3.83),E,false);
    }

    void Pavilion(FVector O,FColor Hue)
    {
        // A small period fuel island with enamel pumps and a cantilevered
        // canopy stays clear of the team access and the display aisle.
        City.Slab(O+Up(.074),FVector(20.,3.43,.182),Chalk);
        City.Box(O+Up(5.81),FVector(22.74,11.92,.57),Hue,EMat::Gloss,E,true);
        City.Box(O+Up(6.2),FVector(22.28,11.47,.24),Chalk);
        City.Box(O+Up(5.46),FVector(22.18,11.47,.13),Bronze,EMat::Metal,E,true);
        City.Box(O+Up(6.77),FVector(12.13,1.18,1.56),Teal);
        for(double D:{-1.,1.})
        {
            City.Text(O+S*(D*.618)+Up(6.82),S*D,TEXT("OCTANE  98"),.967,Light);
            const FVector Leg=O+E*(D*9.31);
            City.Solid(Leg+Up(2.72),FVector(.41,.61,5.81),Teal);
            City.Box(Leg+Up(.619),FVector(1.11,1.41,1.34),Black);
            City.Box(Leg+Up(1.32),FVector(1.19,1.48,.19),Bronze,EMat::Metal);
            City.Box(O+S*(D*4.29)+Up(5.24),FVector(14.24,.244,.24),Light,EMat::Lamp,E,true);
            if(City.Owner) Land.StreetLight(O+S*(D*3.73)+Up(4.99),Light,478.f,17.f);
        }
        for(int32 J=-1;J<=1;++J)
        {
            const FVector P=O+E*(J*5.79);
            City.Solid(P+Up(1.34),FVector(1.17,.94,2.38),Hue,EMat::Gloss);
            City.Box(P+Up(1.92),FVector(1.24,1.11,.89),Chalk);
            City.Box(P+Up(2.57),FVector(1.29,1.14,.37),Hue,EMat::Gloss);
            City.Pole(P+Up(2.64),P+Up(3.12),.261,.153,Tin,6);
            City.Pole(P+S*.146+Up(3.41),P-S*.164+Up(3.41),.412,.412,Bronze,14);
            for(double D:{-1.,1.})
            {
                const FVector Face=S*D;
                City.Pole(P+Face*.17+Up(3.41),P+Face*.2+Up(3.41),.393,.006,Light,14,EMat::Lamp);
                City.Box(P+Face*.565+Up(1.96),FVector(.921,.102,.614),Ink);
                City.Text(P+Face*.629+Up(1.96),Face,TEXT("98"),.32,Light);
            }
            const auto Hose=[&](double Angle)
            {
                return P+E*(.93+.283*FMath::Cos(Angle))+Up(1.33+.91*FMath::Sin(Angle));
            };
            for(int32 K=0;K<12;++K) City.Pole(Hose(K*PI/6.),Hose((K+1)*PI/6.),.044,.044,Black,5,EMat::Rubber);
        }
    }

    void Ramps()
    {
        // Gently grade the back of the paddock into the lawns. The
        // arcade entrance and both ends of the centre aisle stay open.
        for(int32 K=0;K<66;++K)
        {
            const FVector A(6126.+K*10.,1180.43,32.),B=A+E*10.;
            const double HeightA=Land.Bed(A.X,A.Y+10.2),HeightB=Land.Bed(B.X,B.Y+10.2);
            const FVector C(B.X,B.Y+10.2,HeightB-.022),D(A.X,A.Y+10.2,HeightA-.022);
            City.Quad(A,B,C,D,V.Lawn);
            Land.Floor(A,B,C,D,ESurface::Grass);
            City.Stripe(A-S*.42+Up(.027),B-S*.42+Up(.027),.225,Chalk);
        }
    }

    void Build()
    {
        Coach(FVector(6201.,1072.,32.),E,Cherry,TEXT("CORSA  RACING"));
        Coach(FVector(6237.,1072.,32.),E,Teal,TEXT("LAUREL  WORKS"));
        Coach(FVector(6616.,1071.,32.),-E,Sky,TEXT("BLUE  TEAM"));
        Coach(FVector(6647.,1071.,32.),-E,Olive,TEXT("BELVEDERE"));
        Tent(FVector(6336.,1094.,32.),Cherry,TEXT("SUPPORT"));
        Tent(FVector(6362.,1094.,32.),Teal,TEXT("ENTRIES"));
        Tent(FVector(6478.,1094.,32.),Teal,TEXT("JUDGES"));
        Tent(FVector(6504.,1094.,32.),Cherry,TEXT("TROPHIES"));
        Pavilion(FVector(6183.,1166.,32.),Cherry);
        Pavilion(FVector(6677.,1166.,32.),Teal);
        Ramps();
        for(double X:{6264.,6582.})
            for(double D:{-1.,1.})
            {
                const FVector O(X,1140.+D*19.4,32.);
                City.Solid(O+Up(.62),FVector(12.27,2.37,1.26),Teal);
                City.Box(O+Up(1.39),FVector(11.73,2.17,.48),Olive);
                for(double Y:{-1.,1.})
                {
                    const FVector P=O+E*(Y*4.74);
                    City.Pole(P+Up(1.12),P+Up(7.91),.119,.078,Ink);
                    City.Box(P+Up(7.97),FVector(.57,.58,.81),Light,EMat::Lamp);
                    City.Box(P+Up(8.51),FVector(.76,.76,.214),Teal);
                    if(City.Owner) Land.StreetLight(P+Up(7.48),Light,1442.f,28.f);
                }
            }
    }
};
}

void Support(FDowns& Venue)
{
    FSupport Grounds{Venue,Venue.City,Venue.Land};
    Grounds.Build();
}
}
