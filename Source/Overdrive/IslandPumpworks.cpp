#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FUtilityYard
{
    FCity& City;
    FIslandData& Data;
    explicit FUtilityYard(FCity& In):City(In),Data(In.D){}
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Red=RGB(0xE95736),Teal=RGB(0x25CCC2),Blue=RGB(0x2578A5),Gold=RGB(0xFFB32F);
    const FColor Ink=RGB(0x222F42),Bolt=RGB(0xA1B4AB),Stone=RGB(0xA99982),Glass=RGB(0x274A5D);
    const FColor Pearl=RGB(0xEEE5D3),Slate=RGB(0x565F69),Soot=RGB(0x354450),Tar=RGB(0x4D5459);

    void Fan(FVector P,double Sign,FColor Tint)
    {
        const FVector Face=South*Sign;
        const auto Rim=[](int32 K)
        {
            const double A=PI*K/18.;
            return FVector(FMath::Cos(A),0.,FMath::Sin(A));
        };
        for(int32 K=0;K<36;++K)
        {
            const FVector A=P+Rim(K)*7.62,B=P+Rim(K+1)*7.62;
            City.Pole(A,B,.51,.51,Soot,6,EMat::Metal);
            City.Pole(A+Face*.47,B+Face*.47,.11,.11,K%6?Tint:Gold,5,EMat::Lamp);
            if(K%6==0)
                City.Pole(A+Face*.52,P+Face*.52,.088,.088,Bolt,5,EMat::Metal);
        }
        City.Pole(P-Face*.6,P+Face*.59,1.74,1.19,Ink,9,EMat::Metal);
        City.Pole(P+Face*.59,P+Face*.82,1.19,.001,Tint,9,EMat::Lamp);
        if(!City.Owner) return;
        const int32 Detail=City.Detail,Key=City.PropKey;
        City.Detail=5;
        City.PropKey=Data.Attractions.Add({nullptr,P,0.,0.,Sign*1.16});
        for(int32 K=0;K<36;K+=4)
        {
            const FVector A=Rim(K),B=Rim(K+1),C=Rim(K+2);
            City.Quad(A*1.27,C*1.27,B*4.24,A*4.91,Bolt,EMat::Metal);
            City.Quad(A*4.91,B*4.24,C*6.79,A*6.99,Pearl);
            City.Quad(A*6.99,C*6.79,C*7.14,A*7.17,Tint,EMat::Lamp);
        }
        City.PropKey=Key;
        City.Detail=Detail;
    }

    void Intake()
    {
        // A drive-through bay between the twin low-lift pumps. The service
        // hall is a short east-west cut, open to free roam from either end.
        const FVector P(2828.,1430.,4.03);
        City.Slab(P-Up(.15),FVector(98.,92.,.3),Stone);
        City.Slab(P-Up(.064),FVector(98.,25.,.16),Tar,EMat::Road);
        const FVector Roof=P+Up(10.94);
        City.Solid(Roof,FVector(61.,72.,1.31),Ink,EMat::Metal);
        City.Box(Roof-Up(.69),FVector(61.,72.,.11),Slate,EMat::Metal,East,true);
        City.Solid(P+Up(20.05),FVector(54.,65.,17.),Blue,EMat::Metal);
        City.Box(P+Up(28.66),FVector(59.,69.,.88),Pearl,EMat::Matte,East,true);
        Data.Wall(P+Up(28.82),FVector(59.,69.,.55),East,true);
        for(double S:{-1.,1.})
        {
            const FVector Out=South*S;
            const FVector Bay=P+Out*24.;
            const FColor Hue=S<0.?Gold:Teal;
            City.Solid(Bay+Up(5.22),FVector(54.,22.,10.57),Stone);
            City.Box(Bay+Up(7.81),FVector(54.31,22.54,2.16),Glass,EMat::Glass);
            City.Box(Bay+Up(1.83),FVector(54.39,22.43,.75),Hue);
            for(int32 I=-3;I<=3;++I)
            {
                const FVector Rail=Bay+East*(8.49*I);
                City.Box(Rail+Up(5.08),FVector(.84,22.83,10.16),Pearl);
                City.Box(Rail+Out*8.65+Up(20.25),FVector(.33,.31,16.11),Ink);
            }
            for(double X:{-13.,13.}) Fan(P+Out*33.12+East*X+Up(19.93),S,Hue);
            const FVector Portal=Roof+East*(S*30.82);
            City.Board(Portal+Up(.54),East*S,31.,3.58,TEXT("PUMP   07"),Ink,Hue);
            City.Box(P+East*(S*27.33)+Up(20.31),FVector(.74,65.,6.26),Glass,EMat::Glass);
            City.Box(P+East*(S*27.63)+Up(16.75),FVector(.44,65.,.72),Hue,EMat::Lamp);
            for(int32 J=-9;J<=9;++J)
            {
                const FVector Window=P+East*(S*27.74)+South*(3.46*J)+Up(20.31);
                City.Box(Window,FVector(.35,.26,6.45),Pearl);
            }
            City.Stripe(P-East*48.+Out*10.6+Up(.04),P+East*48.+Out*10.6+Up(.04),.32,Gold);
            for(double X:{-24.,-9.,9.,24.})
            {
                const FVector Light=P+East*X+Out*9.6+Up(9.38);
                City.Box(Light,FVector(9.63,.86,.31),Pearl,EMat::Lamp,East,true);
                if(City.Owner) Data.StreetLight(Light-Up(.23),Pearl,264.f,17.f,INDEX_NONE,true);
            }
            for(int32 K=0;K<7;++K)
            {
                const FVector Q=P+East*(32.*S)+South*(K-3.)*9.5;
                if(FMath::Abs(Q.Y-P.Y)<14.) continue;
                City.Loose(Q,EProp::Drum);
                City.Loose(Q+East*(S*3.4),EProp::Crate);
            }
        }
    }

    void Tanks()
    {
        const FVector Base(2696.,1016.,4.03);
        City.Slab(Base-Up(.29),FVector(112.,158.,.58),Stone);
        for(int32 K=0;K<2;++K)
        {
            const FVector P=Base+South*(K?32.:-32.);
            const FColor Accent=K?Blue:Red;
            const double Height=K?22.42:17.68;
            constexpr double R=23.4;
            City.Pole(P,P+Up(Height),R,R,Pearl,32);
            City.Pole(P+Up(Height),P+Up(Height+2.25),R+.47,.01,Slate,32,EMat::Metal);
            City.Pole(P+Up(Height*.42),P+Up(Height*.62),R+.09,R+.09,Accent,32);
            City.Pole(P+Up(1.36),P+Up(2.01),R+.098,R+.098,Ink,32);
            for(int32 I=0;I<32;++I)
            {
                const FVector A=Az(I*PI/16.),B=Az((I+1)*PI/16.);
                const FVector Edge=P+A*R,Next=P+B*R;
                const FVector Axis=(Next-Edge).GetSafeNormal2D();
                const FVector Side=(Edge+Next)*.5;
                const double Width=FVector::Dist2D(Edge,Next);
                Data.Wall(Side+Up(.5*Height),FVector(Width+.05,1.03,Height),Axis,false);
                Data.Face(P+Up(Height+2.25),Edge+Up(Height),Next+Up(Height),ESurface::Asphalt);
                City.Pole(Edge+Up(Height+1.27),Next+Up(Height+1.27),.083,.083,Gold,4);
                City.Pole(Edge+Up(Height),Edge+Up(Height+1.28),.087,.087,Ink,4);
                if(I%2==0)
                {
                    City.Pole(Edge,Edge+Up(Height),.14,.14,Bolt,5,EMat::Metal);
                    City.Box(Edge+Up(Height+1.38),FVector(.19,.19,.27),Gold,EMat::Lamp);
                }
            }
            for(double S:{-1.,1.})
                City.Text(P+East*(23.83*S)+Up(Height*.52),East*S,K?TEXT("02"):TEXT("01"),2.66,Pearl);
        }
        // Feed pipes high over the bowl. Their underside remains above the
        // bank shoulder and the gantries, with clear passage below both.
        for(int32 I=0;I<3;++I)
        {
            const double Y=1016.+(I-1)*5.6,Z=23.5+I*.46;
            const FVector A(2741.,Y,Z),B(2931.,Y,Z);
            const FColor Skin=I==1?Red:Blue;
            for(double X:{2741.,2931.})
            {
                const FVector P(X,Y,Data.Bed(X,Y));
                City.Pole(P,FVector(X,Y,Z),1.29,1.29,Skin,12,EMat::Metal);
                Data.Wall(FVector(X,Y,(Z+P.Z)*.5),FVector(2.38,2.38,Z-P.Z),East,false);
                City.Pole(FVector(X,Y,Z-1.57),FVector(X,Y,Z+1.41),1.49,1.49,Soot,12,EMat::Metal);
                City.Pole(FVector(X,Y,Z+1.41),FVector(X,Y,Z+1.77),1.49,.01,Soot,12,EMat::Metal);
            }
            City.Pole(A,B,1.29,1.29,Skin,14,EMat::Metal);
            Data.Wall((A+B)*.5,FVector(190.,2.45,2.51),East,true);
            for(int32 K=1;K<=12;++K)
            {
                const FVector Ring=A+East*(14.66*K);
                City.Pole(Ring-East*.27,Ring+East*.27,1.51,1.51,Bolt,12);
            }
        }
        for(double X:{2794.,2920.})
        {
            City.Box(FVector(X,1016.,21.81),FVector(3.16,18.1,1.44),Ink,EMat::Metal,East,true);
            for(double Y:{1008.,1024.})
            {
                const FVector Root(X,Y,Data.Bed(X,Y));
                const double Height=21.56-Root.Z;
                City.Solid(Root+Up(Height*.5),FVector(2.6,2.76,Height),Stone,EMat::Matte,East,false);
                City.Box(Root+Up(Height*.74),FVector(2.73,2.87,2.77),Gold);
            }
        }
    }
};
}

void BuildPumpworks(FCity& City)
{
    FUtilityYard Facilities(City);
    Facilities.Intake();
    Facilities.Tanks();
}
}
