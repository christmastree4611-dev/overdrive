#include "IslandLumen.h"

namespace OD
{
namespace
{
constexpr double CableY=3128.,TrackOffset=6.47;
constexpr double Towers[]={3940.,4146.,4390.,4590.,4730.,4910.};
constexpr double Floors[]={22.78,63.21,119.44,165.7,192.16,174.52};
constexpr double Sag[]={3.61,4.27,3.52,2.24,2.75};

// Each cable has a shallow parabolic sag. Use the same curve for geometry,
// shuttle transforms, boarding checks and the passenger view.
double CableHeight(double X)
{
    for(int32 I=0;I<5;++I)
    {
        if(X>Towers[I+1]) continue;
        const double U=FMath::Clamp((X-Towers[I])/(Towers[I+1]-Towers[I]),0.,1.);
        return FMath::Lerp(Floors[I],Floors[I+1],U)-4.*U*(1.-U)*Sag[I];
    }
    return Floors[5];
}

double GondolaPhase(float Time,int32 Car)
{
    const double Half=FGondola::Period*.5;
    const double T=FMath::Fmod(double(Time)+Half*Car,double(FGondola::Period));
    return T<0.?T+FGondola::Period:T;
}
}

FVector FGondola::Stop(int32 Station)
{
    const int32 Slot=Station==0?0:5;
    return FVector(Towers[Slot],CableY,Floors[Slot]);
}

FVector FGondola::Entrance(int32 Station)
{
    return Station==0?FVector(3924.,3062.,14.07):FVector(4926.,3165.,164.08);
}

FVector FGondola::Position(float Time,int32 Car)
{
    const double T=GondolaPhase(Time,Car),Half=Period*.5;
    constexpr double Ease=5.;
    const double Elapsed=FMath::Clamp((T>=Half?T-Half:T)-Dwell,0.,double(Ride));
    double U=(Elapsed-.5*Ease)/(Ride-Ease);
    if(Elapsed<Ease) U=.5*Elapsed*Elapsed/Ease/(Ride-Ease);
    if(Elapsed>Ride-Ease) U=1.-.5*(Ride-Elapsed)*(Ride-Elapsed)/Ease/(Ride-Ease);
    const double X=FMath::Lerp(Towers[0],Towers[5],T>=Half?1.-U:U);
    return FVector(X,CableY+(Car?-TrackOffset:TrackOffset),CableHeight(X));
}

int32 FGondola::AtStop(float Time,int32 Car)
{
    const double T=GondolaPhase(Time,Car),Half=Period*.5;
    if(T<=Dwell) return 0;
    if(T>=Half&&T<=Half+Dwell) return 1;
    return INDEX_NONE;
}

FTransform FGondola::View(float Time,int32 Car)
{
    const FVector Seat=Position(Time,Car)+FVector(-3.24,Car?-.61:.61,1.71);
    return FTransform(FRotator(-11.42,Car?-164.:164.,0.),Seat);
}
}

namespace OD::Aurora::Lumen
{
namespace
{
struct FFunicular
{
    FCity& City;
    FIslandData& Data;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Slate=RGB(0x253248),Steel=RGB(0x6D879B),Stone=RGB(0xBCB9B4),Cream=RGB(0xF5F2E5);
    const FColor Mint=RGB(0x36F7CA),Pink=RGB(0xFF3678),Gold=RGB(0xFFC447),Glass=RGB(0x2D5869);

    explicit FFunicular(FCity& InCity):City(InCity),Data(City.D){}

    void Cables()
    {
        for(int32 I=1;I<5;++I)
        {
            const FVector Hub(Towers[I],CableY,Floors[I]+6.42);
            const double Height=Hub.Z-Data.Bed(Hub.X,Hub.Y)+1.56;
            const FVector Base=Hub-Up(Height);
            City.Solid(Base+Up(2.),FVector(7.7,8.3,4.3),Stone);
            City.Box(Base+Up(4.11),FVector(7.96,8.56,.65),Gold);
            City.Pole(Base,Hub,.034*Height+1.77,1.56,Steel,8,EMat::Metal);
            Data.Wall(Base+Up(Height*.5),FVector(4.39,4.39,Height),East,false);
            City.Solid(Hub+Up(.89),FVector(8.46,18.48,1.18),Slate,EMat::Metal,East,false);
            City.Box(Hub+Up(.89),FVector(8.76,18.78,.28),Mint,EMat::Lamp);
            for(double S:{-1.,1.})
            {
                const FVector Head=Hub+South*(S*TrackOffset);
                City.Pole(Hub-Up(8.),Hub+South*(S*3.78)+Up(.87),.31,.23,Stone,6);
                City.Box(Head+South*(S*2.41)+Up(1.65),FVector(.86,.83,.61),Pink,EMat::Lamp);
                for(int32 J=-2;J<=2;++J)
                {
                    const FVector Wheel=Head+East*(J*1.53)+Up(.42);
                    City.Pole(Wheel-South*.44,Wheel+South*.44,.594,.594,Steel,8,EMat::Metal);
                    City.Pole(Wheel+South*(S*.45),Wheel+South*(S*.49),.59,.118,Gold,8);
                }
            }
        }
        for(double S:{-1.,1.})
        {
            const auto Point=[&](double X)
            {
                return FVector(X,CableY+S*TrackOffset,CableHeight(X)+6.42);
            };
            for(int32 I=0;I<5;++I)
                for(int32 J=0;J<20;++J)
                {
                    const FVector A=Point(FMath::Lerp(Towers[I],Towers[I+1],J*.05));
                    const FVector B=Point(FMath::Lerp(Towers[I],Towers[I+1],(J+1)*.05));
                    City.Pole(A,B,.072,.072,Slate,4,EMat::Metal);
                    City.Pole(A+Up(.42),B+Up(.42),.061,.061,Steel,4,EMat::Metal);
                    if(J%4==1)
                    {
                        City.Pole(A+Up(.26),A+Up(.61),.235,.235,Pink,6,EMat::Lamp);
                        City.Pole(A+Up(.59),A+Up(.88),.235,.034,Pink,6,EMat::Lamp);
                    }
                }
        }
    }

    void Cabin(int32 Index)
    {
        if(!City.Owner) return;
        City.Detail=14;
        City.PropKey=Index;
        const FColor Hue=Index?Mint:Pink;
        const FVector Side=Index?South:-South;
        // Open picture windows give the in-cabin camera a clear view of the
        // real city below. The opaque tinted panes are confined to the doors.
        City.Box(-Up(.16),FVector(8.46,4.97,.32),Slate,EMat::Metal,East,true);
        City.Box(Up(.025),FVector(8.34,4.91,.057),Steel);
        City.Box(Up(3.11),FVector(8.46,5.12,.37),Hue,EMat::Metal,East,true);
        City.Box(Up(3.36),FVector(7.84,4.66,.18),Cream,EMat::Metal);
        City.Box(Up(2.92),FVector(7.96,4.63,.091),Slate,EMat::Matte,East,true);
        for(double S:{-1.,1.})
        {
            const FVector Front=East*(S*4.12);
            City.Box(Front+Up(.41),FVector(.24,4.89,.91),Hue,EMat::Metal,East,true);
            City.Box(Front+Up(.91),FVector(.28,4.91,.12),Steel,EMat::Metal,East,true);
            City.Box(Front+Up(.16),FVector(.28,4.91,.11),Cream,EMat::Lamp);
            City.Box(Front-Side*1.88+Up(.99),FVector(.26,.55,.17),Gold,EMat::Lamp);
            for(double W:{-1.,1.})
            {
                const FVector Frame=Front+Side*(W*2.32);
                City.Box(Frame+Up(1.51),FVector(.25,.28,3.04),Slate,EMat::Metal);
                City.Box(Frame+Up(1.6),FVector(.27,.31,1.86),Hue,EMat::Lamp);
            }
            const FVector Wing=East*(S*2.72)+Side*2.35;
            City.Box(Wing+Up(.47),FVector(2.78,.19,.97),Hue,EMat::Metal);
            City.Box(Wing-East*(S*1.39)+Up(1.5),FVector(.19,.21,3.),Slate,EMat::Metal);
            City.Box(Up(2.81)+Side*(S*1.36),FVector(7.45,.15,.091),Cream,EMat::Lamp,East,true);
            City.Pole(Up(3.36)+East*(S*1.94),Up(5.84)+East*(S*.57),.17,.14,Steel,5,EMat::Metal);
        }
        City.Box(-Side*2.35+Up(.45),FVector(8.36,.19,.94),Hue,EMat::Metal);
        City.Box(-Side*1.91+Up(.31),FVector(6.31,.74,.58),Slate);
        City.Box(-Side*1.91+Up(.63),FVector(6.31,.74,.12),Hue);
        City.Box(Up(5.91),FVector(2.33,.59,.69),Slate,EMat::Metal,East,true);
        City.Box(Up(6.29),FVector(1.89,.72,.24),Gold,EMat::Metal);
        City.Detail=15;
        for(int32 Leaf=0;Leaf<2;++Leaf)
        {
            City.PropKey=Index*2+Leaf;
            const FVector C=East*(Leaf?.631:-.631)+Side*2.47;
            City.Box(C+Up(.46),FVector(1.26,.12,.94),Steel,EMat::Metal);
            City.Box(C+Up(1.82),FVector(1.19,.08,1.85),Glass,EMat::Glass);
            City.Box(C+Up(2.83),FVector(1.26,.12,.18),Hue,EMat::Lamp);
            for(double S:{-1.,1.})
                City.Box(C+East*(S*.59)+Up(1.42),FVector(.071,.109,2.86),Slate,EMat::Metal);
        }
        City.Detail=0;
    }

    void Rail(FVector A,FVector B,FColor Hue)
    {
        const FVector F=(B-A).GetSafeNormal2D();
        const double L=FVector::Dist2D(A,B);
        if(L<.1) return;
        City.Quad(A+Up(.09),B+Up(.09),B+Up(.73),A+Up(.73),Steel,EMat::Metal);
        City.Pole(A+Up(.74),B+Up(.74),.067,.067,Hue,4,EMat::Lamp);
        City.Pole(A+Up(1.16),B+Up(1.16),.081,.081,Slate,5,EMat::Metal);
        const int32 Steps=FMath::CeilToInt(L/1.8);
        for(int32 I=0;I<=Steps;++I)
        {
            const FVector P=FMath::Lerp(A,B,double(I)/Steps);
            City.Pole(P,P+Up(1.16),.07,.07,Slate,4,EMat::Metal);
            if(I==Steps) continue;
            const FVector Q=FMath::Lerp(A,B,(I+.5)/Steps);
            Data.Wall(Q+Up(.49),FVector(L/Steps+.08,.139,1.64),F,false);
        }
    }

    void Station(int32 Index)
    {
        const double S=Index?1.:-1.;
        const FVector P=FGondola::Stop(Index),Foot=FGondola::Entrance(Index);
        const FVector Out=East*S,Face=South*S;
        const FColor Hue=Index?Mint:Pink;
        const TCHAR* Label=Index?TEXT("LUMEN HEIGHTS"):TEXT("PRISM STATION");
        const FVector Landing=P+Out*16.+Face*8.;
        const FVector Wide=East*2.65;
        const double Run=FVector::Dist2D(Foot,Landing);
        if(!Index) City.Slab(FVector(3940.,3059.,13.87),FVector(75.,22.,.40),Stone);
        Data.Floor(Foot-Wide,Landing-Wide,Landing+Wide,Foot+Wide);
        City.Quad(Foot-Wide-Up(.51),Foot+Wide-Up(.51),Landing+Wide-Up(.51),Landing-Wide-Up(.51),Slate);
        for(int32 J=0;J<64;++J)
        {
            const FVector Step=FMath::Lerp(Foot,Landing,(J+.5)/64.);
            City.Box(Step-Up(.13),FVector(5.31,Run/64.+.003,.263),J%8?Steel:Cream);
            if(J%4==0)
                City.Box(Step+Face*(Run/128.)-Up(.063),FVector(5.26,.052,.064),Hue,EMat::Lamp);
        }
        for(double K:{-1.,1.})
        {
            const FVector A=Foot+Wide*K,B=Landing+Wide*K;
            City.Quad(A-Up(.55),B-Up(.55),B+Up(.031),A+Up(.031),Slate);
            Rail(A,B,Hue);
            const FVector Post=Foot+Wide*(K*1.37);
            City.Solid(Post+Up(2.61),FVector(.46,.49,5.43),Slate);
            for(double L:{.77,4.1}) City.Box(Post+Up(L),FVector(.54,.56,.69),Hue,EMat::Lamp);
        }
        City.Board(Foot+Up(5.43),Face,10.46,1.74,Label,Slate,Hue);
        City.Paint(Foot+Face*2.+Up(.062),-Face,TEXT("GONDOLA"),1.21,Cream);

        // The outside landing turns behind the parked cabin, keeping the
        // whole staircase clear when a car arrives from the opposite end.
        const auto Platform=[&](FVector C,double W,double D)
        {
            City.Box(C-Up(.49),FVector(W,D,.98),Stone,EMat::Matte,East,true);
            Data.Wall(C-Up(.49),FVector(W,D,.98),East,true);
        };
        Platform(P+Out*3.,31.3,7.44);
        Platform(P+Out*16.+Face*5.85,5.3,4.31);
        Rail(Landing+Out*2.65,P+Out*18.65-Face*3.72,Hue);
        Rail(Landing-Out*2.65,P+Out*13.35+Face*3.72,Hue);
        Rail(P+Out*18.65-Face*3.72,P+Out*13.35-Face*3.72,Hue);
        Rail(P-Out*12.65-Face*3.72,P-Out*12.65+Face*3.72,Hue);
        for(double K:{-1.,1.})
        {
            const FVector Edge=P+South*(K*3.72);
            Rail(Edge-Out*12.65,Edge-Out*1.54,Hue);
            Rail(Edge+Out*1.54,Edge+Out*13.35,Hue);
            City.Stripe(Edge-Out*12.65-South*(K*.44)+Up(.034),
                        Edge+Out*13.35-South*(K*.44)+Up(.034),.28,Gold);
            City.Box(Edge+Up(.035),FVector(3.08,.27,.07),Mint,EMat::Lamp);
        }
        City.Ring(P+Up(.044),1.82,.115,Hue,32,EMat::Lamp);
        City.Box(P+Up(7.91),FVector(31.4,23.73,1.1),Slate,EMat::Metal,East,true);
        Data.Wall(P+Up(7.91),FVector(31.4,23.73,1.1));
        City.Box(P+Up(8.43),FVector(32.64,24.54,.45),Hue,EMat::Lamp,East,true);
        for(int32 J=-4;J<=4;++J)
        {
            const FVector Beam=P+East*(J*3.43)+Up(7.28);
            City.Box(Beam,FVector(.33,23.67,.16),Cream,EMat::Lamp,East,true);
        }
        for(double K:{-1.,1.})
        {
            const FVector Edge=P+South*(K*10.66);
            City.Board(Edge+South*(K*1.7)+Up(7.11),South*K,29.,3.16,Label,Slate,Hue);
            for(double L:{-1.,1.})
            {
                const FVector Column=Edge+East*(L*10.47);
                const double H=Column.Z-Data.Bed(Column.X,Column.Y)+9.;
                City.Solid(Column+Up(7.73-H*.5),FVector(1.16,1.16,H),Steel,EMat::Metal);
                City.Pole(Column+Up(3.39),Column+Up(7.33)-South*(K*4.6),.22,.18,Stone,6);
                City.Box(Column+Up(2.),FVector(1.24,1.24,.89),Hue,EMat::Lamp);
            }
            City.Solid(P+East*(K*9.6)-Up(8.11),FVector(2.36,6.15,14.64),Steel,EMat::Metal);
        }
        if(City.Owner) Data.StreetLight(P+Up(6.48),Cream,803.f,21.f);
    }
};
}

void Cableway(FCity& City)
{
    const int32 Saved=City.Detail;
    City.Detail=0;
    FFunicular Lift(City);
    Lift.Cables();
    for(int32 I=0;I<2;++I)
    {
        Lift.Station(I);
        Lift.Cabin(I);
    }
    City.Detail=Saved;
}
}
