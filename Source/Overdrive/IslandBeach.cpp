#include "IslandPrivate.h"

namespace OD::Aurora
{
static double TideLine(const FIslandData& Map,double X)
{
    double Low=-1210.,High=-837.;
    for(int32 I=0;I<13;++I)
    {
        const double Y=(Low+High)*.5;
        if(Map.Bed(X,Y)<0.) Low=Y;
        else High=Y;
    }
    return High;
}

void FCity::Pier()
{
    const FColor Timber=RGB(0xB88455),Cream=RGB(0xE7D6AF),Steel=RGB(0x314659);
    const FColor Cyan=RGB(0x4EE0CB),Coral=RGB(0xEC5234),Gold=RGB(0xF6A02A);
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FVector Hub(160.,-1187.,46.);
    Slab(FVector(160.,-996.,3.71),FVector(29.,299.,.68),Timber,EMat::Matte,ESurface::Gravel);
    Slab(FVector(160.,-1177.,3.71),FVector(116.,83.,.69),Timber,EMat::Matte,ESurface::Gravel);
    Slab(FVector(160.,-826.,3.99),FVector(26.,40.,.12),RGB(0xBEC0BC));
    for(double Y=-865.;Y>-1219.;Y-=3.1)
    {
        const double W=Y>-1135. ? 14.48:57.98;
        Stripe(FVector(160.-W,Y,4.065),FVector(160.+W,Y,4.065),.055,Shade(Timber,.61));
    }
    for(double X:{145.7,174.3})
    {
        for(double Y=-866.;Y>-1144.;Y-=12.)
        {
            Pole(FVector(X,Y,-7.),FVector(X,Y,5.17),.31,.28,Steel,6);
            Pole(FVector(X,Y,5.09),FVector(X,Y,5.28),.29,.25,Cream,6,EMat::Lamp);
        }
        for(double H:{4.4,5.0}) Box(FVector(X,-1000.,H),FVector(.18,270.,.17),Cream);
        D.Wall(FVector(X,-1000.,4.58),FVector(.34,270.,1.14),East,false);
    }
    for(double X=102.;X<=218.;X+=11.6)
        for(double Y:{-1217.,-1140.})
            Pole(FVector(X,Y,-25.),FVector(X,Y,3.87),.67,.63,Steel,7);
    for(double X:{102.5,217.5})
        Solid(FVector(X,-1177.,4.55),FVector(1.,82.,1.12),Cream);
    Solid(FVector(160.,-1218.,4.55),FVector(116.,1.,1.12),Cream);
    Board(FVector(160.,-866.,10.99),South,27.66,3.58,TEXT("PEARL PIER"),Steel,Cyan);
    for(double X:{146.7,173.3})
        Solid(FVector(X,-866.,7.52),FVector(.72,.71,7.1),Steel);

    // Stay towers and hub are fixed. Cabins follow the axle but hang upright.
    for(double Side:{-1.,1.})
    {
        for(double X:{-1.,1.})
        {
            const FVector Start=Hub+FVector(X*16.,Side*8.,-41.9);
            Pole(Start,Hub+FVector(0.,Side*6.,0.),1.17,.72,Coral,7);
            Solid(Start+Up(1.35),FVector(4.75,4.75,2.81),Cream);
        }
        Pole(Hub+FVector(-16.,Side*8.,-40.),Hub+FVector(16.,Side*8.,-40.),.51,.51,Cream);
    }
    Pole(Hub-South*8.,Hub+South*8.,1.86,1.86,Steel,12);
    D.Wall(Hub,FVector(4.,16.,4.),East,false);
    Board(Hub+South*8.08,South,16.,4.7,TEXT("PEARL"),Steel,Gold);
    Board(Hub-South*8.08,-South,16.,4.7,TEXT("PEARL"),Steel,Gold);
    if(!Owner) return;

    const int32 Save=Detail;
    Detail=5;
    constexpr int32 Seats=18;
    constexpr double Radius=34.;
    constexpr double Speed=.095;
    PropKey=D.Attractions.Add({nullptr,Hub,0.,0.,Speed});
    const auto Rim=[&](double R,double Y,double Angle)
    {
        return FVector(R*FMath::Cos(Angle),Y,-R*FMath::Sin(Angle));
    };
    for(int32 J=0;J<Seats;++J)
    {
        const double A=J*2.*PI/Seats,B=(J+1)*2.*PI/Seats;
        for(double Y:{-2.7,2.7})
        {
            const FVector A1=Rim(Radius,Y,A),B1=Rim(Radius,Y,B);
            const FVector A2=Rim(Radius-2.5,Y,A),B2=Rim(Radius-2.5,Y,B);
            Pole(A1,B1,.40,.40,Cream,5);
            Pole(A2,B2,.24,.24,Coral,5);
            Pole(A1,B2,.14,.14,Steel,4);
            Pole(A2,A1,.16,.16,Steel,4);
            Pole(Rim(1.,Y,A),A2,.15,.15,Cream,5);
            Pole(A1+South*FMath::Sign(Y)*.42,B1+South*FMath::Sign(Y)*.42,.11,.11,J%2?Cyan:Gold,4,EMat::Lamp);
        }
        Pole(Rim(Radius,-3.,A),Rim(Radius,3.,A),.19,.19,Steel,6);
    }
    for(int32 J=0;J<Seats;++J)
    {
        PropKey=D.Attractions.Add({nullptr,Hub,Radius,J*2.*PI/Seats,Speed});
        const FColor PaintColor=J%3==0?Coral:J%3==1?Cyan:Gold;
        Box(-Up(2.93),FVector(4.68,4.1,1.48),PaintColor,EMat::Matte,East,true);
        Box(-Up(1.45),FVector(4.26,3.86,1.58),Steel,EMat::Glass,East,true);
        Box(-Up(.51),FVector(4.71,4.21,.42),Cream,EMat::Matte,East,true);
        for(double S:{-1.,1.})
            Box(FVector(0.,S*1.96,-1.44),FVector(.14,.16,1.83),Cream);
    }
    Detail=Save;
}

void FCity::Beach()
{
    FRandomStream Surf(31042);
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor White=RGB(0xEEE2CB),Sand=RGB(0xD8BE88),Blue=RGB(0x257B96),Hot=RGB(0xED4C30);
    const FColor Fabric[]={Blue,Hot,RGB(0xF3AF28),RGB(0x30A389),RGB(0x774D9A)};

    for(int32 J=-11;J<=11;++J)
    {
        const double X=J*200.;
        Slab(FVector(X,-851.,3.96),FVector(200.,10.,.16),Sand);
        Stripe(FVector(X-100.,-847.8,4.06),FVector(X+100.,-847.8,4.06),1.98,Blue);
        for(double A:{-60.,60.}) Light(Flat(X+A,-856.),South,7.2);
        if(J%2==0 && J!=4)
        {
            const double Y=-874.;
            const FVector P=Flat(X,Y);
            const FColor Trim=Fabric[Surf.RandRange(0,4)];
            Solid(P+Up(1.5),FVector(24.,12.,4.8),White);
            Box(P+Up(4.19),FVector(28.,16.,.86),Trim,EMat::Matte,East,true);
            Box(P+South*6.1+Up(1.85),FVector(18.,.29,2.6),Blue,EMat::Glass);
            const TCHAR* Name=J%3==0?TEXT("SURF CLUB"):J%3==1?TEXT("COCONUT"):TEXT("PARADISO");
            Board(P+South*8.2+Up(4.52),South,24.,2.45,Name,RGB(0x33485C),White);
            Board(P-South*8.2+Up(4.52),-South,24.,2.45,Name,RGB(0x33485C),White);
            for(double S:{-1.,1.})
            {
                const FVector Q=P+East*S*21.;
                Palms(FVector(Q.X,Y,D.Bed(Q.X,Y)),Surf.FRandRange(9.f,15.f));
                Bench(P+East*S*8.+South*14.,South);
            }
        }
    }
    for(double X:{-700.,-300.,100.,500.})
    {
        Slab(FVector(X,-746.,3.987),FVector(137.,62.,.21),RGB(0xC2C2BB));
        const double H=Surf.FRandRange(22.f,52.f);
        Building(FVector(X,-742.,4.07),FVector(81.,38.,H),1);
        Board(FVector(X,-762.75,10.),-South,41.,4.,TEXT("PEARL BAY"),Blue,White);
        for(double Dx:{-56.,-32.,-12.,12.,32.,56.})
            Palms(FVector(X+Dx,-771.,4.1),Surf.FRandRange(8.f,12.f));
    }

    for(int32 J=-11;J<=11;++J)
    {
        const double X=J*193.;
        if(FMath::Abs(X-160.)<90.||FMath::Abs(X-800.)<78.) continue;
        const double Shore=TideLine(D,X);
        if(Shore>-940.) continue;
        const double Y=Shore+43.;
        const FVector P(X,Y,D.Bed(X,Y));
        if(J%3==0)
        {
            for(double A:{-1.,1.})
                for(double B:{-1.,1.})
                    Pole(P+FVector(A*2.,B*2.,-1.),P+FVector(A*2.,B*2.,2.8),.18,.18,White);
            Solid(P+Up(3.82),FVector(5.8,5.1,2.85),Hot);
            Box(P+Up(4.34),FVector(5.93,5.21,1.2),Blue,EMat::Glass);
            Box(P+Up(5.49),FVector(7.3,6.8,.51),White,EMat::Matte,East,true);
            Board(P+FVector(0.,-2.74,3.15),-South,5.6,1.1,TEXT("SURF"),Hot,White);
            Pole(P+Up(5.51),P+Up(10.2),.096,.087,White);
            Quad(P+Up(10.2),P+Up(8.85),P+East*2.24+Up(8.76),P+East*2.24+Up(10.1),Hot);
        }
        Detail=1;
        for(int32 K=0;K<12;++K)
        {
            const double U=X+Surf.FRandRange(12.f,81.f)*(K%2?1.:-1.);
            const double V=TideLine(D,U)+Surf.FRandRange(20.f,56.f);
            if(V>-895. || FMath::Abs(U-800.)<42.) continue;
            const FVector Q(U,V,D.Bed(U,V));
            const FColor C=Fabric[Surf.RandRange(0,4)];
            Parasol(Q,Surf.FRandRange(2.3f,2.87f),C);
            const auto Mat=[&](double A,double B)
            {
                return FVector(U+A,V+B,D.Bed(U+A,V+B)+.084);
            };
            Quad(Mat(-1.55,-2.1),Mat(-.57,-2.1),Mat(-.57,.17),Mat(-1.55,.17),C);
            Quad(Mat(.1,-1.8),Mat(1.08,-1.8),Mat(1.08,.45),Mat(.1,.45),White);
        }
        Detail=0;
    }
    Pier();
}
}
