#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FQuarter
{
    FCity& City;
    const FVector Base,Size;
    const int32 Style;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Ink=RGB(0x27384A),Slate=RGB(0x424D57),Trim=RGB(0xE8E4D9),Steel=RGB(0x809196);
    const FColor Coral=RGB(0xF65337),Amber=RGB(0xFFB23B),Mint=RGB(0x28F7CB),Blue=RGB(0x197E93);
    const FColor Glass=RGB(0x2A4C5F),Rose=RGB(0xFF4A86);

    FQuarter(FCity& InCity,FVector Lot,FVector Extent,int32 Type):
        City(InCity),Base(Lot),Size(Extent),Style(Type) {}

    // Only the two street-facing sides need detailed public entrances.
    bool Public(FVector Out) const
    {
        const FVector Street(200.*FMath::RoundToInt(Base.X/200.),200.*FMath::RoundToInt(Base.Y/200.),Base.Z);
        return ((Street-Base)|Out)>0.;
    }

    void Warehouse()
    {
        const FColor Reds[]={RGB(0x9D4931),RGB(0xB0714B),RGB(0x914A40),RGB(0x765649),RGB(0xBC6240)};
        static const TCHAR* Names[]={TEXT("COAST / TOOLS"),TEXT("MASON 09"),TEXT("GRIT"),TEXT("BYLINE"),TEXT("SOUTH MILL")};
        const double H=13.4+2.1*Style+FMath::Min(8.,Size.Z*.14);
        const FVector Roof=Base+Up(H);
        City.bMasonry=true;
        City.Solid(Base+Up(H*.5),FVector(Size.X,Size.Y,H),Reds[Style]);
        City.bMasonry=false;
        City.Box(Roof,FVector(Size.X+1.35,Size.Y+1.35,.84),Ink,EMat::Metal,East,true);
        City.Box(Base+Up(.46),FVector(Size.X+.36,Size.Y+.36,.89),Slate);
        for(int32 I=0;I<4;++I)
        {
            const FVector Out=Az(.5*PI*I),Along=Right(Out);
            const FVector Center=Base+Out*(.5*(I%2?Size.Y:Size.X)+.036);
            const double Half=(I%2?Size.X:Size.Y)*.5;
            const bool Main=Public(Out);
            const int32 Bays=FMath::RoundToInt(Half/4.);
            const double Pitch=2.*Half/Bays;
            City.Detail=1;
            for(int32 J=0;J<Bays;++J)
            {
                const FVector P=Center+Along*((J+.5)*Pitch-Half);
                const double W=Pitch*.34;
                const FVector Sill=P+Up(7.7);
                const FVector Top=P+Up(H-4.1);
                City.Quad(Sill-Along*W,Sill+Along*W,Top+Along*W,Top-Along*W,Glass,EMat::Glass);
                City.Box(Sill-Up(.22),FVector(W*2.+.67,.62,.33),Trim,EMat::Matte,Along,true);
                for(double K:{-1.,0.,1.})
                    City.Box((Sill+Top)*.5+Along*(K*W*.88)+Out*.12,FVector(.12,.16,H-11.7),Ink,EMat::Metal,Along);
                for(int32 K=1;K<4;++K)
                    City.Box(FMath::Lerp(Sill,Top,K*.25)+Out*.15,FVector(W*2.,.19,.12),Slate,EMat::Metal,Along);
                const auto Arch=[&](double A,double Raise)
                {
                    return Top+Along*((W+Raise)*FMath::Cos(A))+Up((1.59+Raise)*FMath::Sin(A));
                };
                for(int32 K=0;K<7;++K)
                {
                    const double A=PI*K/7.,B=PI*(K+1)/7.;
                    City.Tri(Top,Arch(A,0.),Arch(B,0.),Glass,EMat::Glass);
                    City.Quad(Arch(A,0.),Arch(A,.32),Arch(B,.32),Arch(B,0.),Trim);
                }
                if(Main)
                {
                    const FVector Door=P+Out*.07;
                    if(J==1||J==Bays-2)
                    {
                        City.Box(Door+Up(2.68),FVector(W*2.,.31,5.38),Slate,EMat::Metal,Along);
                        for(int32 Slat=0;Slat<10;++Slat)
                            City.Box(Door+Out*.18+Up(.5+Slat*.48),FVector(W*2.,.14,.073),Steel,EMat::Metal,Along);
                        City.Text(Door+Out*.28+Up(3.63),Out,*FString::Printf(TEXT("0%d"),J+1),1.48,Amber);
                    }
                    else
                    {
                        City.ShopGlass(Door-Along*W+Up(.65),Door+Along*W+Up(.65),4.1,Glass,J+Style);
                        City.Box(Door+Up(2.6)+Out*.21,FVector(.11,.24,4.3),Steel,EMat::Metal,Along);
                    }
                }
                else if(J%2==0)
                    City.Box(P+Up(3.76),FVector(W*2.,.29,1.59),Ink,EMat::Metal,Along);
            }
            City.Detail=0;
            if(Main)
            {
                City.Box(Center+Out*1.19+Up(5.46),FVector(Half*1.88,3.52,.31),Ink,EMat::Metal,Along,true);
                City.Board(Center+Out*2.98+Up(6.32),Out,Half*1.25,2.43,Names[Style],Slate,Amber);
                for(double S:{-1.,1.})
                {
                    const FVector Foot=Center+Along*(S*(Half-1.54));
                    City.Pole(Foot,Foot+Up(H-.49),.21,.2,Steel,6,EMat::Metal);
                    City.Pole(Foot+Up(3.74),Foot+Up(5.51)+Out*2.63,.11,.1,Ink,4);
                }
                City.D.StreetLight(Center+Out*2.6+Up(4.9),Amber,116.f,13.f);
            }
        }
        if(Style%2)
        {
            const FVector Tank=Roof+East*10.+South*8.;
            for(int32 I=0;I<4;++I)
            {
                const FVector Foot=Tank+Az(.5*PI*I)*3.4;
                City.Pole(Foot,Foot+Up(6.14),.34,.23,Ink,5);
                City.Pole(Foot,Foot+Up(5.8)+Az(.5*PI*(I+1))*3.4-Az(.5*PI*I)*3.4,.11,.11,Ink,4);
            }
            City.Pole(Tank+Up(5.8),Tank+Up(13.21),4.61,4.61,Reds[Style],15);
            City.Pole(Tank+Up(13.21),Tank+Up(15.),5.,0.,Slate,15,EMat::Metal);
            for(double Z:{6.,8.1,10.4,12.87})
                City.Pole(Tank+Up(Z),Tank+Up(Z+.22),4.73,4.73,Ink,15,EMat::Metal);
            City.D.Wall(Tank+Up(9.61),FVector(8.2,8.2,9.02));
        }
        else
        {
            for(int32 I=-1;I<=1;++I)
            {
                const FVector P=Roof+South*(I*12.),R=East*(Size.X*.37);
                const FVector A=P-South*5.,B=P+South*5.+Up(4.),C=P+South*5.;
                City.Quad(A-R,A+R,B+R,B-R,Steel,EMat::Metal);
                City.Quad(B-R,B+R,C+R,C-R,Glass,EMat::Glass);
                City.Tri(A-R,B-R,C-R,Slate);
                City.Tri(C+R,B+R,A+R,Slate);
                City.D.Floor(A-R,A+R,B+R,B-R);
            }
        }
    }

    void Terrace()
    {
        const FColor Paint[]={RGB(0xF1D7BF),RGB(0xF4E5CE),RGB(0xB6CEC7),RGB(0xC9DACB),RGB(0xE3ADA3)};
        const FColor Garden[]={RGB(0x497242),RGB(0x728D36),RGB(0x9BA73B),RGB(0x4C9558),RGB(0x439784)};
        const int32 Floors=FMath::Clamp(FMath::RoundToInt(Size.Z/4.7),4,9);
        const double H=4.5*Floors+5.4;
        const FVector Cap=Base+Up(H);
        City.Solid(Base+Up(H*.5),FVector(Size.X,Size.Y,H),Paint[Style]);
        City.Box(Cap,FVector(Size.X+2.,Size.Y+2.,.82),Trim,EMat::Matte,East,true);
        City.Solid(Cap+Up(2.11),FVector(Size.X*.45,Size.Y*.57,4.17),Trim);
        City.Solid(Cap+Up(4.3),FVector(Size.X*.52,Size.Y*.64,.52),Slate);
        FRandomStream Plants(FMath::RoundToInt(Base.X*13.+Base.Y*71.));
        for(int32 I=0;I<4;++I)
        {
            const FVector Out=Az(.5*PI*I),Along=Right(Out);
            const FVector Front=Base+Out*((I%2?Size.Y:Size.X)*.5+.08);
            const double Width=I%2?Size.X:Size.Y;
            const bool Main=Public(Out);
            for(int32 J=0;J<Floors;++J)
            {
                const FVector Q=Front+Up(5.4+J*4.5);
                City.Quad(Q-Along*(Width*.422),Q+Along*(Width*.422),Q+Along*(Width*.422)+Up(3.67),
                          Q-Along*(Width*.422)+Up(3.67),Glass,EMat::Glass);
                if(!Main) continue;
                const FVector Balcony=Q+Out*1.13;
                const FColor Color=J%3?Trim:Paint[(Style+2)%5];
                City.Box(Balcony,FVector(Width*.92,3.46,.54),Color,EMat::Matte,Along,true);
                City.Box(Balcony+Out*1.41+Up(.75),FVector(Width*.92,.14,.96),Blue,EMat::Glass,Along);
                City.Box(Balcony+Out*1.41+Up(1.25),FVector(Width*.92,.22,.11),Trim,EMat::Metal,Along);
                City.Detail=1;
                for(int32 K=-3;K<=3;++K)
                {
                    const FVector Post=Q+Along*(K*Width*.127);
                    City.Box(Post+Up(2.14),FVector(.77,.46,4.12),Trim,EMat::Matte,Along);
                    if((K+3+Style+J)%3!=0) continue;
                    const FVector Planter=Post+Out*2.63+Up(.79);
                    City.Box(Planter,FVector(4.6,.83,1.),Trim,EMat::Matte,Along);
                    for(int32 V=-2;V<=2;++V)
                    {
                        const FVector A=Planter+Along*(V*.86)+Out*.46+Up(.55);
                        const FVector Down=Up(Plants.FRandRange(.44f,1.84f));
                        const FColor Leaf=Garden[Plants.RandRange(0,4)];
                        City.Tri(A-Along*.53,A+Along*.53,A-Down+Out*.23,Leaf);
                        City.Tri(A-Along*.62,A+Along*.62,A+Up(.65)-Out*.29,Shade(Leaf,1.17));
                    }
                }
                City.Detail=0;
            }
            if(!Main) continue;
            for(int32 K=-3;K<=3;++K)
            {
                const FVector P=Front+Along*(K*Width*.126);
                City.ShopGlass(P-Along*(Width*.055)+Up(.18),P+Along*(Width*.055)+Up(.18),4.36,Glass,Style+K+3);
                City.Box(P+Out*2.14+Up(2.64),FVector(.52,.52,5.28),Trim);
                City.D.Wall(P+Out*2.14+Up(2.58),FVector(.46,.46,5.2),East,false);
            }
            City.Board(Front+Out*3.21+Up(5.04),Out,21.,2.16,Style%2?TEXT("BOTANICA"):TEXT("CASA / VERDE"),Ink,Trim);
        }
    }

    void Arcade()
    {
        const FColor Paint[]={Rose,Mint,RGB(0x9C67F1),Amber,RGB(0x49ACFF)};
        static const TCHAR* Names[]={TEXT("OPAL"),TEXT("MOTION"),TEXT("PRISM"),TEXT("RELAY"),TEXT("VOLTA")};
        const double H=FMath::Clamp(Size.Z+4.,23.,77.);
        const FColor Hue=Paint[Style],Tint=Paint[(Style+2)%5];
        const FVector Cap=Base+Up(H);
        City.Solid(Base+Up(5.),FVector(Size.X,Size.Y,10.),Ink);
        City.Solid(Base+Up(10.+(H-10.)*.5),FVector(Size.X-7.,Size.Y-7.,H-10.),Glass,EMat::Glass);
        City.Box(Cap,FVector(Size.X-6.,Size.Y-6.,.64),Ink,EMat::Metal,East,true);
        City.Box(Cap+Up(.43),FVector(Size.X-6.24,Size.Y-6.24,.23),Hue,EMat::Lamp);
        for(int32 I=0;I<4;++I)
        {
            const FVector Out=Az(.5*PI*I),Along=Right(Out);
            const FVector Center=Base+Out*((I%2?Size.Y:Size.X)*.5+.05);
            const double Width=I%2?Size.X:Size.Y;
            City.Box(Center+Up(7.85),FVector(Width+.21,.34,.36),Hue,EMat::Lamp,Along);
            for(double K=12.;K<H-1.;K+=4.1)
                City.Box(Center-Out*3.55+Up(K),FVector(Width-7.,.44,.41),Slate,EMat::Matte,Along);
            if(!Public(Out)) continue;
            const FVector Screen=Center+Up(15.56)+Out*.12;
            City.Box(Screen,FVector(Width*.76,1.57,11.47),Ink,EMat::Metal,Along,true);
            City.Box(Screen+Up(5.22),FVector(Width*.77,1.72,.24),Tint,EMat::Lamp,Along);
            City.Box(Screen-Up(5.22),FVector(Width*.77,1.72,.24),Hue,EMat::Lamp,Along);
            City.Text(Screen+Out*.86+Up(.14),Out,Names[Style],Width*.068,Hue);
            for(double S:{-1.,1.})
            {
                const FVector End=Center+Along*(S*(Width*.5-5.18))-Out*3.27;
                City.Box(End+Up((H+10.)*.5),FVector(1.93,.83,H-10.),Slate,EMat::Metal,Along);
                City.Box(End+Up((H+10.)*.5)+Out*.45,FVector(.34,.21,H-10.),Hue,EMat::Lamp,Along);
                for(int32 J=0;J<3;++J)
                {
                    const FVector Mid=Screen+Along*(S*(Width*.235+J*1.8))+Out*.94;
                    for(double K:{-1.,1.})
                        City.Pole(Mid-Up(K*3.13),Mid+Along*(S*1.82),.24,.24,J==1?Hue:Tint,4,EMat::Lamp);
                }
            }
            for(int32 J=-3;J<=3;++J)
            {
                const FVector Door=Center+Along*(J*Width*.125);
                const FVector W=Along*(Width*.056);
                City.ShopGlass(Door-W+Up(.26),Door+W+Up(.26),4.87,Glass,Style+J+3);
                City.Box(Door+W+Out*.24+Up(2.76),FVector(.35,.47,5.37),J%2?Hue:Tint,EMat::Lamp,Along);
            }
            City.Box(Center+Out*1.3+Up(5.32),FVector(Width*.97,3.16,.52),Slate,EMat::Metal,Along,true);
            City.Box(Center+Out*2.86+Up(5.38),FVector(Width*.97,.26,.22),Hue,EMat::Lamp,Along);
            City.D.StreetLight(Center+Out*2.1+Up(4.92),Hue,117.f,16.f);
        }
        City.Roof(Cap+Up(.54),Size-FVector(8.,8.,0.),Style);
    }
};
}

bool FCity::Neighborhood(FVector Base,FVector Size,int32 Style)
{
    FQuarter Block(*this,Base,Size,Style);
    if(Base.X< -450. && Base.Y> -510. && (Base.X< -640.||Style>=3)) Block.Warehouse();
    else if(Base.Y>410.&&FMath::Abs(Base.X)<450.&&Style!=0) Block.Terrace();
    else if(Base.X>450.&&Base.Y> -510.&&(Style%2==0||FMath::Abs(Base.Y)<140.)) Block.Arcade();
    else return false;
    return true;
}
}
