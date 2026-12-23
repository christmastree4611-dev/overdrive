#include "IslandPads.h"

namespace OD::Aurora::Skyport
{
namespace
{
const FVector East(1.,0.,0.),South(0.,1.,0.);
const FColor Ice=RGB(0xE6F3EE),Ink=RGB(0x243149),Slate=RGB(0x56657B),Metal=RGB(0x96A9B7);
const FColor Hot=RGB(0xFF6437),Amber=RGB(0xFFBB44),Mint=RGB(0x4AF1CE);

struct FSite
{
    FVector C;
    double R;
    const TCHAR* Mark;
};
const FSite Lake{{-3640.,-3671.,118.18},23.,TEXT("ICE")};
const FSite Harbor{{3069.,32.,74.},16.,TEXT("03")};
const FSite CityRoof{{141.,59.,168.},12.,TEXT("HALO")};
const FSite Crater{{-180.,3440.,211.},20.,TEXT("GALE")};

static void Disc(FCity& City,const FSite& Site,FColor Color,FColor Light,bool OnIce=false)
{
    const FVector C=Site.C;
    const double R=Site.R;
    constexpr int32 Count=48;
    for(int32 I=0;I<Count;++I)
    {
        const FVector A=Az(I*2.*UE_DOUBLE_PI/Count),B=Az((I+1)*2.*UE_DOUBLE_PI/Count);
        const FVector P=C+A*R,Q=C+B*R;
        City.Tri(C,P,Q,Color,EMat::Road);
        City.D.Face(C,P,Q,ESurface::Asphalt);
        if(OnIce)
        {
            const FVector X=P+A*2.-Up(.147),Y=Q+B*2.-Up(.147);
            City.Quad(P,X,Y,Q,I%4<2?Ink:Hot);
            City.D.Floor(P,X,Y,Q,ESurface::Ice);
        }
        else
        {
            City.Quad(P-Up(1.16),Q-Up(1.16),Q,P,Ink);
            City.Quad(P-Up(.44)+A*.05,Q-Up(.44)+B*.05,Q-Up(.19)+B*.05,P-Up(.19)+A*.05,Light,EMat::Lamp);
            City.Tri(C-Up(1.16),Q-Up(1.16),P-Up(1.16),Slate);
        }
        if(I%3==0) City.Box(C+A*(R-.38)+Up(.025),FVector(.33,.59,.065),Light,EMat::Lamp,A);
    }

    City.Ring(C+Up(.033),R*.606,R*.051,Light,Count);
    City.Ring(C+Up(.037),R-.966,.16,Ice,Count);
    City.Paint(C+Up(.042),East,TEXT("H"),R*.606,Ice);
    City.Paint(C-East*(R*.764)+Up(.041),East,Site.Mark,R*.136,Ice);
    for(double Sign:{-1.,1.})
    {
        const FVector F=C+South*(Sign*R*.793)+Up(.041);
        const FVector Arrow=F+East*(R*.139);
        City.Stripe(F-East*(R*.142),Arrow,R*.043,Light);
        for(double Axis:{-1.,1.})
            City.Stripe(Arrow,Arrow-East*(R*.102)+South*(Axis*R*.069),R*.041,Light);
    }
    if(City.Owner) City.D.StreetLight(C+Up(R*.85),RGB(0xC0E6FF),float(R*R*5.7),float(R*1.97));
}

static void Halo(FCity& City)
{
    const FVector C=CityRoof.C;
    Disc(City,CityRoof,Slate,Mint);
    City.Solid(C-Up(2.05),FVector(11.7,11.7,3.84),Ink,EMat::Metal,East,false);
    for(int32 K=0;K<12;++K)
    {
        const FVector F=Az(K*UE_DOUBLE_PI/6.);
        City.Pole(C+F*5.-Up(3.32),C+F*10.56-Up(1.06),.31,.31,Metal,5);
        if(K==6) continue;
        City.Pole(C+F*16.23-Up(3.72),C+F*16.23-Up(2.86),.29,.29,Ink,6);
        City.Pole(C+F*16.23-Up(2.86),C+F*16.23-Up(2.62),.26,.26,Mint,6,EMat::Lamp);
    }
    const FVector Foot=C-East*19.43-Up(3.65),Roof=C-East*11.63,W=South*2.17;
    City.D.Floor(Foot-W,Roof-W,Roof+W,Foot+W);
    for(int32 K=0;K<18;++K)
    {
        const FVector Step=FMath::Lerp(Foot,Roof,(K+.5)/18.);
        City.Box(Step-Up(.11),FVector(7.8/18.,4.34,.22),Ice);
        City.Box(Step-Up(.035)-East*.215,FVector(.024,4.34,.056),Ink);
        if(K<16&&K%3==0) for(double Side:{-1.,1.})
            City.Pole(Step+W*Side,Step+W*Side+Up(.95),.06,.06,Metal,5);
    }
    for(double Side:{-1.,1.})
    {
        const FVector A=Foot+W*Side,B=Roof+W*Side;
        City.Pole(A+Up(.95),FMath::Lerp(A,B,.83)+Up(.95),.058,.058,Ink,5);
        City.Quad(A-Up(.26),B-Up(.26),B-Up(.08),A-Up(.08),Mint,EMat::Lamp);
    }
}

static void Crane(FCity& City)
{
    const FVector C=Harbor.C;
    Disc(City,Harbor,RGB(0x3D5D6A),Amber);
    City.Solid(C-Up(7.),FVector(7.12,43.1,3.38),Hot,EMat::Metal);
    for(double Side:{-1.,1.})
    {
        const FVector Beam=C+South*(Side*9.8);
        City.Solid(Beam-Up(1.67),FVector(23.,.83,1.2),Ink,EMat::Metal,East,false);
        const FVector Base=C+South*(Side*18.13)-Up(5.47);
        for(double X:{-1.,1.})
        {
            const FVector Upper=Beam+East*(X*10.)-Up(1.84);
            City.Pole(Base,Upper,.68,.51,Hot,6);
            City.Pole(C+East*(X*2.)+South*(Side*4.)-Up(5.3),Upper,.39,.38,Ice,5);
        }
        City.Pole(Base,Beam-Up(1.2),.82,.74,Hot,6);
        City.Box(Base+Up(.64),FVector(1.46,3.28,.7),Amber,EMat::Lamp);
        City.Text(C+East*(Side*3.59)-Up(6.95),East*Side,TEXT("EASTPORT AIR"),1.84,Ice);
    }
    for(double Side:{-1.,1.}) City.Pole(C+East*2.1+South*(Side*.57)-Up(6.),C+East*14.6+South*(Side*.57)-Up(.84),.11,.11,Metal,5);
    for(int32 Step=0;Step<22;++Step)
    {
        const FVector A=C+East*(2.16+Step*.585)-Up(5.93-Step*.241);
        City.Pole(A-South*.56,A+South*.56,.067,.067,Amber,5);
    }
}

static void IceCamp(FCity& City)
{
    Disc(City,Lake,RGB(0x31445C),Amber,true);
    for(int32 I=0;I<8;++I)
    {
        const FVector Out=Az(I*UE_DOUBLE_PI/4.),P=Lake.C+Out*27.4-Up(.14);
        City.Loose(P,EProp::Cone,Out);
        if(I%2==0) City.Ring(P+Up(.018),1.6,.2,Hot,12);
    }
    for(double S:{-1.,1.})
    {
        const FVector Anchor=Lake.C+East*(S*34.)-Up(.14);
        if(!City.Open(Anchor,11.,91,91)) continue;
        City.Solid(Anchor+Up(.57),FVector(2.4,4.73,1.14),Ink);
        City.Box(Anchor+Up(1.26),FVector(2.65,4.87,.28),Hot);
        City.Pole(Anchor,Anchor+Up(5.69),.135,.081,Metal,5);
        City.Pole(Anchor+Up(5.61),Anchor+Up(6.22),.217,.217,Amber,6,EMat::Lamp);
        for(double Side:{-1.,1.})
        {
            const FVector Bottom=Anchor+South*(Side*1.41)+Up(1.44);
            City.Box(Bottom+Up(.46),FVector(1.79,1.38,.88),Slate);
            City.Pole(Bottom+Up(1.),Bottom+Up(1.35),.5,.42,Ice,8);
            City.Pole(Bottom+Up(1.35),Bottom+Up(1.46),.42,.01,Mint,8,EMat::Lamp);
        }
    }
}
}

void Build(FCity& City)
{
    Halo(City);
    Crane(City);
    IceCamp(City);
}

#if !UE_BUILD_SHIPPING
void Audit(FIsland& World)
{
    int32 Samples=0,Missing=0,Obstructed=0;
    for(const FSite& Pad:{Lake,Harbor,CityRoof,Crater})
    {
        for(int32 K=0;K<33;++K)
        {
            const FVector Mark=Pad.C+Az(K*UE_DOUBLE_PI/8.)*(K==0?0.:Pad.R*(K<=16?.51:.93));
            const FGround Landing=World.Probe(Mark+Up(349.),FVector::DownVector,353.f);
            ++Samples;
            if(!Landing.Hit||FMath::Abs(Landing.Point.Z-Mark.Z)>.012||Landing.Normal.Z<.999)
            {
                if(++Missing<4)
                    UE_LOG(LogTemp,Display,TEXT("OD_HELIPAD surface p=%s actual=%s"),*Mark.ToString(),*Landing.Point.ToString());
            }
            for(double H:{.075,3.,10.,24.,64.,112.})
            {
                FVector Car=Mark+Up(H),Vel=FVector::ZeroVector;
                if(World.Resolve(Car,Vel,.75f,3.26f))
                {
                    if(++Obstructed<4)
                        UE_LOG(LogTemp,Display,TEXT("OD_HELIPAD blocked p=%s h=%.1f"),*Mark.ToString(),H);
                }
            }
        }
    }
    UE_LOG(LogTemp,Display,TEXT("OD_HELIPAD samples=%d missed=%d obstructed=%d"),Samples,Missing,Obstructed);
}
#endif
}
