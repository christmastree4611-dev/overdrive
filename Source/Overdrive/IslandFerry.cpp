#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
// Northstar's six express ramps form one continuous closed course. Decks
// two and three have concentric, independently banked, opposing hairpins.
// The cut-outs in both floors are real openings, including for downward rays.
struct FFerry
{
    static constexpr double West=3168.,Left=3192.,RightLane=3234.,EastLane=3258.;
    static constexpr double Fore=234.,Aft=480.,Mid=3213.,Rise=8.5,Base=6.4;
    static constexpr double Quay=3.985,BoardX=3080.,Hinge=3134.;
    static constexpr double NorthDoor=201.,SouthDoor=550.;
    static constexpr double Radius=11.;
    FCity& City;
    FIslandData& Data;
    TArray<FVector> Lap;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Trim=RGB(0xE9EAE0),Steel=RGB(0x405166),Ink=RGB(0x172A42),Gold=RGB(0xFFBB33);
    const FColor Tar=RGB(0x49515B),Bay=RGB(0x6D7881),Blue=RGB(0x27528B),Orange=RGB(0xFA4A33);
    const FColor Levels[4]={RGB(0x32D8C8),RGB(0xFF9741),RGB(0x509AFA),RGB(0xEF476C)};
    explicit FFerry(FCity& C):City(C),Data(C.D) {}

    static double Z(int32 L) { return Base+L*Rise; }
    static FVector At(double X,double Y,int32 L) { return FVector(X,Y,Z(L)); }
    static FVector Gangway(double X,double Y)
    {
        return FVector(X,Y,Quay+(Base-Quay)*Ramp(BoardX,Hinge,X));
    }
    static void Connect(TArray<FVector>& Path,FVector To,double Step=4.)
    {
        if(!Path.Num()) { Path.Add(To); return; }
        const FVector From=Path.Last();
        if(From.Equals(To,.001)) return;
        const int32 N=FMath::CeilToInt(FVector::Dist(From,To)/Step);
        for(int32 I=1;I<=N;++I) Path.Add(FMath::Lerp(From,To,double(I)/N));
    }

    void Floor(double X,double Y,double W,double H,int32 L)
    {
        const FVector C=At(X,Y,L),A=East*(W*.5),B=South*(H*.5);
        City.Box(C-Up(.37),FVector(W,H,.688),Bay,EMat::Road,East,true);
        Data.Floor(C-A-B,C+A-B,C+A+B,C-A+B);
        // Offset the solid ceiling below the wheel patch, so tyres driving
        // across a seam never strike a 90-degree wall in the adjacent plate.
        Data.Wall(C-Up(.595),FVector(W,H,.2),East,false);
    }

    void Plates()
    {
        for(int32 L=0;L<4;++L)
        {
            Floor(Mid,196.,114.,76.,L);
            Floor(Mid,526.,114.,92.,L);
            Floor(Mid,357.,18.,246.,L);
            for(double X:{West,Left,RightLane,EastLane})
            {
                const bool Hole=X==Left||X==EastLane||L==1||L==2;
                const double A=X<Mid?269.:307.,B=X<Mid?415.:445.;
                if(Hole)
                {
                    Floor(X,(Fore+A)*.5,24.,A-Fore,L);
                    Floor(X,(B+Aft)*.5,24.,Aft-B,L);
                }
                else Floor(X,357.,24.,246.,L);
            }
        }
    }

    // The coloured edge bars echo the next floor in both directions.
    void PaintLane(FVector A,FVector B,FColor Hue,int32 Tick)
    {
        const FVector R=Right(B-A).GetSafeNormal2D();
        City.Quad(A-R*11.,B-R*11.,B+R*11.,A+R*11.,Tar,EMat::Road);
        for(double S:{-1.,1.})
        {
            const FVector Edge=R*(S*9.94)+Up(.022);
            City.Stripe(A+Edge,B+Edge,.61,Tick%2?Hue:Trim);
            City.Stripe(A+Edge-R*(S*.58),B+Edge-R*(S*.58),.12,Hue,EMat::Lamp);
        }
        if(Tick%3==0) City.Stripe(A+Up(.018),B+Up(.018),.135,Trim);
    }

    void FlatLane(FVector A,FVector B,FColor Hue)
    {
        Connect(Lap,A);
        const int32 N=FMath::CeilToInt(FVector::Dist(A,B)/4.);
        FVector Last=A;
        for(int32 I=1;I<=N;++I)
        {
            const FVector P=FMath::Lerp(A,B,double(I)/N);
            Lap.Add(P);
            PaintLane(Last,P,Hue,I);
            Last=P;
        }
    }

    void RampLane(double X,int32 From,int32 To,bool Start=false)
    {
        const bool Northbound=X<Mid;
        const FVector Along=Northbound?-South:South;
        const double A=Northbound?415.:307.,B=Northbound?269.:445.;
        const FVector Entry=At(X,A,From),Exit=At(X,B,To);
        const FColor Hue=Levels[To];
        const double StartY=Start?294.:(Northbound?Aft:Fore);
        FlatLane(At(X,StartY,From),Entry,Hue);
        FVector Old=Entry;
        constexpr int32 Count=40;
        const FVector W=East*12.;
        for(int32 I=1;I<=Count;++I)
        {
            const double T=double(I)/Count;
            FVector P=FMath::Lerp(Entry,Exit,T);
            P.Z=FMath::Lerp(Entry.Z,Exit.Z,Ramp(0.,1.,T));
            Lap.Add(P);
            const FVector L=Northbound?W:-W;
            City.Quad(Old-L-Up(.029),P-L-Up(.029),P+L-Up(.029),Old+L-Up(.029),Bay,EMat::Road);
            Data.Floor(Old-L,P-L,P+L,Old+L);
            PaintLane(Old,P,Hue,I);
            if(I==5||I==21||I==37)
                for(double S:{-1.,1.})
                {
                    const FVector Mark=Old+East*(S*4.1)+Up(.045);
                    const FVector Tip=P+East*(S*4.1)+Up(.045);
                    for(double U:{-1.,1.}) City.Stripe(Mark+East*(1.58*U),Tip,.47,Hue);
                }
            Old=P;
        }
        FlatLane(Exit,At(X,Northbound?Fore:Aft,To),Hue);

        const FVector Low=From<To?Entry:Exit,High=From<To?Exit:Entry;
        const FVector Direction=From<To?Along:-Along;
        const FVector Gate=Low+Up(Rise);
        City.Solid(Gate+Up(.85),FVector(24.,.67,1.71),Steel,EMat::Matte,East,false);
        City.Box(Gate+Up(1.41),FVector(23.98,.73,.27),Hue,EMat::Lamp);
        const FVector Apron=High-Up(Rise);
        City.Solid(Apron+Up(4.09),FVector(24.,.47,8.18),Steel,EMat::Metal,East,false);
        City.Board(Apron+Direction*.32+Up(3.64),Direction,11.8,2.,TEXT("PARK"),Ink,Levels[FMath::Min(From,To)]);
        for(double S:{-1.,1.})
        {
            const FVector A0=Entry+East*(S*11.51),B0=Exit+East*(S*11.51);
            FVector Last=A0;
            for(int32 I=1;I<=10;++I)
            {
                const double T=.1*I;
                FVector P=FMath::Lerp(A0,B0,T);
                P.Z=FMath::Lerp(A0.Z,B0.Z,Ramp(0.,1.,T));
                City.Pole(Last+Up(1.16),P+Up(1.16),.095,.095,Hue,4,EMat::Lamp);
                Last=P;
            }
        }
    }

    void Curve(double X,double EndX,int32 L,bool North)
    {
        const double R=FMath::Abs(X-EndX)*.5;
        const FVector C=At((X+EndX)*.5,North?Fore:Aft,L);
        const FColor Hue=Levels[L];
        const int32 N=2*FMath::CeilToInt(PI*R/6.8);
        const auto Arc=[&](int32 I,double Side)
        {
            const double A=PI*I/N;
            // Feather the home turn in after its tangent merge, keeping
            // every tyre level as a car boards from the public quay.
            const double Blend=L==0?Ramp(.5,.72,double(I)/N):1.;
            const double Bank=.025*FMath::Square(FMath::Sin(A))*Blend;
            return C+Az(A)*((North?-1.:1.)*(R+Side))+Up(Bank*(Radius+Side));
        };
        Connect(Lap,Arc(0,0.));
        for(int32 I=1;I<=N;++I)
        {
            const FVector A=Arc(I-1,-Radius),B=Arc(I-1,Radius),D=Arc(I,-Radius),E=Arc(I,Radius);
            City.Quad(A,B,E,D,Tar,EMat::Road);
            Data.BankedFloor(A,B,E,D);
            const FVector Center=Arc(I,0.);
            if(I%3==1) City.Stripe(Lap.Last()+Up(.022),Center+Up(.022),.16,Trim);
            Lap.Add(Center);
            for(double S:{-1.,1.})
            {
                const FVector BarA=Arc(I-1,S*10.45),BarB=Arc(I,S*10.45);
                City.Stripe(BarA+Up(.018),BarB+Up(.018),.9,I%2?Trim:Hue);
                const FVector P=Arc(I-1,S*9.67),Q=Arc(I,S*9.67);
                City.Stripe(P+Up(.022),Q+Up(.022),.17,Hue,EMat::Lamp);
                // A shared crash wall separates the two nested lanes.
                if(R>40.&&S<0.) continue;
                if(L==0&&S>0.&&I<=N/2) continue; // opening onto the boarding ramp
                const FVector U=Arc(I-1,S*11.64),V=Arc(I,S*11.64);
                const FVector F=(V-U).GetSafeNormal2D();
                const FVector Wall=(U+V)*.5;
                const double W=FVector::Dist2D(U,V)+.09;
                City.Solid(Wall+Up(.42),FVector(W,.61,2.11),Steel,EMat::Matte,F,false);
                City.Box(Wall+Up(.96),FVector(W,.63,.45),I%3==0?Hue:Trim,EMat::Matte,F);
                if(S>0.&&I%6==3)
                {
                    const FVector Face=Right(F);
                    City.Board(Wall+Face*.38+Up(2.12),Face,3.33,2.,TEXT(">>"),Ink,Hue);
                }
            }
        }
    }

    void Route()
    {
        RampLane(EastLane,0,1,true);
        Curve(EastLane,West,1,false);
        RampLane(West,1,2);
        Curve(West,EastLane,2,true);
        RampLane(EastLane,2,3);
        Curve(EastLane,Left,3,false);
        RampLane(Left,3,2);
        Curve(Left,RightLane,2,true);
        RampLane(RightLane,2,1);
        Curve(RightLane,Left,1,false);
        RampLane(Left,1,0);
        Curve(Left,EastLane,0,true);
        FlatLane(At(EastLane,Fore,0),At(EastLane,294.,0),Levels[0]);
        const FVector GridP=Lap[0]+Up(.038);
        for(int32 I=-9;I<9;++I)
            City.Stripe(GridP+East*I-South*(I%2?.91:0.),GridP+East*(I+1)-South*(I%2?.91:0.),.91,Trim);
        City.Map.Roads.Add(MoveTemp(Lap));
        City.Map.RoadWidths.Add(18.f);
    }

    void Gangplank(double Y)
    {
        const FVector W=South*14.5;
        FVector A=Gangway(BoardX,Y);
        for(int32 I=1;I<=18;++I)
        {
            const FVector B=Gangway(BoardX+3.*I,Y);
            City.Quad(A-W,B-W,B+W,A+W,Tar,EMat::Road);
            Data.Floor(A-W,B-W,B+W,A+W);
            City.Quad(A+W-Up(.69),B+W-Up(.69),B-W-Up(.69),A-W-Up(.69),Ink);
            Data.Wall((A+B)*.5-Up(.6),FVector(3.07,29.,.23),East,false);
            for(double S:{-1.,1.})
            {
                const FVector L=A+W*S,R=B+W*S,M=(L+R)*.5;
                City.Quad(L-Up(.87),R-Up(.87),R+Up(1.18),L+Up(1.18),I%2?Orange:Trim);
                Data.Wall(M+Up(.54),FVector(3.1,.25,1.44),East,false);
                City.Pole(L+Up(1.23),R+Up(1.23),.12,.12,Gold,5,EMat::Lamp);
                City.Stripe(L-W*(S*.086)+Up(.035),R-W*(S*.086)+Up(.035),.59,I%2?Gold:Ink);
            }
            if(I%2==0) City.Stripe(A+Up(.03),B+Up(.03),.21,Trim);
            A=B;
        }
        const double Span=3156.-Hinge;
        if(Y==NorthDoor)
        {
            Floor(Hinge+Span*.5,Y,Span,29.,0);
            for(double S:{-1.,1.}) City.Solid(A+East*(Span*.5)+W*S+Up(.58),FVector(Span,.51,1.36),Ink,EMat::Matte,East,false);
        }
        else
        {
            Floor(Hinge+Span*.5,542.,Span,58.,0);
            City.Solid(A+East*(Span*.5)+South*20.5+Up(.58),FVector(Span,.51,1.36),Ink,EMat::Matte,East,false);
            City.Solid(A+East*(Span*.5)-South*36.5+Up(.58),FVector(Span,.51,1.36),Ink,EMat::Matte,East,false);
            City.Solid(A-South*25.5+Up(.58),FVector(.5,22.,1.36),Ink,EMat::Matte,East,false);
        }
        City.Board(At(3155.4,Y,0)+Up(6.13),-East,25.,2.05,
            Y==NorthDoor?TEXT("NORTHSTAR"):TEXT("P1 PARKING"),Ink,Gold);
        City.Paint(FVector(3052.,Y,4.03),East,TEXT("FERRY"),4.8,Trim);
    }

    void Access()
    {
        Gangplank(NorthDoor);
        Gangplank(SouthDoor);
        TArray<FVector> Link;
        const auto Join=[&](double X,double Y)
        {
            Connect(Link,Gangway(X,Y),3.);
        };
        const auto Round=[&](double X,double Y,double R,double Start)
        {
            for(int32 K=0;K<=20;++K)
            {
                const FVector Q=Az(PI*(Start+.025*K))*R;
                Join(X+Q.X,Y+Q.Y);
            }
        };
        Join(2600.,600.);
        // The first bend leaves the stacks to port. The straight by the
        // three cranes joins both boarding ramps without crossing a leg.
        for(int32 J=0;J<=20;++J)
        {
            const FVector Q=Az(PI*(.5-.025*J))*50.;
            Join(2920.+Q.X,550.+Q.Y);
        }
        Round(3020.,251.,50.,1.);
        for(int32 I=0;I<=18;++I) Join(BoardX+3.*I,NorthDoor);
        Join(3225.,NorthDoor);
        City.Map.Roads.Add(MoveTemp(Link));
        City.Map.RoadWidths.Add(19.f);
        TArray<FVector> Back;
        Connect(Back,At(West,NorthDoor,0));
        for(int32 J=0;J<=20;++J)
            Connect(Back,At(3144.,526.,0)+Az(PI*.025*J)*24.);
        for(int32 I=18;I>=0;--I) Connect(Back,Gangway(BoardX+3.*I,SouthDoor));
        Connect(Back,Gangway(2970.,SouthDoor));
        City.Map.Roads.Add(MoveTemp(Back));
        City.Map.RoadWidths.Add(16.f);
    }

    void Garage()
    {
        for(int32 L=0;L<4;++L)
        {
            const FColor Hue=Levels[L];
            const double H=L==3?1.43:Rise;
            const FString Name=FString::Printf(TEXT("P%d"),L+1);
            const bool Outer=L==0||L==3;
            City.Solid(At(Mid,357.,L)+Up(H*.5),FVector(18.,246.,H),Ink,EMat::Metal,East,false);
            for(double X:{3180.,3246.})
            {
                const double End=L==3?449.:Aft;
                City.Solid(At(X,(Fore+End)*.5,L)+Up(H*.5),FVector(.88,End-Fore,H),Steel,EMat::Metal,East,false);
                for(double S:{-1.,1.})
                {
                    const FVector Panel=At(X+S*.49,357.,L);
                    const FVector Band=At(X+S*.49,(Fore+End)*.5,L);
                    City.Box(Band+Up(1.12),FVector(.14,End-Fore,.38),Hue,EMat::Lamp);
                    if(L<3)
                        City.Box(Panel+Up(6.42),FVector(.14,246.,.56),Hue);
                    for(int32 I=0;I<10&&L<3;++I)
                    {
                        const FVector Post=Panel+South*(24.*I-108.);
                        City.Box(Post+Up(Rise*.5),FVector(.28,1.1,Rise),Trim);
                        City.Box(Post+Up(1.3),FVector(.31,1.18,.57),Gold);
                        if(I%3==0)
                        {
                            const FVector Board=Post+East*(.21*S)+Up(3.98);
                            City.Board(Board,East*S,6.,3.69,*Name,Ink,Hue);
                        }
                    }
                }
            }
            for(double X:{West,Left,RightLane,EastLane})
            {
                const bool OpenStalls=Outer&&(X==West||X==RightLane);
                if(OpenStalls)
                {
                    const FVector Row=At(X,357.,L)+Up(.027);
                    // Two rows of five-metre stalls beside an eleven-metre
                    // drive aisle. Leave a turning apron at either end.
                    for(double S:{-1.,1.})
                    {
                        const FVector Line=Row+East*(5.5*S);
                        City.Stripe(Line-South*92.,Line+South*92.,.16,Trim);
                        for(int32 J=-23;J<=23;++J)
                        {
                            const FVector P=Line+South*(J*4.);
                            City.Stripe(P,P+East*(5.6*S),.155,Trim);
                        }
                    }
                    for(double S:{-1.,1.}) City.Paint(Row+South*(S*102.),South*S,TEXT("PARK"),2.76,Hue);
                }
                if(L>=3) continue;
                // Indirect lighting follows the existing local lamp pool.
                // Keep bridge lamps above the sloping driver headroom.
                for(int32 I=0;I<16;++I)
                {
                    const double Y=198.+21.*I;
                    const bool Gap=X<Mid?(Y>264.&&Y<420.):(Y>302.&&Y<450.);
                    if(Gap&&(X==Left||X==EastLane||L==1||(L==0&&X==West)||(L==2&&X==RightLane)))
                        continue;
                    const FVector C=At(X,Y,L)+Up(7.42);
                    City.Box(C,FVector(15.3,.87,.31),Steel,EMat::Matte,East,true);
                    City.Box(C-Up(.24),FVector(14.1,.56,.18),Trim,EMat::Lamp,East,true);
                    if(City.Owner) Data.StreetLight(C-Up(.46),Trim,227.f,15.f,INDEX_NONE,true);
                }
            }
            if(L<3)
                for(double S:{-1.,1.})
                {
                    const FVector Rib=At(Mid+S*9.05,357.,L);
                    City.Box(Rib+Up(3.51),FVector(.15,246.,4.29),Steel);
                    for(int32 I=-4;I<=4;++I)
                    {
                        const FVector Door=Rib+South*(26.4*I);
                        City.Box(Door+Up(3.01),FVector(.42,6.2,6.02),Ink);
                        City.Box(Door+Up(2.65),FVector(.49,5.8,5.3),Bay);
                        City.Box(Door+Up(5.63),FVector(.58,5.44,.14),Hue,EMat::Lamp);
                    }
                }
        }
    }

    void Sides()
    {
        const FColor Tide=RGB(0xD93C2B);
        City.Solid(FVector(Mid,365.,-1.66),FVector(113.86,413.8,14.7),Blue,EMat::Metal,East,false);
        City.Box(FVector(Mid,365.,-.16),FVector(114.4,414.4,2.64),Tide,EMat::Metal);
        for(double S:{-1.,1.})
        {
            const FVector Out=East*S;
            for(int32 L=0;L<4;++L)
            {
                const FVector Edge=At(Mid+56.82*S,365.,L);
                const bool Door=S<0.&&L==0;
                const auto Panel=[&](double A,double B)
                {
                    const FVector Q=Edge+South*((A+B)*.5-365.);
                    City.Solid(Q+Up(.71),FVector(.75,B-A,1.69),Trim,EMat::Matte,East,false);
                    City.Box(Q+Up(.94),FVector(.82,B-A,.31),Levels[L],EMat::Lamp);
                    if(L!=3)
                    {
                        City.Box(Q+Up(6.87),FVector(.97,B-A,2.5),Trim,EMat::Matte,East,true);
                        City.Box(Q+Up(5.84),FVector(1.04,B-A,.28),Blue);
                    }
                };
                if(Door) { Panel(158.,184.); Panel(218.,512.); }
                else Panel(158.,572.);
                for(int32 I=0;I<=23&&L<3;++I)
                {
                    const double Y=158.+18.*I;
                    if(Door&&(FMath::Abs(Y-NorthDoor)<19.||Y>510.)) continue;
                    const FVector Post=Edge+South*(Y-365.);
                    City.Solid(Post+Up(4.01),FVector(1.24,2.14,8.02),Trim,EMat::Matte,East,false);
                    City.Box(Post+Up(1.23),FVector(1.39,2.33,.64),Blue);
                    City.Box(Post+Up(5.38),FVector(1.36,2.19,.51),Blue);
                }
            }
            const FVector Side=At(Mid+57.42*S,365.,0);
            City.Box(Side+Up(9.54),FVector(.84,146.,12.83),Blue);
            City.Text(Side+Out*.53+Up(9.71),Out,TEXT("NORTHSTAR"),9.75,Trim);
            for(double Y:{177.,237.,279.,445.,486.,551.})
            {
                const FVector Port=At(Mid+57.35*S,Y,0)-Up(2.79);
                City.Pole(Port,Port+Out*.83,1.13,1.13,Steel,10);
                City.Pole(Port+Out*.83,Port+Out*.89,.82,.82,Ink,10);
                for(int32 J=0;J<10;++J)
                {
                    const FVector A=South*FMath::Cos(PI*.2*J)+Up(FMath::Sin(PI*.2*J));
                    const FVector B=South*FMath::Cos(PI*.2*(J+1))+Up(FMath::Sin(PI*.2*(J+1)));
                    City.Tri(Port+Out*.92,Port+Out*.92+A*.82,Port+Out*.92+B*.82,RGB(0x233A59),EMat::Glass);
                }
            }
        }
        for(int32 L=0;L<4;++L)
            for(double Y:{158.,572.})
            {
                const FVector End=At(Mid,Y,L);
                City.Solid(End+Up(.79),FVector(114.,.89,1.71),Trim,EMat::Matte,East,false);
                City.Box(End+Up(.92),FVector(114.,1.,.43),Blue);
                if(L<3)
                {
                    City.Box(End+Up(6.4),FVector(114.,.81,2.98),Trim,EMat::Matte,East,true);
                    for(int32 J=-4;J<=4;++J)
                        City.Solid(End+East*(13.46*J)+Up(3.37),FVector(1.67,1.18,6.09),Trim,EMat::Matte,East,false);
                }
            }
    }

    void Wheelhouse()
    {
        const FVector P=At(Mid,158.,3);
        // The raked bow is formed by curved, flared port and starboard
        // plating between six waterlines. A matching stack of hull colliders
        // keeps small craft off the waterline as they round the prow.
        const auto Flare=[&](double T,double H,double S)
        {
            const double B=Ramp(-6.,19.,H);
            const double Extent=32.+B*22.;
            return FVector(Mid+S*57.*FMath::Cos(T*PI*.5),158.-Extent*FMath::Sin(T*PI*.5),H);
        };
        const double Bands[]={-8.,.64,2.74,7.05,10.,20.4,24.,28.1,31.9};
        const FColor Paints[]={Orange,Orange,Blue,Blue,Trim,Blue,Ink,Trim};
        for(double S:{-1.,1.})
        {
            for(int32 I=0;I<20;++I)
            {
                const double U=I*.05,V=(I+1)*.05;
                for(int32 J=0;J<8;++J)
                {
                    const FVector A=Flare(U,Bands[J],S),B=Flare(V,Bands[J],S);
                    const FVector C=Flare(V,Bands[J+1],S),D=Flare(U,Bands[J+1],S);
                    if(S>0.) City.Quad(B,A,D,C,Paints[J]);
                    else City.Quad(A,B,C,D,Paints[J]);
                }
                const FVector A=Flare(U,P.Z,S),B=Flare(V,P.Z,S);
                if(S>0.) City.Tri(P,B,A,Trim);
                else City.Tri(P,A,B,Trim);
                Data.Face(P,A,B,ESurface::Asphalt);
                const FVector L=Flare(U,2.,S),R=Flare(V,2.,S);
                Data.Wall((L+R)*.5+Up(8.),FVector(FVector::Dist2D(L,R)+.52,1.42,26.),(R-L).GetSafeNormal2D(),false);
                City.Pole(A+Up(.76),B+Up(.76),.1,.1,Ink,5);
                City.Pole(A,A+Up(.82),.085,.085,Ink,4);
            }
        }
        const FVector Bridge=P-South*4.;
        City.Solid(Bridge+Up(3.38),FVector(79.,25.,6.81),Trim);
        City.Solid(Bridge+Up(9.02),FVector(97.,30.,4.61),Ink,EMat::Glass);
        City.Box(Bridge+Up(11.62),FVector(101.,32.,.71),Trim,EMat::Matte,East,true);
        for(int32 I=-14;I<=14;++I)
        {
            const FVector Q=Bridge-South*15.1+East*(I*3.31);
            City.Box(Q+Up(9.),FVector(.32,.42,4.69),Trim);
            City.Box(Q+Up(6.86),FVector(3.09,.44,.21),Gold,EMat::Lamp);
        }
        for(double S:{-1.,1.})
        {
            const FVector Wing=Bridge+East*(S*49.);
            City.Box(Wing+Up(11.9),FVector(1.38,31.,.84),S<0.?Orange:Levels[0],EMat::Lamp);
            const FVector Radome=Bridge+East*(S*28.)+Up(11.89);
            City.Pole(Radome,Radome+Up(2.66),1.22,1.22,Steel,10);
            City.Pole(Radome+Up(2.66),Radome+Up(4.81),1.41,3.1,Trim,12);
            City.Pole(Radome+Up(4.81),Radome+Up(8.14),3.1,2.51,Trim,12);
            City.Pole(Radome+Up(8.14),Radome+Up(9.58),2.51,0.,Trim,12);
        }
        City.Pole(Bridge+Up(11.91),Bridge+Up(32.6),1.34,.22,Trim,8);
        City.Box(Bridge+Up(24.),FVector(21.,2.,1.09),Ink,EMat::Metal,East,true);
        City.Box(Bridge+Up(32.74),FVector(.88,.88,.88),Orange,EMat::Neon);
        for(double S:{-1.,1.})
        {
            const FVector Stack=At(Mid+S*36.,553.,3);
            City.Solid(Stack+Up(4.21),FVector(22.,26.,8.43),Trim);
            City.Solid(Stack+Up(11.2),FVector(16.,20.,5.8),Blue);
            City.Box(Stack+Up(13.32),FVector(16.34,20.42,1.12),Orange);
            for(int32 I=-1;I<=1;++I)
            {
                const FVector Vent=Stack+East*(I*4.56)+Up(14.09);
                City.Pole(Vent,Vent+Up(6.47)+South*3.12,1.89,1.82,Ink,12,EMat::Metal);
                City.Pole(Vent+Up(5.77)+South*2.79,Vent+Up(6.51)+South*3.15,2.,1.98,Gold,12,EMat::Metal);
            }
        }
    }
};

}

void FCity::Ferry()
{
    FFerry Vessel(*this);
    Vessel.Plates();
    Vessel.Route();
    Vessel.Access();
    Vessel.Garage();
    Vessel.Sides();
    Vessel.Wheelhouse();
}
}
