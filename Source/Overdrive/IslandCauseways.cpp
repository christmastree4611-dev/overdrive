#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
// Cable-stayed viaducts share the road/terrain contact model. Keep their
// long central spans clear of the East Channel and Southern Gyre boat gates.
struct FCrossing
{
    FCity& City;
    bool East;
    FColor Accent,Beacon;
    const FColor Tar=RGB(0x414750),White=RGB(0xE6EBE8),Dark=RGB(0x314257);
    const FColor Steel=RGB(0x647689),Concrete=RGB(0xB6C2BC),Amber=RGB(0xF3B230);
    TArray<FVector> Spine,Side;
    TArray<double> Distance;
    static constexpr double Width=28.4;
    static constexpr double Half=Width*.5;
    int32 TowerA=0,TowerB=0;

    FCrossing(FCity& InCity,bool bEast) : City(InCity), East(bEast),
        Accent(bEast?RGB(0x14B4A3):RGB(0xEC5633)),Beacon(bEast?RGB(0x30EDD7):RGB(0xFFAE21)) {}

    int32 Station(double Along) const
    {
        int32 Low=0,High=Distance.Num()-1;
        while(Low<High)
        {
            const int32 Mid=(Low+High)/2;
            if(Distance[Mid]<Along) Low=Mid+1;
            else High=Mid;
        }
        return Low;
    }

    void Pylon(int32 Index)
    {
        const FVector P=Spine[Index],R=Side[Index].GetSafeNormal2D(),F=-Right(R);
        const double Height=East?112.:83.;
        const double Floor=City.D.Bed(P.X,P.Y)-3.;
        const double Shaft=P.Z-Floor;
        City.Solid(P-Up(Shaft*.5),FVector(14.,39.,Shaft-1.),Dark,EMat::Matte,F,false);
        City.Box(P-Up(P.Z-.35),FVector(19.,45.,4.7),Steel,EMat::Matte,F);
        City.Box(P-Up(4.),FVector(17.,42.,4.3),Concrete,EMat::Matte,F,true);
        for(double S:{-1.,1.})
        {
            const FVector Outer=R*S;
            const FVector Base=P+Outer*17.34-Up(3.);
            const FVector Knee=P+Outer*17.34+Up(16.);
            const FVector Tip=P+Outer*(East?2.4:12.)+Up(Height);
            const FVector Top=Tip+Up(5.);
            City.Solid((Base+Knee)*.5,FVector(8.,5.3,19.),Concrete,EMat::Matte,F,false);
            City.Pole(Knee,Tip,4.7,2.65,White,8);
            City.Pole(Tip,Top,3.1,2.4,Accent,8);
            City.Pole(Top,Top+Up(.81),2.4,.015,White,8);
            City.Box(Top+Up(1.),FVector(1.17,1.17,1.04),RGB(0xFF3D24),EMat::Neon,F);
            for(double Face:{-1.,1.})
            {
                City.Pole(Knee+F*(Face*4.46),Tip+F*(Face*2.49),.61,.35,Accent,5);
                City.Pole(Knee+F*(Face*4.95),Tip+F*(Face*2.78),.23,.26,Beacon,4,EMat::Lamp);
            }
            for(int32 J=0;J<7;++J)
            {
                const double T=(J+.5)/7.;
                const FVector Q=FMath::Lerp(Knee,Tip,T);
                City.D.Wall(Q,FVector(8.8-3.2*T,8.8-3.2*T,(Height-16.)/7.),F,false);
            }
            City.Box(Base+Up(7.),FVector(8.36,5.62,3.),Accent,EMat::Metal,F);
            City.Box(Base+Up(9.),FVector(8.51,5.95,.57),Beacon,EMat::Lamp,F);
            const double Reach=(Distance[TowerB]-Distance[TowerA])*.493;
            for(double Face:{-1.,1.})
            {
                const bool Inside=(Face>0.)==(Index==TowerA);
                const double Length=Inside?Reach:(East?221.:149.);
                const int32 N=Inside?11:7;
                for(int32 K=1;K<=N;++K)
                {
                    const double T=double(K)/N;
                    const int32 J=Station(Distance[Index]+Face*(21.+T*(Length-21.)));
                    const FVector A=FMath::Lerp(Knee,Tip,.19+.8*T)+F*(Face*1.8);
                    const FVector B=Spine[J]+Side[J]*(S*(Half+.72))+Up(1.);
                    City.Pole(A,B,.21,.24,K%3?Steel:Accent,5,EMat::Metal);
                    City.Pole(B,FMath::Lerp(B,A,.072),.44,.34,Accent,5,EMat::Metal);
                    City.Box(B-Up(1.),FVector(1.64,2.,2.15),Dark,EMat::Matte,-Right(Side[J]),true);
                }
            }
        }
        const double Cross=East?19.:63.;
        const FVector Bar=P+Up(Cross);
        const double Span=East?36.:29.;
        City.Solid(Bar,FVector(7.1,Span,3.),White,EMat::Matte,F,false);
        City.Box(Bar-Up(1.56),FVector(5.76,Span,.28),Beacon,EMat::Lamp,F,true);
        if(!East)
        {
            City.Box(P+Up(21.),FVector(4.,33.,4.2),Dark,EMat::Matte,F,true);
            for(double Face:{-1.,1.})
                City.Text(P+Up(21.)+F*(Face*2.07),F*Face,TEXT("SOUTH SOUND"),2.57,Beacon);
            City.D.Wall(P+Up(21.),FVector(4.,33.,4.2),F,false);
        }
    }

    void Road(int32 I)
    {
        const FVector A=Spine[I-1],B=Spine[I],U=Side[I-1],V=Side[I];
        const FVector F=(B-A).GetSafeNormal2D();
        const double L=FVector::Dist2D(A,B);
        const double Start=Distance[I-1],End=Distance.Last()-Distance[I];
        const bool Join=East?(Start<149.||End<264.):(End<134.||Start<33.);
        const bool Elevated=East?(Start>194.&&End>310.):(End>202.&&Start>79.);
        const FVector Q=A-U*Half,R=B-V*Half,S=B+V*Half,T=A+U*Half;
        City.Quad(Q,R,S,T,Tar,EMat::Road);
        City.RoadMask(Q,2.18,1.,1.);
        City.D.Floor(Q,R,S,T);
        if(Join) return;
        const FVector H=Up(1.54);
        City.Quad(T-H,S-H,R-H,Q-H,Dark);
        if(Elevated)
        {
            const FVector Center=(A+B)*.5-Up(1.09);
            City.D.Wall(Center,FVector(L+.32,Width,1.05),F,false);
            if(I%4==0)
                City.Box(B-Up(1.81),FVector(.81,Width+.58,.86),Steel,EMat::Matte,F,true);
        }
        for(double Sign:{-1.,1.})
        {
            const FVector P=A+U*(Half*Sign),W=B+V*(Half*Sign);
            const auto Mark=[&](double Offset,double Size,FColor Tint)
            {
                City.RoadLine(A+U*(Sign*Offset)+Up(.031),B+V*(Sign*Offset)+Up(.031),Size,Tint);
            };
            Mark(.23,.19,Amber);
            Mark(Half-1.23,.32,White);
            if(I%2) Mark((Half-1.2)*.5,.23,White);
            if(I%3==0) City.Box(B+V*(Sign*1.17)+Up(.044),FVector(.18,.19,.073),Amber,EMat::Lamp,F);
            City.Quad(P,W,W-H,P-H,Steel);
            if(!Elevated)
            {
                const FVector Toe=P+U*(Sign*6.),Foot=W+V*(Sign*6.);
                const FVector E(Toe.X,Toe.Y,City.D.Bed(Toe.X,Toe.Y)-.06);
                const FVector K(Foot.X,Foot.Y,City.D.Bed(Foot.X,Foot.Y)-.06);
                City.Quad(P,W,K,E,Concrete);
                City.D.Floor(P,W,K,E,ESurface::Gravel);
            }
            const FVector Top=P+Up(1.21),Cap=W+Up(1.21);
            City.Quad(P,Top,Cap,W,Concrete);
            City.Quad(Top,Top+U*(.62*Sign),Cap+V*(.62*Sign),Cap,Steel);
            City.Quad(Top+U*(.62*Sign),P-H,W-H,Cap+V*(.62*Sign),Steel);
            City.D.Wall((P+W)*.5+Up(.46),FVector(L+.5,.52,1.61),F,false);
            const FVector In=P-U*(Sign*.07),Out=W-V*(Sign*.07);
            City.Quad(In+Up(.42),In+Up(.86),Out+Up(.86),Out+Up(.42),
                      I%4==0 ? White:Accent);
            City.Quad(In+Up(.94),In+Up(1.03),Out+Up(1.03),Out+Up(.94),Beacon,EMat::Lamp);
            if(I%8==0 && FMath::Abs(I-TowerA)>4 && FMath::Abs(I-TowerB)>4)
            {
                const FVector Root=W+V*(Sign*.42),Arm=-V*Sign;
                City.Pole(Root,Root+Up(8.47),.23,.14,Dark,6);
                City.Pole(Root+Up(8.47),Root+Arm*2.4+Up(9.6),.15,.11,Steel,5);
                City.Box(Root+Arm*2.83+Up(9.6),FVector(.61,1.96,.18),White,EMat::Lamp,F,true);
                City.D.StreetLight(Root+Arm*2.83+Up(9.5),White,7200.f,25.f);
            }
        }
    }

    void Build(const TArray<FVector>& Control)
    {
        Spine=Ribbon(Control,false,6.);
        for(FVector& P:Spine)
        {
            P.Z=FMath::Max(P.Z,4.055);
            if(East&&P.X>4000.) P.Z=FMath::Max(P.Z,9.69);
            if(!East&&P.Y>=2860.) P.Z=FMath::Max(P.Z,20.055);
        }
        City.Map.Roads.Add(Spine);
        City.Map.RoadWidths.Add(float(Width));
        for(int32 I=0;I<Spine.Num();++I)
        {
            const FVector L=Spine[FMath::Max(I-1,0)],P=Spine[I],R=Spine[FMath::Min(I+1,Spine.Num()-1)];
            Side.Add(Right(R-L).GetSafeNormal2D());
            const double D=I==0?0.:Distance.Last()+FVector::Dist2D(L,P);
            Distance.Add(D);
        }
        TowerA=Station(East?669.:276.);
        TowerB=Station(East?1340.:733.);
        for(int32 I=1;I<Spine.Num();++I) Road(I);
        Pylon(TowerA);
        Pylon(TowerB);
        // Short concrete approach spans. Avoid the beach stage running below.
        for(double Along=(East?284.:165.);Along<Distance.Last()-(East?312.:227.);Along+=104.)
        {
            if(Along>Distance[TowerA]-79. && Along<Distance[TowerB]+79.) continue;
            const int32 I=Station(Along);
            const FVector P=Spine[I],F=-Right(Side[I]);
            if(!City.Open(P,31.,48,48)) continue;
            const double H=P.Z-City.D.Bed(P.X,P.Y);
            if(H<4.) continue;
            City.Solid(P-Up(H*.5+1.6),FVector(5.4,12.,H),Concrete,EMat::Matte,F,false);
            City.Box(P-Up(2.4),FVector(6.5,25.,1.98),Steel,EMat::Matte,F,true);
        }
    }
};
}

void FCity::Causeways()
{
    // 60. South Sound rises off the oval's seaward side, clears the beach
    // stage and joins the eastbound motorway before the southeast bend.
    FCrossing(*this,false).Build({
        {2476.,2942.,20.04},
        {2476.,2860.,20.04},
        {2468.,2770.,22.},
        {2414.,2660.,27.},
        {2284.,2510.,35.},
        {2104.,2300.,36.},
        {2002.,2180.,32.},
        {1945.,2050.,23.},
        {1968.,1923.,13.},
        {2017.,1850.,5.},
        {2084.,1811.,4.035},
        {2170.,1800.,4.035}
    });
    // 61. The eastern span points down the centre line of Mistral's middle
    // shelter. The two outer shelters remain open to the trial circuit.
    FCrossing(*this,true).Build({
        {2600.,1400.,4.035},
        {2611.,1325.,4.035},
        {2658.,1244.,5.},
        {2750.,1180.,8.5},
        {2880.,1130.,18.},
        {3120.,1058.,31.},
        {3420.,968.,37.},
        {3720.,878.,30.},
        {3910.,821.,20.},
        {4050.,782.,12.},
        {4144.,780.,9.69},
        {4357.,780.,9.69}
    });
}
}
