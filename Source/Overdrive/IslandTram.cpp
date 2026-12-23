#include "IslandPrivate.h"

namespace OD
{
namespace
{
constexpr double StationX[]={-700.,-300.,100.,500.,700.};
constexpr double TrainFloor=18.55,TrackGauge=2.35;
struct FShuttleSample
{
    FVector Pos;
    double Door;
    int32 Stop;
};

// Twenty metre-per-second cruise with five seconds of acceleration and
// braking, seven seconds of dwell, and opposite departures at the termini.
FShuttleSample Shuttle(float Time,int32 Line)
{
    const double Sign=Line==0?-1.:1.;
    constexpr double Speed=20.,Rise=5.,Dwell=7.;
    constexpr int32 Legs=2*(FTram::Count-1);
    const double Cycle=2.*(StationX[FTram::Count-1]-StationX[0])/Speed+Legs*(Rise+Dwell);
    double Elapsed=FMath::Fmod(FMath::Max(0.,double(Time)),Cycle);
    for(int32 I=0;I<Legs;++I)
    {
        const auto Index=[&](int32 K)
        {
            const int32 Id=K<FTram::Count?K:Legs-K;
            return Line==0?Id:FTram::Count-1-Id;
        };
        const int32 Start=Index(I),End=Index(I+1);
        const double X=StationX[Start],Length=FMath::Abs(StationX[End]-X);
        const double Duration=Length/Speed+Rise;
        if(Elapsed<Dwell+Duration || I==Legs-1)
        {
            const double T=FMath::Clamp(Elapsed-Dwell,0.,Duration);
            const double Run=T<Rise ? Speed*T*T/(2.*Rise):
                T>Duration-Rise ? Length-Speed*(Duration-T)*(Duration-T)/(2.*Rise):Speed*(T-.5*Rise);
            const double Door=Aurora::Ramp(.28,1.26,Elapsed)*Aurora::Ramp(6.69,5.72,Elapsed);
            const double Along=FMath::Lerp(X,StationX[End],Run/Length);
            return {FVector(Along,200.+Sign*TrackGauge,TrainFloor),Door,Door>.97?Start:INDEX_NONE};
        }
        Elapsed-=Dwell+Duration;
    }
    return {FVector(0.,200.+Sign*TrackGauge,TrainFloor),0.,INDEX_NONE};
}
}

const TCHAR* FTram::Name(int32 Stop)
{
    static const TCHAR* Titles[]={TEXT("WEST END"),TEXT("CIVIC"),TEXT("GARDEN"),TEXT("NEON PARK"),TEXT("ARTS")};
    return Titles[FMath::Clamp(Stop,0,Count-1)];
}

FVector FTram::Station(int32 Stop,int32 Line)
{
    return FVector(StationX[FMath::Clamp(Stop,0,Count-1)],Line==0?193.21:206.79,TrainFloor);
}

FVector FTram::Entrance(int32 Stop,int32 Line)
{
    const double X=StationX[FMath::Clamp(Stop,0,Count-1)];
    return FVector(X-75.,Line==0?182.:218.,4.14);
}

FVector FTram::Position(float Time,int32 Line) { return Shuttle(Time,Line).Pos; }
int32 FTram::AtStop(float Time,int32 Line) { return Shuttle(Time,Line).Stop; }

void FIslandData::Transit(float Time)
{
    for(int32 Line=0;Line<2;++Line)
    {
        const FShuttleSample State=Shuttle(Time,Line);
        Trains[Line]=State.Pos;
        for(int32 K=0;K<3;++K)
            if(auto* Mesh=Shuttles[Line*3+K].Get())
            {
                const double Offset=K==0?0.:(K==1?-1.23:1.23)*State.Door;
                Mesh->SetWorldLocation((State.Pos+FVector::ForwardVector*Offset)*100.);
            }
    }
}
}

namespace OD::Aurora
{
namespace
{
struct FMetro
{
    FCity& City;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Slate=RGB(0x304456),Ink=RGB(0x132839),Steel=RGB(0x697886),Aluminium=RGB(0xA8B7BD);
    const FColor White=RGB(0xE3E9E7),Cream=RGB(0xFFF1CB),Amber=RGB(0xFFB82E),Mint=RGB(0x3FF7CF);
    explicit FMetro(FCity& InCity):City(InCity) {}

    void Train(int32 Line)
    {
        if(!City.Owner) return;
        const FColor Paint=Line==0?RGB(0x0BAB98):RGB(0xFF6441);
        const FColor Glazing=RGB(0x284E65);
        const double Sign=Line==0?-1.:1.;
        City.Detail=11;
        for(int32 J=-1;J<=1;++J)
        {
            const FVector C=East*(J*15.38);
            City.PropKey=Line*3;
            // Low-floor articulated cars. Windows, sliding pocket doors and
            // wheels share the train transform, with separate door banks.
            City.Box(C-Up(.29),FVector(14.83,3.39,.58),Ink,EMat::Metal,East,true);
            City.Box(C+Up(2.83),FVector(14.8,3.39,.36),White,EMat::Metal,East,true);
            City.Box(C+Up(3.17),FVector(10.7,2.8,.41),Steel,EMat::Metal);
            City.Box(C+Up(2.61),FVector(13.81,.27,.13),Cream,EMat::Lamp,East,true);
            for(int32 K=-3;K<=3;++K)
                City.Box(C+East*(K*1.28)+Up(3.4),FVector(.81,2.34,.12),Ink,EMat::Metal);
            for(double S:{-1.,1.})
            {
                const FVector Axle=C+East*(S*5.51)-Up(.47);
                City.Box(Axle,FVector(2.8,2.63,.5),Slate,EMat::Metal,East,true);
                for(double R:{-1.,1.})
                {
                    const FVector Wheel=Axle+South*R+East*(R*.95);
                    City.Pole(Wheel-South*(R*.41),Wheel+South*(R*.19),.27,.27,Ink,8,EMat::Metal);
                }
                const FVector Wall=C+South*(S*1.58);
                City.Box(Wall+Up(2.51),FVector(14.79,.26,.41),White);
                City.Box(Wall+Up(2.68)+South*(S*.14),FVector(14.81,.06,.12),Paint,EMat::Lamp);
                if(S!=Sign)
                    City.Box(Wall+Up(1.2),FVector(2.7,.18,2.4),White);
                for(double E:{-1.,1.})
                {
                    const FVector Section=Wall+East*(E*4.32);
                    City.Box(Section+Up(.51),FVector(6.15,.24,1.02),White);
                    City.Box(Section+Up(.54)+South*(S*.13),FVector(6.15,.045,.54),Paint);
                    City.Box(Section+Up(1.67),FVector(6.15,.21,1.47),Glazing,EMat::Glass);
                    City.Box(Section+Up(2.23)+South*(S*.12),FVector(6.11,.06,.097),Cream,EMat::Lamp);
                    for(int32 I=-1;I<=1;++I)
                        City.Box(Section+East*(I*2.02)+Up(1.68),FVector(.12,.26,1.41),Ink);
                    City.Box(Section-South*(S*.43)+Up(.36),FVector(5.32,.67,.65),Slate);
                    City.Box(Section-South*(S*.56)+Up(.69),FVector(5.31,.59,.13),Paint);
                    City.Pole(C+East*(E*1.54)+South*(S*.96),C+East*(E*1.54)+South*(S*.96)+Up(2.68),.055,.055,Amber,5,EMat::Metal);
                }
            }
            if(J==0)
            {
                for(double S:{-1.,1.})
                    for(int32 I=-1;I<=1;++I)
                        City.Box(East*(S*7.69+I*.2)+Up(1.24),FVector(.19,I?3.18:3.38,3.1),I?Steel:Ink,EMat::Rubber,East,true);
            }
            else
            {
                const FVector Nose=C+East*(J*7.31),Face=East*double(J);
                const FVector Top=Nose+Up(2.83),Low=Nose+Face*.72+Up(.87);
                const FVector W=South*1.61;
                City.Quad(Low-W,Low+W,Top+W,Top-W,Glazing,EMat::Glass);
                City.Box(Nose+Up(.37)+Face*.38,FVector(1.,3.31,1.21),Paint,EMat::Metal,East,true);
                City.Box(Nose+Up(2.54)+Face*.16,FVector(.34,3.04,.58),Ink);
                City.Text(Nose+Up(2.52)+Face*.34,Face,TEXT("AURORA"),.31,Amber);
                for(double S:{-1.,1.})
                {
                    City.Box(Low+South*(S*1.08)+Face*.2-Up(.26),FVector(.13,.69,.23),White,EMat::Lamp);
                    City.Pole(Low+W*S,Top+W*S,.13,.13,White,5,EMat::Metal);
                    City.Tri(Nose+W*S+Up(.84),Low+W*S,Top+W*S,Ink);
                }
            }
            for(int32 K=1;K<=2;++K)
            {
                City.PropKey=Line*3+K;
                const FVector Door=C+South*(Sign*1.768)+East*(K==1?-.623:.623);
                City.Box(Door+Up(1.19),FVector(1.237,.11,2.38),Paint,EMat::Metal);
                City.Box(Door+Up(1.61)+South*(Sign*.06),FVector(.93,.061,1.11),Glazing,EMat::Glass);
                City.Box(Door+Up(.45)+South*(Sign*.06),FVector(.97,.06,.092),White);
            }
        }
        City.Detail=0;
    }

    void Track()
    {
        for(int32 I=-19;I<19;++I)
        {
            const FVector C(I*40.+20.,200.,17.31);
            City.Box(C,FVector(40.,8.92,.75),Steel,EMat::Matte,East,true);
            City.D.Wall(C,FVector(40.,8.92,.75));
            City.Box(C-Up(.68),FVector(40.,5.6,.78),Slate,EMat::Matte,East,true);
            for(double S:{-1.,1.})
            {
                City.Box(C+South*(S*4.42)-Up(.18),FVector(40.,.47,1.06),White,EMat::Matte,East,true);
                City.Box(C+South*(S*4.68)-Up(.36),FVector(40.,.061,.19),S>0.?Amber:Mint,EMat::Lamp);
                for(double V:{-1.,1.})
                    City.Box(C+South*(S*TrackGauge+V)+Up(.46),FVector(40.,.14,.21),Ink,EMat::Metal);
            }
            City.Detail=1;
            for(int32 K=0;K<12;++K)
                City.Box(C+East*((K-5.5)*40./12.)+Up(.41),FVector(.34,7.76,.093),Aluminium);
            City.Detail=0;
        }
        for(double S:{-1.,1.})
        {
            const FVector Stop(S*753.,200.,18.32);
            City.Solid(Stop,FVector(1.22,9.03,1.38),Ink);
            for(int32 K=-4;K<=4;++K)
                City.Box(Stop+South*K,FVector(1.31,.54,1.42),K%2?Amber:White);
        }
        // Portal frames span the carriageway. No columns in intersections or
        // traffic lanes. Tall vehicles clear the lowest transverse beam.
        for(int32 Block=-700;Block<=700;Block+=200)
            for(double Step:{-70.,-8.,72.})
            {
                const FVector C(Block+Step,200.,16.72);
                City.Box(C,FVector(1.58,30.,1.16),Aluminium,EMat::Matte,East,true);
                City.D.Wall(C,FVector(1.58,30.,1.16),East,false);
                for(double S:{-1.,1.})
                {
                    const FVector Root(C.X,200.+S*13.91,4.135);
                    City.Solid(Root+Up(6.43),FVector(1.45,1.46,12.88),White);
                    City.Box(Root+Up(.62),FVector(1.78,1.78,1.24),Slate);
                    City.Box(Root+Up(2.02),FVector(1.58,1.58,.42),S>0.?Amber:Mint,EMat::Lamp);
                    City.Pole(Root+Up(8.21),C+South*(S*5.6),.72,.75,Steel,6);
                }
            }
    }

    void Station(int32 ID,int32 Line)
    {
        const double S=Line==0?-1.:1.;
        const FVector Out=South*S,P=FTram::Station(ID,Line),Edge=P+Out*2.69;
        const FColor Hues[]={RGB(0xE76443),RGB(0x1D8493),RGB(0x83BA44),RGB(0x9F59D4),RGB(0xE44396)};
        const FColor Hue=Hues[ID];
        const TCHAR* Name=FTram::Name(ID);
        const auto Platform=[&](FVector C,double Width,double Depth)
        {
            const FVector Size(Width,Depth,.76);
            City.Box(C-Up(.38),Size,White,EMat::Matte,East,true);
            City.D.Wall(C-Up(.38),Size);
        };
        Platform(P,96.,5.44);
        City.Stripe(P-East*47.91-Out*2.31+Up(.028),P+East*47.91-Out*2.31+Up(.028),.34,Amber);
        City.Box(Edge-Up(.45),FVector(96.,.33,1.26),Hue,EMat::Matte,East,true);
        City.Box(Edge+Out*.17-Up(.71),FVector(96.,.08,.18),White,EMat::Lamp);
        for(double Offset:{-44.,-15.,15.,43.})
        {
            const FVector PoleBase=Edge+East*Offset;
            City.Solid(PoleBase+Up(2.35),FVector(.31,.27,4.71),Ink,EMat::Metal);
            City.Pole(PoleBase+Up(3.12),PoleBase-Out*4.65+Up(4.68),.13,.21,Slate,5);
        }
        City.Board(Edge+Up(2.69),Out,21.,3.16,Name,Ink,White);
        City.Board(Edge-Up(1.36),Out,28.,1.86,Name,Hue,White);
        City.Board(Edge-Up(1.36),-Out,28.,1.86,Name,Hue,White);
        for(double Side:{-1.,1.})
        {
            City.Board(Edge+East*(Side*29.)-Out*.24+Up(2.62),-Out,8.21,1.16,Name,Ink,White);
            const FVector Bench=Edge+East*(Side*18.)-Out*.55;
            City.Box(Bench+Up(.57),FVector(6.19,.81,.19),Hue,EMat::Metal,East,true);
            for(double K:{-1.,1.})
                City.Box(Bench+East*(K*2.2)+Up(.22),FVector(.28,.71,.53),Slate);
        }
        const FVector Roof=P+Up(4.76);
        City.Box(Roof,FVector(97.,6.52,.35),Slate,EMat::Metal,East,true);
        City.D.Wall(Roof,FVector(97.,6.52,.35));
        City.Box(Roof+Out*3.2,FVector(97.,.23,.54),Hue);
        City.Box(Roof-Out*1.6-Up(.23),FVector(95.,.18,.17),Cream,EMat::Lamp,East,true);
        const auto Rail=[&](FVector A,FVector B)
        {
            const double Length=FVector::Dist(A,B);
            const int32 N=FMath::CeilToInt(Length/3.21);
            for(int32 J=0;J<=N;++J)
            {
                const FVector Base=FMath::Lerp(A,B,double(J)/N);
                City.Pole(Base,Base+Up(1.24),.072,.069,Steel,5);
            }
            for(double T:{.43,1.22}) City.Pole(A+Up(T),B+Up(T),.07,.07,T<1.?Hue:Steel,5);
            City.D.Wall((A+B)*.5+Up(.58),FVector(Length,.15,1.21),(B-A)/Length,false);
        };
        Rail(Edge-East*48.,Edge-East*39.);
        Rail(Edge-East*32.8,Edge+East*48.);
        for(double Side:{-1.,1.}) Rail(Edge+East*(Side*48.),Edge+East*(Side*48.)-Out*5.28);

        // Accessible straight stairs set back from the kerb. The underside
        // has headroom for foot traffic all the way into the next block.
        const FVector Foot=FTram::Entrance(ID,Line),Top=Foot+East*36.+Up(TrainFloor-Foot.Z);
        const FVector W=South*1.81;
        City.D.Floor(Foot-W,Top-W,Top+W,Foot+W);
        City.Quad(Foot-W-Up(.45),Foot+W-Up(.45),Top+W-Up(.45),Top-W-Up(.45),Slate);
        City.Detail=1;
        for(int32 J=0;J<84;++J)
        {
            const FVector C=FMath::Lerp(Foot,Top,(J+.5)/84.);
            City.Box(C-Up(.094),FVector(36./84.,3.62,.188),J%7?Steel:White);
        }
        City.Detail=0;
        for(double K:{-1.,1.})
        {
            const FVector A=Foot+W*K,B=Top+W*K;
            City.Quad(A-Up(.59),B-Up(.59),B+Up(.055),A+Up(.055),Hue);
            City.Pole(A+Up(1.11),B+Up(1.11),.071,.071,Steel,5);
            for(int32 J=0;J<18;++J)
            {
                const FVector Start=FMath::Lerp(A,B,J/18.),Center=FMath::Lerp(A,B,(J+.5)/18.);
                City.Pole(Start,Start+Up(1.11),.06,.06,Steel,5);
                City.D.Wall(Center+Up(.51),FVector(2.01,.14,1.96),East,false);
            }
        }
        for(int32 J=1;J<=3;++J)
        {
            const FVector C=FMath::Lerp(Foot,Top,J*.25);
            const double Height=C.Z-Foot.Z-.67;
            City.Solid(C-Up(.71+Height*.5),FVector(.82,2.06,Height),White,EMat::Matte,East,false);
        }
        Platform(Top+East*3.-Out*3.45,6.,10.62);
        Rail(Top+East*6.+Out*1.85,Top+East*6.-Out*8.74);
        Rail(Top+Out*1.85,Top+East*6.+Out*1.85);
        Rail(Top-Out*1.85,Top-Out*8.74);
        const FVector Sign=Foot-East*1.8-Out*2.38;
        City.Pole(Sign,Sign+Up(3.72),.09,.087,Slate);
        City.Board(Sign+Up(3.26),-East,4.76,1.02,Name,Ink,White);
        City.Box(Sign+Up(2.24),FVector(.48,.51,.53),Hue,EMat::Lamp);
        City.Paint(Foot-East*3.7+Up(.02),East,TEXT("RAIL"),1.03,White);
    }
};
}

void FCity::LightRail()
{
    FMetro Metro(*this);
    Metro.Track();
    for(int32 Line=0;Line<2;++Line)
    {
        Metro.Train(Line);
        for(int32 ID=0;ID<FTram::Count;++ID) Metro.Station(ID,Line);
    }
    D.Transit(0.f);
}
}
