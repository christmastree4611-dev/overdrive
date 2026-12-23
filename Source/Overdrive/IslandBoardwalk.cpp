#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FSkybank
{
    FCity& City;
    FIslandData& Data;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FVector Center{-906.,-948.,4.138};
    const FColor Pearl=RGB(0xF4EEE3),Navy=RGB(0x17324A),Cyan=RGB(0x42E4DD),Teal=RGB(0x179592);
    const FColor Gold=RGB(0xFBB53D),Red=RGB(0xF95739),Steel=RGB(0x7898A4),Glass=RGB(0x254561);
    const FColor Deck=RGB(0x4A5462),Stone=RGB(0xBEBBB1),Copper=RGB(0xC48149);

    explicit FSkybank(FCity& InCity):City(InCity),Data(City.D) {}

    void Plaza()
    {
        // The same pavement serves drift laps, walkers and a straight
        // through approach from the promenade down to the beach.
        const FVector Mark=Center+Up(.04);
        for(int32 I=0;I<96;++I)
        {
            const FVector A=Az(PI*I/48.),B=Az(PI*(I+1)/48.);
            const FVector P=Center+A*58.,Q=Center+B*58.;
            City.Tri(Center,P,Q,Deck,EMat::Road);
            Data.Face(Center,P,Q,ESurface::Asphalt);
            City.Quad(P,Q,Q-Up(.42),P-Up(.42),Stone);
            if(FMath::Abs(A.Y)<.92)
                City.Quad(Mark+A*53.,Mark+A*57.83,Mark+B*57.83,Mark+B*53.,I%2?Teal:Pearl);
            if(I%2==0)
                City.Quad(Mark+A*33.,Mark+A*33.31,Mark+B*33.31,Mark+B*33.,Pearl);
            if(I%4==0)
            {
                const FVector Ray=Mark+A*45.;
                City.Stripe(Ray-A*1.13,Ray+A*1.13,.29,Pearl);
            }
            if(I%8==0)
            {
                const FVector Arc=Mark+A*39.;
                City.Paint(Arc,A,TEXT(">"),2.7,Gold);
            }
        }
        for(double R:{10.,12.,22.,52.})
            City.Ring(Mark,R,R==10.?1.72:.32,R>20.?Pearl:Gold,96);
        City.Slab(Center+South*90.8-Up(.181),FVector(33.,78.,.282),Deck,EMat::Road);
        for(double S:{-1.,1.})
        {
            const FVector Edge=Center+East*(S*15.34);
            City.Stripe(Edge+South*56.,Edge+South*126.,.34,Pearl);
            City.Stripe(Edge+East*(S*.64)+South*56.,Edge+East*(S*.64)+South*126.,.58,Teal);
            City.Loose(Edge+East*(S*1.84)+South*60.-Up(.12),EProp::Sign,South,
                S>0.?TEXT("DRIFT"):TEXT("SKYBANK"));
            for(double Y:{67.,74.,81.,89.})
                City.Loose(Edge-East*(S*.81)+South*Y,EProp::Cone);
        }
        City.Paint(Center+South*73.,-South,TEXT("SKYBANK"),3.78,Pearl);
        City.Paint(Center+South*79.,-South,TEXT("09    /    27"),1.33,Gold);
        const FVector Entry=Center+South*82.;
        for(double S:{-1.,1.})
        {
            const FVector Post=Entry+East*(18.32*S);
            City.Solid(Post+Up(5.38),FVector(1.06,1.82,11.22),Navy,EMat::Metal);
            City.Box(Post+Up(5.41),FVector(1.26,2.01,6.91),Teal);
            City.Box(Post+Up(2.57),FVector(1.38,2.19,.48),Gold,EMat::Lamp);
            City.Pole(Post+Up(5.47),Post-East*(6.24*S)+Up(10.04),.33,.28,Pearl);
            City.Board(Entry+South*(.81*S)+Up(11.46),South*S,38.,4.42,TEXT("SKYBANK    /    09"),Navy,Cyan);
        }
        Data.Wall(Entry+Up(11.4),FVector(38.,2.,4.49),East,false);
        City.Box(Entry+Up(11.39),FVector(37.9,1.61,4.41),Navy,EMat::Matte,East,true);
        for(int32 J=-4;J<=4;++J)
            City.Box(Entry+Up(9.15)+East*(J*3.93),FVector(2.81,1.12,.26),Pearl,EMat::Lamp,East,true);
    }

    void Rotor()
    {
        // A kinetic turbine, with counter-rotating swept blades around an
        // east-west circle. The sculpture is visible from the approach road.
        const FVector Hub=Center+Up(22.);
        const auto Axis=[&](double A)
        {
            return East*FMath::Cos(A)+Up(FMath::Sin(A));
        };
        City.Pole(Center,Center+Up(.87),8.3,8.13,Navy,32);
        City.Pole(Center+Up(.8),Center+Up(1.19),8.15,8.18,Cyan,32,EMat::Lamp);
        City.Pole(Center+Up(1.17),Center+Up(1.5),8.19,5.97,Steel,32,EMat::Metal);
        City.Pole(Center+Up(1.44),Center+Up(1.49),6.,.01,Pearl,32);
        for(int32 I=0;I<24;++I)
        {
            const FVector Arm=Az(I*PI/12.);
            Data.Wall(Center+Arm*7.58+Up(.73),FVector(2.32,1.21,1.49),Right(Arm),false);
        }
        Data.Wall(Center+Up(3.56),FVector(8.8,6.,7.31),East);
        City.Pole(Center+Up(1.47),Center+Up(8.2),4.65,2.79,Navy,12);
        City.Pole(Hub-South*3.64,Hub+South*3.64,1.68,1.68,Steel,16,EMat::Metal);
        for(double S:{-1.,1.})
        {
            const FVector P=Hub+South*(S*3.68);
            City.Pole(P,P+South*(S*1.44),1.71,.16,Gold,16,EMat::Metal);
            City.Pole(P+South*(S*1.44),P+South*(S*1.59),.24,.12,Cyan,12,EMat::Lamp);
            City.Pole(Center+East*(4.06*S)+Up(1.27),Hub+East*(8.36*S)-Up(11.84),.94,.64,Pearl,8,EMat::Metal);
        }
        for(int32 J=0;J<48;++J)
        {
            const FVector A=Axis(PI*J/24.),B=Axis(PI*(J+1)/24.);
            const FVector P=Hub+A*14.5,Q=Hub+B*14.5;
            for(double S:{-1.,1.})
            {
                const FVector Offset=South*(3.05*S);
                City.Pole(P+Offset,Q+Offset,.69,.69,Pearl,6,EMat::Metal);
                City.Pole(P+Offset*1.24,Q+Offset*1.24,.19,.19,J%8<6?Cyan:Gold,5,EMat::Lamp);
            }
            City.Quad(P-South*3.,Q-South*3.,Q+South*3.,P+South*3.,J%2?Navy:Steel,EMat::Metal);
            Data.Wall((P+Q)*.5,FVector(FMath::Abs(Q.X-P.X)+1.4,6.54,FMath::Abs(Q.Z-P.Z)+1.26),East,false);
        }
        // Cover the swept disk without filling the space beneath the rim.
        for(int32 I=-6;I<=6;++I)
        {
            const double X=I*2.;
            const double H=2.*FMath::Sqrt(13.9*13.9-X*X);
            Data.Wall(Hub+East*X,FVector(2.04,4.92,H),East,false);
        }
        if(!City.Owner) return;
        const int32 OldDetail=City.Detail;
        City.Detail=5;
        for(int32 Layer=0;Layer<2;++Layer)
        {
            const double S=Layer?-1.:1.;
            City.PropKey=Data.Attractions.Add({nullptr,Hub,0.,0.,S*.38});
            const int32 Blades=Layer?11:9;
            for(int32 J=0;J<Blades;++J)
            {
                const double Base=J*2.*PI/Blades;
                const auto Span=[&](double V,double U)
                {
                    const double Angle=Base+S*(V*V*.76+U*(.18+.16*V));
                    return Axis(Angle)*(1.53+V*11.91)+South*(S*(.79+1.28*U+.28*FMath::Sin(V*PI)));
                };
                for(int32 K=0;K<9;++K)
                {
                    const double A=K/9.,B=(K+1)/9.;
                    City.Quad(Span(A,0.),Span(A,1.),Span(B,1.),Span(B,0.),
                        K==8?Gold:Layer?Teal:Pearl,EMat::Metal);
                    City.Pole(Span(A,1.),Span(B,1.),.091,.087,Layer?Cyan:Red,4,EMat::Lamp);
                }
            }
        }
        City.Detail=OldDetail;
    }

    void Stands()
    {
        // A walkable stepped bowl looking both out to sea and onto the
        // circle. Paired seating blocks leave a clear aisle up each bay.
        for(double Side:{-1.,1.})
        {
            const auto Ray=[&](double I)
            {
                const double Angle=(I-6.)*PI/24.;
                return East*(Side*FMath::Cos(Angle))+South*FMath::Sin(Angle);
            };
            for(int32 J=0;J<12;++J)
            {
                const FVector Out=Ray(J+.5),Axis=Right(Out);
                const FColor Hue=J%4<2?Teal:Red;
                for(int32 Row=0;Row<11;++Row)
                {
                    const double R=58.6+1.36*Row,H=(Row+1)*.249;
                    const FVector P=Center+Out*R;
                    const double W=R*.1314;
                    City.Solid(P+Up(H*.5-.15),FVector(W+.12,1.385,H+.3),Stone,EMat::Matte,Axis);
                    if(Row==10||Row==0) continue;
                    City.Box(P+Up(H+.023)-Out*.54,FVector(W-.47,.099,.045),Pearl,EMat::Matte,Axis);
                    for(double S:{-1.,1.})
                    {
                        const FVector Seat=P+Axis*(S*(W*.25+.42))+Out*.21;
                        City.Box(Seat+Up(H+.21),FVector(W*.5-1.26,.61,.43),Row%3?Hue:Pearl,EMat::Matte,Axis);
                        City.Box(Seat+Up(H+.51)+Out*.3,FVector(W*.5-1.26,.113,.43),Hue,EMat::Matte,Axis);
                    }
                }
                const FVector Sight=Center+Out*71.72;
                City.Pole(Sight+Up(1.91),Sight+Up(4.),.083,.073,Steel,5,EMat::Metal);
                City.Box(Sight+Up(3.91),FVector(9.64,.181,.17),Navy,EMat::Metal,Axis);
                City.Box(Sight+Up(3.33),FVector(9.64,.091,.095),Pearl,EMat::Metal,Axis);
                Data.Wall(Sight+Up(3.31),FVector(9.67,.21,1.27),Axis,false);
                if(J%2==0)
                {
                    const FVector Post=Center+Ray(J+1.)*73.;
                    City.Solid(Post+Up(8.83),FVector(.57,.57,17.92),Navy,EMat::Metal,Axis,false);
                    City.Pole(Post+Up(12.),Post-Out*18.+Up(9.72),.31,.23,Steel,6,EMat::Metal);
                    for(double S:{-1.,1.})
                        City.Pole(Post+Up(17.7),Post-Out*17.+Up(9.75)+Axis*(S*6.11),.053,.051,Steel,4);
                    City.Box(Post+Up(18.07),FVector(.79,.79,.57),Hue,EMat::Lamp,Axis);
                    if(City.Owner) Data.StreetLight(Post-Out*18.+Up(9.51),RGB(0xFFF1D9),326.f,24.f);
                }

                // A scalloped fabric canopy in tension between the rear masts.
                const auto Sail=[&](double T,double Radial)
                {
                    const double V=J+T;
                    const double Rise=FMath::Sin(V*PI*.5);
                    const double H=9.69+Rise*1.92+Radial*(3.65+Rise*2.31)-1.5*FMath::Sin(Radial*PI);
                    return Center+Ray(V)*(53.+20.*Radial)+Up(H);
                };
                for(int32 K=0;K<4;++K)
                {
                    const double A=K*.25,B=(K+1)*.25;
                    for(int32 L=0;L<4;++L)
                    {
                        const double Inner=L*.25,Outer=(L+1)*.25;
                        const FVector P=Sail(A,Inner),Q=Sail(A,Outer),R=Sail(B,Outer),S=Sail(B,Inner);
                        const FColor Fabric=J%4<2?Pearl:RGB(0x91D7D6);
                        City.Quad(P,Q,R,S,L==0?Hue:Fabric);
                        Data.Floor(P,Q,R,S);
                        if(L==0) City.Pole(P,S,.134,.134,J%4<2?Cyan:Gold,4,EMat::Lamp);
                        if(K==0) City.Pole(P,Q,.14,.14,Pearl,5,EMat::Metal);
                    }
                }
            }
            for(double S:{-1.,1.})
            {
                const FVector Out=Ray(6.+S*5.5);
                const FVector Kiosk=Center+Out*82.;
                const FVector Axis=Right(Out);
                City.Solid(Kiosk+Up(1.76),FVector(12.42,6.81,4.31),Navy,EMat::Matte,Axis);
                City.Box(Kiosk+Up(3.98),FVector(14.21,8.51,.67),S>0.?Red:Teal,EMat::Matte,Axis,true);
                City.Box(Kiosk-Out*3.45+Up(1.99),FVector(11.41,.35,1.89),Glass,EMat::Glass,Axis);
                City.Box(Kiosk-Out*3.86+Up(1.16),FVector(11.51,1.27,.24),Copper,EMat::Matte,Axis,true);
                City.Board(Kiosk-Out*4.27+Up(4.01),-Out,14.11,1.57,S>0.?TEXT("SKYBANK"):TEXT("AIR  BAR"),Navy,Pearl);
                City.Loose(Kiosk+Axis*7.5,EProp::Waste,Axis);
                City.Loose(Kiosk-Axis*7.5,EProp::Menu,Axis);
            }
        }
    }

    void Palmetto(FVector P,double Height,double Yaw,int32 Kind)
    {
        const FVector Root=P-Up(.19),Elbow=P+Up(Height*.57);
        const FVector Tip=P+Up(Height)+Az(Yaw)*(Height*.117);
        City.Pole(Root,Elbow,Height*.026,Height*.017,Copper,5);
        City.Pole(Elbow,Tip,Height*.017,Height*.014,Shade(Copper,.72),5);
        if(Kind==0)
            Data.Wall(Elbow-Up(Height*.07),FVector(.55,.55,Height),East,false);
        const FColor Lush=Kind==1?RGB(0xA9C844):RGB(0x659B42),Dark=RGB(0x286743);
        for(int32 I=0;I<10;++I)
        {
            const double T=I*.11;
            const FVector Arm=Az(Yaw+2.399*I),Side=Right(Arm)*(.079*Height);
            const FVector Joint=Tip+Arm*(.216*Height)+Up(Height*(.189-.246*T));
            const FVector End=Tip+Arm*((.38+.074*T)*Height)+Up(Height*(.145-.44*T));
            const FColor Frond=Mix(Lush,Dark,T);
            City.Tri(Tip,Joint-Side,Joint+Side,Frond);
            City.Tri(Joint-Side,End,Joint+Side,Shade(Frond,.84));
        }
    }

    void Leeward(FVector P,int32 Site)
    {
        const FColor Livery=Site%2?Red:Teal;
        const FColor Sand=RGB(0xE9CC89);
        const FVector Top=P+Up(.12);
        // Double beach volleyball courts and a low windsock on the far side.
        for(double Side:{-1.,1.})
        {
            const FVector Net=Top+East*(Side*12.);
            City.Slab(Net-Up(.16),FVector(20.68,13.28,.32),Sand,EMat::Matte,ESurface::Sand);
            for(double K:{-1.,1.})
            {
                const FVector Tip=Net+East*(K*8.)+Up(.04);
                City.Stripe(Tip-South*4.,Tip+South*4.,.097,Pearl);
                const FVector Edge=Net+South*(4.*K)+Up(.04);
                City.Stripe(Edge-East*8.,Edge+East*8.,.097,Pearl);
                const FVector Post=Edge+South*(.53*K);
                City.Pole(Post,Post+Up(2.66),.148,.118,Livery,6);
                Data.Wall(Post+Up(1.3),FVector(.27,.27,2.71),East,false);
                if(K>0.)
                {
                    City.Parasol(Net+South*5.6+East*3.8,2.89,Livery);
                    City.Loose(Net+South*5.6+East*1.8,EProp::Bench,East);
                }
            }
            City.Detail=1;
            for(int32 I=0;I<8;++I)
            {
                const FVector A=Net+Up(1.47+I*.136);
                const FVector Band=Up(I==7?.086:.025);
                City.Quad(A-South*4.49,A+South*4.49,A+South*4.49+Band,A-South*4.49+Band,Pearl);
            }
            for(int32 I=-15;I<=15;++I)
            {
                const FVector A=Net+South*(.29*I);
                City.Quad(A-South*.01+Up(1.47),A+South*.01+Up(1.47),
                          A+South*.01+Up(2.43),A-South*.01+Up(2.43),Navy);
            }
            City.Detail=0;
        }
        const FVector PoleBase=P-South*9.;
        City.Pole(PoleBase,PoleBase+Up(12.),.16,.102,Steel,6,EMat::Metal);
        const FVector Anchor=PoleBase+Up(11.7);
        for(int32 I=0;I<7;++I)
        {
            const auto Tail=[&](double J){ return Anchor+East*(J*.83)-Up(J*J*.021); };
            City.Pole(Tail(I),Tail(I+1),.81-I*.069,.741-I*.069,I%2?Pearl:Red,9);
        }
    }

    void Dunes()
    {
        FRandomStream Plant(817233);
        const FVector Sites[]={{-1784.,-946.,Grade},{-659.,-945.,Grade},{456.,-938.,Grade},
                               {1482.,-934.,Grade}};
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Sites));++I) Leeward(Sites[I],I);
        for(int32 J=0;J<64;++J)
        {
            const double X=-2150.+J*69.+Plant.FRandRange(-15.f,15.f);
            if(FMath::Abs(X-160.)<74.||FMath::Abs(X-800.)<56.||FMath::Abs(X-310.)<65.) continue;
            if(X>1020.&&X<1325.) continue;
            double Sea=-1170.,Land=-830.;
            for(int32 I=0;I<11;++I)
            {
                const double Mid=(Sea+Land)*.5;
                if(Data.Bed(X,Mid)<3.68) Sea=Mid;
                else Land=Mid;
            }
            const double Y=FMath::Lerp(-903.,Land+4.,Plant.FRandRange(.22f,.89f));
            const int32 Count=Plant.RandRange(4,8);
            for(int32 I=0;I<Count;++I)
            {
                FVector P=FVector(X,Y,0.)+Az(I*2.4+J)*(7.+3.24*I);
                P.Z=Data.Bed(P.X,P.Y);
                if(P.Y> -897.||P.Z<2.94||FVector::DistSquared2D(P,Center)<92.*92.) continue;
                bool Empty=true;
                for(const FVector& Site:Sites)
                    if(FMath::Abs(P.X-Site.X)<27.&&FMath::Abs(P.Y-Site.Y)<16.) Empty=false;
                if(!Empty) continue;
                const double H=Plant.FRandRange(8.f,17.9f)+(I==0?3.4:0.);
                const double Spin=Plant.FRandRange(.1f,6.18f);
                if(I%5==4)
                {
                    City.Pole(P-Up(.25),P+Up(H*.69),.37,.236,Copper,6);
                    City.ShadeTree(P,H,Spin);
                }
                else Palmetto(P,H,Spin,I%3);
            }
        }
    }

    void Build()
    {
        const int32 Saved=City.Detail;
        City.Detail=0;
        Plaza();
        Rotor();
        Stands();
        Dunes();
        City.Detail=Saved;
    }
};
}

void BuildBoardwalk(FCity& City)
{
    FSkybank Overlook(City);
    Overlook.Build();
}
}
