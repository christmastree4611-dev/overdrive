#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
constexpr double AxisY=-2401.;
constexpr double WestPortal=2500.,EastPortal=2980.;
constexpr double LaneHalf[]={18.,12.,13.,12.,15.};

// A shallow, continuous vertical profile. The long straight has no
// horizontal bends; the four grade changes lead into the channel spans.
double SoundGrade(double X)
{
    return 12.+14.*Ramp(-3470.,-2890.,X)+7.*Ramp(-1360.,-850.,X)+
            9.*Ramp(-240.,560.,X)-16.*Ramp(890.,1950.,X);
}

TArray<FVector> SoundRoute(int32 ID)
{
    TArray<FVector> Path;
    if(ID==0)
    {
        for(int32 X=-3814;X<4040;X+=14) Path.Add(FVector(X,AxisY,SoundGrade(X)));
        Path.Add(FVector(4040.,AxisY,26.));
    }
    else if(ID==1)
    {
        // Gently fork away from the terminal towards the red-rock islet.
        Path=Ribbon({
            {3575.,-2401.,26.},
            {3700.,-2397.,26.},
            {3840.,-2375.,26.},
            {4020.,-2311.,26.},
            {4180.,-2260.,25.},
            {4290.,-2246.,25.},
            {4400.,-2246.,25.}
        },false,10.);
        for(FVector& P:Path) P.Z=26.-Ramp(3990.,4160.,P.X);
    }
    else if(ID==2)
    {
        // Approach from the airport junction of the beltway. The offshore
        // dogleg leaves room for a skiff to settle after changing vehicles.
        Path=Ribbon({
            {-2320.,-800.,4.056},
            {-2320.,-927.,5.5},
            {-2368.,-1072.,9.5},
            {-2575.,-1244.,14.},
            {-2780.,-1442.,18.},
            {-2825.,-1630.,20.},
            {-2780.,-1810.,22.},
            {-2665.,-2000.,24.},
            {-2490.,-2185.,26.},
            {-2240.,-2334.,26.},
            {-1970.,-2396.,26.},
            {-1780.,-2401.,26.}
        },false,10.);
        for(FVector& P:Path) P.Z=4.056+17.944*Ramp(-874.,-1805.,P.Y)+4.*Ramp(-1810.,-2240.,P.Y);
    }
    else if(ID==3)
    {
        // The outside lane climbs to 56 m and flies over the expressway
        // before descending alongside the inbound westbound lanes.
        Path=Ribbon({
            {-2780.,-1810.,22.},
            {-2720.,-1940.,24.},
            {-2668.,-2075.,32.},
            {-2619.,-2240.,48.},
            {-2633.,-2430.,56.},
            {-2735.,-2580.,57.},
            {-2890.,-2670.,54.},
            {-3070.,-2676.,49.},
            {-3240.,-2598.,45.},
            {-3360.,-2495.,40.},
            {-3455.,-2428.,36.},
            {-3540.,-2401.,30.},
            {-3650.,-2401.,22.}
        },false,10.);
        for(FVector& P:Path)
        {
            const double Rise=22.+4.*Ramp(-1810.,-2240.,P.Y);
            P.Z=(P.X> -2630. || (P.Y> -2250. && P.X> -2870.)) ?
                FMath::Lerp(Rise,56.,Ramp(-2040.,-2450.,P.Y)):
                FMath::Lerp(56.,SoundGrade(P.X),Ramp(-2720.,-3400.,P.X));
        }
    }
    else
    {
        // Six hundred metres of straight braking distance after the timing
        // stripe. The return sweeper merges on the opposite side.
        Path=Ribbon({
            {4040.,-2401.,26.},
            {4440.,-2401.,26.},
            {4580.,-2401.,26.},
            {4690.,-2414.,29.},
            {4795.,-2475.,34.},
            {4840.,-2580.,38.},
            {4800.,-2690.,43.},
            {4700.,-2760.,44.},
            {4550.,-2776.,41.},
            {4390.,-2740.,38.},
            {4210.,-2618.,35.},
            {4040.,-2475.,30.},
            {3890.,-2414.,26.},
            {3690.,-2401.,26.}
        },false,10.);
        for(FVector& P:Path) P.Z=FMath::Lerp(26.,P.Z,Ramp(-2450.,-2700.,P.Y));
    }
    return Path;
}
}

void FCity::SoundCut()
{
    // Preserve the natural seabed and cut only the prism through the cay.
    // A second collision surface covers the bore after its walls are in place.
    for(int32 I=0;I<=NX;++I)
        for(int32 J=0;J<=NY;++J)
        {
            const double X=X0+I*Grid,Y=Y0+J*Grid;
            if(Y< -2470.||Y> -2170.) continue;
            float& H=D.Height[I+J*(NX+1)];
            if(FMath::Abs(Y-AxisY)<43.)
            {
                if(X>=2300.&&X<=3210.) H=FMath::Min(H,24.58f);
                if(X> -3830.&&X< -3560.) H=FMath::Min(H,11.26f);
            }
            if(X>3920. && X<4450. && Y< -2200.) H=FMath::Min(H,24.12f);
        }
}

namespace
{
struct FExpress
{
    FCity& City;
    FIslandData& Data;
    TArray<FVector> Line[5];
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Ink=RGB(0x24394D),Steel=RGB(0x647885),Slate=RGB(0x334C63),Pearl=RGB(0xE4E5DF);
    const FColor Cream=RGB(0xFFF0BF),Stone=RGB(0xA5AEA9),Gold=RGB(0xFFBF31),Orange=RGB(0xF56A31);
    const FColor Aqua=RGB(0x2BE1FA),Blue=RGB(0x127499),Sea=RGB(0x147A71),Rose=RGB(0xFA426F);
    const FColor Red=RGB(0xD64626),Bolt=RGB(0xABB5B8),White=RGB(0xEEF2E4),Black=RGB(0x182637);

    explicit FExpress(FCity& InCity):City(InCity),Data(City.D)
    {
        for(int32 I=0;I<5;++I)
        {
            Line[I]=SoundRoute(I);
            City.Map.Roads.Add(Line[I]);
            City.Map.RoadWidths.Add(float(LaneHalf[I]*2.));
        }
        City.PlanTidal(Line[2]);
    }

    FVector Main(double X) const { return FVector(X,AxisY,SoundGrade(X)); }

    bool Meets(FVector P,int32 Road,double Margin=0.) const
    {
        const bool Rally=Road>=5;
        const TArray<FVector>& Path=Road==7?City.Alpine[0].Path:Rally?City.Passes[Road==5?3:4].Path:Line[Road];
        const double W=(Rally?10.:LaneHalf[Road])+Margin;
        for(int32 J=1;J<Path.Num();++J)
        {
            const FVector A=Path[J-1],B=Path[J];
            if(FMath::Abs(P.X-A.X)>W+17.||FMath::Abs(P.Y-A.Y)>W+17.) continue;
            const FVector F=B-A;
            const double T=((P.X-A.X)*F.X+(P.Y-A.Y)*F.Y)/F.SizeSquared2D();
            if(T<0.||T>1.) continue;
            const FVector Q=A+F*T;
            if(FVector::DistSquared2D(P,Q)<W*W&&FMath::Abs(Q.Z-P.Z)<2.) return true;
        }
        return false;
    }

    bool Junction(FVector P,int32 Road,double Margin=0.) const
    {
        // Leave the north shoulder open at Whitepine's terminal spur.
        if(Road==0&&P.X< -3791.&&P.Y< -2406.) return true;
        if(Road==0&&P.X> -1784.&&P.X< -1700.&&P.Y< -2408.) return true; // Basalt Quarry
        if(Road==0&&P.X> -632.&&P.X< -544.&&P.Y< -2408.) return true; // Tandem Cay
        if(Road==4&&P.X>4528.&&P.X<4572.&&P.Y< -2784.) return true; // Circuit Starling
        if(((Road==0&&P.X>2090.&&P.X<3620.)||(Road==2&&P.Y> -1070.))&&
           City.TideJoin(P,-1,Margin+.71)) return true;
        if(Road==2&&P.Y> -832.) return true;
        if(Road==0&&P.X>790.&&P.X<1120.&&Meets(P,7,1.45+Margin)) return true;
        if(Road==0&&P.X< -3760.&&Meets(P,6,6.+Margin)) return true;
        if(Road==1&&P.X>4180.&&Meets(P,5,4.+Margin)) return true;
        for(int32 I=0;I<5;++I)
            if(I!=Road&&Meets(P,I,Margin)) return true;
        return false;
    }

    void Support(FVector P,FVector F,int32 ID)
    {
        // Leave entire crossing channels open for the boat and dive courses.
        if(ID==0&&((P.X> -3455.&&P.X< -2890.)||(P.X> -1355.&&P.X< -814.)||
            FMath::Abs(P.X)<166.||(P.X>1560.&&P.X<2100.)||
            (P.X>3260.&&P.X<3660.)||(P.X>2290.&&P.X<3200.))) return;
        if(ID==1&&P.X<3700.) return;
        if(ID==2&&P.Y< -1560.&&P.Y> -1880.) return;
        if(ID==3&&P.X< -3020.&&P.X> -3310.) return;
        const FVector R=Right(F);
        for(int32 I=0;I<5;++I)
        {
            if(I==ID) continue;
            for(const FVector& Q:Line[I])
                if(FVector::DistSquared2D(P,Q)<42.*42.&&Q.Z<P.Z-2.) return;
        }
        const double W=LaneHalf[ID];
        const double Root=Data.Bed(P.X,P.Y)-1.,Height=P.Z-Root-1.9;
        if(Height<3.5) return;
        const FVector Base(P.X,P.Y,Root);
        City.Solid(Base+Up(Height*.5),FVector(5.38,7.9,Height),Stone,EMat::Matte,F,false);
        City.Box(P-Up(2.69),FVector(6.14,W*1.97,1.74),Stone,EMat::Matte,F,true);
        if(Root<0.)
        {
            City.Box(Base-Up(Root),FVector(9.1,12.9,4.6),Slate,EMat::Matte,F);
            City.Box(Base+Up(1.6-Root),FVector(9.31,13.14,.38),Orange,EMat::Matte,F);
        }
        for(double S:{-1.,1.})
        {
            const FVector Knee=P-Up(FMath::Min(17.,Height*.83+2.));
            const FVector Tip=P+R*(S*(W-3.))-Up(2.59);
            City.Pole(Knee,Tip,2.21,1.8,Stone,6);
            if(Root<0.)
            {
                const FVector Lamp=Base+R*(S*4.24)+Up(5.-Root);
                City.Box(Lamp,FVector(1.5,.61,.72),S<0.?Rose:Aqua,EMat::Lamp,F,true);
            }
        }
    }

    void Rail(FVector A,FVector B,FColor Hue,bool Divider)
    {
        const FVector F=(B-A).GetSafeNormal2D();
        const double L=FVector::Dist2D(A,B);
        const FVector C=(A+B)*.5;
        City.Quad(A,B,B-Up(1.91),A-Up(1.91),Slate,EMat::Metal);
        City.Quad(A,B,B+Up(.54),A+Up(.54),Stone);
        City.Quad(A+Up(.44),B+Up(.44),B+Up(.56),A+Up(.56),Hue,EMat::Lamp);
        City.Pole(A+Up(1.2),B+Up(1.2),.126,.126,Bolt,4,EMat::Metal);
        Data.Wall(C+Up(.49),FVector(L+.22,.43,1.48),F,false);
        for(double T:{.0,.5})
        {
            const FVector Post=FMath::Lerp(A,B,T);
            City.Box(Post+Up(.86),FVector(.22,.36,.82),Steel,EMat::Metal,F);
        }
        if(Divider)
            City.Box(C+Up(.91),FVector(1.12,.39,.22),Cream,EMat::Lamp,F,true);
    }

    void Lamp(FVector Base,FVector Arm,FColor Hue)
    {
        const FVector Top=Base+Up(12.);
        City.Pole(Base,Top,.18,.11,Steel,6);
        City.Pole(Top-Up(.72),Top+Arm*4.73,.11,.08,Pearl,5);
        City.Box(Top+Arm*5.14,FVector(3.27,1.24,.32),Ink,EMat::Metal,Arm,true);
        City.Box(Top+Arm*5.14-Up(.17),FVector(2.96,1.,.13),Cream,EMat::Lamp,Arm,true);
        City.Pole(Top,Top+Up(.74),.22,.21,Hue,5,EMat::Lamp);
        if(City.Owner) Data.StreetLight(Top+Arm*5.14-Up(.35),Cream,979.f,36.f);
    }

    void Surface(int32 ID)
    {
        const bool MainLine=ID==0;
        const double W=LaneHalf[ID];
        const auto& P=Line[ID];
        const int32 N=P.Num()-1;
        const auto Side=[&](int32 I)
        {
            const FVector A=P[FMath::Max(0,I-1)],B=P[FMath::Min(N,I+1)];
            return Right((B-A).GetSafeNormal2D());
        };
        FVector U=Side(0);
        double Gap=76.;
        for(int32 I=1;I<=N;++I)
        {
            const FVector V=Side(I);
            const FVector A=P[I-1],B=P[I],F=(B-A).GetSafeNormal2D();
            const FVector R=Right(F),C=(A+B)*.5;
            const double Length=FVector::Dist2D(A,B);
            const bool Bore=MainLine&&C.X>WestPortal-5.&&C.X<EastPortal+5.;
            const bool Ground=ID==2 && C.Y> -981.;
            const FColor Hue=ID==1||ID==4?Orange:ID==2?Aqua:ID==3?Gold:
                C.X< -2710.?Orange:C.X< -560.?Aqua:C.X<1230.?Gold:C.X<2290.?Rose:Aqua;
            const double Offset=ID==0?0.:ID==3?.079:ID==2?.044:ID==4?.031:.064;
            const FVector Lift=Up(Offset);
            const FVector L=A-U*W,M=B-V*W,T=B+V*W,Z=A+U*W;
            City.Quad(L+Lift,M+Lift,T+Lift,Z+Lift,ID==1?RGB(0x4F5257):RGB(0x454B54),EMat::Road);
            City.RoadMask(L+Lift,MainLine?3.15:2.2,1.,1.);
            Data.Floor(L,M,T,Z);
            if(!Ground)
            {
                City.Quad(L-Up(1.86),Z-Up(1.86),T-Up(1.86),M-Up(1.86),Steel,EMat::Metal);
                const double Low=FMath::Min(A.Z,B.Z);
                Data.Wall(FVector(C.X,C.Y,Low-1.31),FVector(Length+.2,2.*W,.96),F,false);
            }
            Gap+=Length;
            if(!Ground&&Gap>114.)
            {
                Support(C,F,ID);
                Gap=0.;
            }

            const bool Shared=ID!=0&&Junction(C,ID);
            for(double S:{-1.,1.})
            {
                const FVector Start=A+U*(S*W),End=B+V*(S*W),Verge=(Start+End)*.5;
                const bool OpenEdge=Junction(Verge,ID,.03);
                const bool DeckStop=MainLine&&S<0.&&C.X>=162.&&C.X<=750.;
                if(!OpenEdge&&!DeckStop)
                {
                    Rail(Start,End,Hue,I%2==0);
                    if(!Bore&&I%(MainLine?4:5)==0)
                        Lamp(Verge+R*(.16*S),-R*S,Hue);
                    City.RoadLine(Start-U*(.86*S)+Lift+Up(.041),End-V*(.86*S)+Lift+Up(.041),.33,White);
                }
                if(Shared) continue;
                const FVector H=Lift+Up(.045);
                City.RoadLine(A+U*(.24*S)+H,B+V*(.24*S)+H,.22,Gold);
                if(I%2==0)
                    for(int32 J=1;J<(MainLine?3:2);++J)
                    {
                        const double Lane=W*(J*S)/(MainLine?3.:2.);
                        City.RoadLine(A+U*Lane+H,FMath::Lerp(A+U*Lane,B+V*Lane,.67)+H,.205,Pearl);
                    }
            }
            U=V;
        }
    }

    void CatchLine(const TArray<FVector>& Rim)
    {
        for(int32 I=1;I<Rim.Num();++I)
        {
            const FVector A=Rim[I-1],B=Rim[I],F=(B-A).GetSafeNormal2D();
            const double L=FVector::Dist2D(A,B);
            Data.Wall((A+B)*.5+Up(1.44),FVector(L+.72,1.12,3.51),F,false);
            City.Box(A+Up(1.37),FVector(.31,.32,3.48),Steel,EMat::Metal,F);
            City.Pole(A+Up(1.92),B+Up(1.92),.066,.066,Bolt,4,EMat::Metal);
            City.Pole(A+Up(2.48),B+Up(2.48),.066,.066,Bolt,4,EMat::Metal);
            City.Pole(A+Up(3.09),B+Up(3.09),.12,.12,Steel,5,EMat::Metal);
            City.Box(A+Up(2.89),FVector(.31,.41,.27),I%3?Aqua:Orange,EMat::Lamp,F);
        }
    }

    void ReturnCatch()
    {
        // At the Change Machine turnaround the north edge changes ownership
        // from the expressway to the return spiral. Join the *outer* edge
        // once, independently of the two sample spacings. A second, higher
        // rail arrests vehicles pitched above the low curb in a rebound.
        TArray<FVector> Rim;
        for(double X=3010.;X<=3730.;X+=12.) Rim.Add(Main(X)-South*18.64);
        const auto& Return=Line[4];
        for(int32 I=Return.Num()-2;I>0;--I)
        {
            if(Return[I].X<3744.) continue;
            if(Return[I].X>3950.) break;
            const FVector Toward=(Return[I-1]-Return[I+1]).GetSafeNormal2D();
            FVector Out=Return[I]-Right(Toward)*15.64;
            Out.Y=FMath::Min(Out.Y,AxisY-18.64);
            Rim.Add(Out);
        }
        CatchLine(Rim);
        // Protect the opposite shoulder too. Begin after Sable Cay's outer
        // edge has moved entirely inside the expressway, keeping its exit open.
        Rim.Reset();
        for(double X=3382.;X<=3730.;X+=12.) Rim.Add(Main(X)+South*18.64);
        CatchLine(Rim);
    }

    void Tunnel()
    {
        // One vaulted barrel with an asymmetric rock cap. The floor and the
        // terrain above it are both traversable, backed by separate surfaces.
        constexpr double RoadZ=26.;
        constexpr int32 Bays=24,Sides=14;
        constexpr double Pitch=(EastPortal-WestPortal)/Bays;
        const FColor Basalt=RGB(0x514F51),Sand=RGB(0xD38F53),Iron=RGB(0x80482F),Rock=RGB(0xB16E44);
        const auto Arc=[&](double X,int32 I,double Shrink=0.)
        {
            const double T=PI*I/Sides;
            return FVector(X,AxisY+(19.87-Shrink)*FMath::Cos(T),RoadZ+5.68+(12.13-Shrink)*FMath::Sin(T));
        };
        const auto Ridge=[&](double X,double Side)
        {
            const double T=(X-WestPortal)/(EastPortal-WestPortal);
            const double Wave=FMath::Sin(T*PI);
            const double Spine=51.+(41.+11.*FMath::Cos(T*17.))*Wave;
            const double Y=AxisY+Side;
            const double H=Data.Bed(X,Y);
            if(Side<=-78.||Side>=78.) return FVector(X,Y,H-.12);
            double Elev=Spine-.12*Side;
            if(FMath::Abs(Side)>23.)
            {
                const double Blend=Ramp(24.,80.,FMath::Abs(Side));
                const double Shoulder=Data.Bed(X,AxisY+(Side<0.?-80.:80.));
                Elev=FMath::Lerp(Elev,Shoulder,Blend);
                Elev=FMath::Max(Elev,H+.24);
            }
            return FVector(X,Y,Elev);
        };
        for(int32 I=0;I<Bays;++I)
        {
            const double X=WestPortal+Pitch*I;
            const FVector C(X+Pitch*.5,AxisY,RoadZ);
            for(int32 J=0;J<Sides;++J)
            {
                const FVector A=Arc(X,J),B=Arc(X+Pitch,J),Q=Arc(X+Pitch,J+1),Z=Arc(X,J+1);
                City.Quad(A,B,Q,Z,J%4==0?Steel:Slate,EMat::Metal);
                const double MinZ=FMath::Min(A.Z,Z.Z);
                const FVector Span(Pitch+.08,FMath::Abs(A.Y-Z.Y)+.22,1.35);
                Data.Wall(FVector(C.X,(A.Y+Z.Y)*.5,MinZ+.85),Span,East,false);
                City.Pole(Arc(X,J,.19),Arc(X,J+1,.19),.34,.34,I%3==0?Blue:Ink,5,EMat::Metal);
                if(J==1||J==4||J==10||J==13)
                {
                    const FColor Glow=J==1||J==13?Aqua:Cream;
                    City.Pole(Arc(X,J,.41),Arc(X+Pitch,J,.41),.18,.18,Glow,5,EMat::Lamp);
                }
                if(I%4==0)
                    City.Pole(Arc(X+.49,J,.26),Arc(X+.49,J+1,.26),.12,.12,Orange,4,EMat::Lamp);
            }
            for(double S:{-1.,1.})
            {
                const FVector Out=South*S;
                const FVector Center=C+Out*20.73;
                const double H=FMath::Min(20.,RoadZ-Data.Bed(Center.X,Center.Y)+.4);
                City.Solid(Center+Up((5.85-H)*.5),FVector(Pitch+.13,1.78,5.85+H),Stone,EMat::Matte,East,false);
                City.Box(C+Out*19.69+Up(3.),FVector(Pitch+.04,.42,1.7),I%3?Slate:Blue);
                City.Box(C+Out*19.44+Up(2.22),FVector(Pitch+.08,.095,.21),Orange,EMat::Lamp);
                City.Box(C+Out*19.46+Up(3.79),FVector(Pitch+.07,.079,.12),Pearl);
                City.Box(C+Out*19.72-East*9.86+Up(3.12),FVector(.7,1.14,6.6),Ink,EMat::Metal,East,true);
                if(I%3==1)
                {
                    City.Box(C+Out*19.31+Up(3.04),FVector(1.5,.31,2.37),Red);
                    City.Box(C+Out*19.13+Up(3.72),FVector(1.24,.12,.57),Cream,EMat::Lamp);
                    City.Board(C+Out*19.23+East*3.8+Up(2.96),-Out,4.9,1.22,TEXT("S O S"),Sea,Pearl);
                }
                if(I%2==0 && City.Owner)
                    Data.StreetLight(C+Out*8.84+Up(14.5),Mix(Cream,Aqua,.27),1552.f,37.f,INDEX_NONE,true);
                if(I%4==1)
                    for(int32 K=-2;K<=2;++K)
                    {
                        const FVector Hub=C+East*(2.16*K)+Out*19.28+Up(3.);
                        for(double D:{-1.,1.})
                            City.Pole(Hub+East*S*.74,Hub-East*S*.51+Up(D*.71),.08,.08,Cream,4,EMat::Lamp);
                    }
            }

            constexpr double Profile[]={-80.,-59.,-41.,-22.,0.,22.,41.,59.,80.};
            for(int32 K=1;K<9;++K)
            {
                const FVector A=Ridge(X,Profile[K-1]),B=Ridge(X+Pitch,Profile[K-1]);
                const FVector Q=Ridge(X+Pitch,Profile[K]),Z=Ridge(X,Profile[K]);
                const FColor Hue=K<=3?RGB(0x738448):K<6?Rock:Sand;
                City.Quad(A,B,Q,Z,Shade(Hue,.88+.045*((I+K)%4)));
                Data.Floor(A,B,Q,Z,ESurface::Gravel);
            }
        }
        for(double S:{-1.,1.})
        {
            const double X=S>0.?EastPortal:WestPortal;
            const FVector C(X,AxisY,RoadZ),F=East*S;
            for(int32 J=0;J<Sides;++J)
            {
                const FVector A=Arc(X,J),B=Arc(X,J+1);
                const FVector TopA=Ridge(X,A.Y-AxisY),TopB=Ridge(X,B.Y-AxisY);
                City.Quad(A,B,TopB,TopA,Basalt);
                City.Pole(A+F*.65,B+F*.65,.89,.89,J%2?Steel:Ink,6);
                City.Pole(A+F*1.41,B+F*1.41,.21,.21,Aqua,6,EMat::Lamp);
                const double MinZ=FMath::Min(A.Z,B.Z);
                const double H=FMath::Max(1.,FMath::Max(TopA.Z,TopB.Z)-MinZ);
                Data.Wall(FVector(X,(A.Y+B.Y)*.5,MinZ+H*.5),FVector(1.6,FMath::Abs(A.Y-B.Y)+.06,H),East,false);
            }
            for(double Direction:{-1.,1.})
            {
                const FVector R=South*Direction;
                double Last=19.87;
                for(double W:{22.,41.,59.,80.})
                {
                    const FVector A=Ridge(X,Last*Direction),B=Ridge(X,W*Direction);
                    const FVector E=FVector(X,A.Y,Data.Bed(X,A.Y)-.27);
                    const FVector Q=FVector(X,B.Y,Data.Bed(X,B.Y)-.27);
                    City.Quad(E,Q,B,A,W>25.?Iron:Basalt);
                    const double H=FMath::Max(A.Z,B.Z)-FMath::Min(E.Z,Q.Z);
                    Data.Wall(FVector(X,(A.Y+B.Y)*.5,FMath::Max(A.Z,B.Z)-H*.5),
                        FVector(1.58,W-Last+.04,H),East,false);
                    Last=W;
                }
                const FVector Root=C+R*22.17;
                City.Solid(Root+Up(7.04),FVector(4.24,3.93,16.4),Slate);
                City.Box(Root+F*2.2+Up(6.58),FVector(.34,2.21,13.91),Stone);
                for(int32 K=0;K<8;++K)
                    City.Box(Root+F*2.44+Up(1.41+K*1.73),FVector(.19,2.09,.87),K%2?Gold:Black);
            }
            City.Board(C+F*2.17+Up(20.13),F,31.,3.64,TEXT("SABLE TUNNEL"),Ink,Cream);
            City.Box(C+F*1.01+Up(20.),FVector(1.89,34.,4.4),Slate,EMat::Metal,East,true);
            for(int32 J=-2;J<=2;++J)
            {
                const double Side=J*6.31;
                const FVector P=C+South*Side+Up(13.28-FMath::Abs(Side)*.143)+F*.46;
                City.Box(P,FVector(.98,3.7,2.24),Black,EMat::Metal,East,true);
                for(double K:{-1.,1.})
                    City.Pole(P+F*.56-Up(.51),P+F*.56+South*K*.95+Up(.57),.12,.12,Aqua,4,EMat::Lamp);
            }
        }
    }

    void Suspension()
    {
        // Baywater span. Both saddles carry a pair of illuminated parabolic
        // main cables. Suspender feet sit outside the racing barrier.
        constexpr double A=-3404.,B=-2936.;
        const auto Saddle=[&](double X,double Side)
        {
            return FVector(X,AxisY+Side*20.9,111.);
        };
        for(double X:{A,B})
        {
            const FVector C=Main(X);
            const double Bed=Data.Bed(C.X,C.Y)-2.;
            City.Solid(FVector(X,AxisY,(Bed+C.Z)*.5-1.),FVector(17.,51.,C.Z-Bed-2.),Slate,EMat::Matte,East,false);
            City.Box(FVector(X,AxisY,.24),FVector(20.,57.,6.3),Stone);
            City.Box(C-Up(2.1),FVector(20.,54.,2.44),Steel,EMat::Metal,East,true);
            for(double S:{-1.,1.})
            {
                const FVector Cap=Saddle(X,S),Out=South*S,Foot=C+Out*20.9-Up(2.);
                const double Height=Cap.Z-Foot.Z;
                City.Solid((Foot+Cap)*.5,FVector(8.41,4.72,Height),Red,EMat::Matte,East,false);
                City.Box(Cap+Up(.84),FVector(10.,6.4,3.76),Ink,EMat::Metal,East,true);
                City.Box(Cap+Up(3.36),FVector(1.6,1.68,1.43),Rose,EMat::Lamp);
                for(double Face:{-1.,1.})
                {
                    const FVector F=East*Face;
                    City.Box((Foot+Cap)*.5+F*4.27,FVector(.25,.68,Height),Gold,EMat::Lamp);
                    City.Pole(Foot+F*4.+Out*1.81,Cap+F*4.+Out*1.81,.73,.63,Cream,6,EMat::Metal);
                }
                for(int32 K=0;K<6;++K)
                    City.Box(Foot+Up(Height*(K+.45)/6.),FVector(9.1,5.4,.89),Orange,EMat::Matte,East,true);
            }
            for(double Z:{51.,78.,103.})
            {
                const FVector Center(X,AxisY,Z);
                City.Solid(Center,FVector(7.1,43.12,4.4),Red,EMat::Metal,East,false);
                City.Box(Center-Up(2.21),FVector(6.35,40.4,.26),Gold,EMat::Lamp,East,true);
            }
            for(int32 I=0;I<2;++I)
            {
                const FVector V(X,AxisY,I?78.:51.);
                for(double S:{-1.,1.})
                {
                    City.Pole(V+South*(S*20.),V+Up(25.)-South*(S*20.),1.58,1.59,Red,6,EMat::Metal);
                    City.Pole(V+South*(S*20.),V+Up(25.)+South*(S*20.),2.41,2.36,Red,6,EMat::Metal);
                }
            }
        }
        for(double S:{-1.,1.})
        {
            const auto Cable=[&](double T)
            {
                const double X=FMath::Lerp(A,B,T);
                return Saddle(X,S)-Up(4.*T*(1.-T)*70.);
            };
            for(int32 I=1;I<=36;++I)
            {
                const double T=I/36.;
                const FVector End=Cable(T),Start=Cable(T-1./36.);
                const FVector Base=Main(End.X)+South*(S*18.65);
                City.Pole(Start,End,.68,.68,Red,6,EMat::Metal);
                City.Pole(Start-Up(.65),End-Up(.65),.095,.095,Gold,4,EMat::Lamp);
                if(I==36) continue;
                City.Pole(Base,End,.111,.111,Steel,5,EMat::Metal);
                City.Pole(Base,Base+Up(3.41),.35,.24,Orange,5);
                City.Box(End,FVector(.57,.79,1.65),Cream,EMat::Lamp);
            }
            for(double Direction:{-1.,1.})
            {
                const double X=Direction<0.?A:B;
                const FVector P=Saddle(X,S);
                // The inbound deck joins just beyond the west anchorage.
                const double Distance=Direction<0.&&S<0.?26.:179.;
                const FVector Root=Main(X+Direction*Distance)+South*(S*18.67);
                City.Pole(P,Root,.65,.66,Red,6,EMat::Metal);
                City.Pole(P+East*(Direction*3.21),Root+East*(Direction*4.61),.45,.47,Red,6,EMat::Metal);
                City.Box(Root+Up(.91),FVector(5.74,1.18,2.3),Steel,EMat::Metal,East,true);
            }
        }
    }

    void Arch(double X,double Length,double Rise,FColor Paint,FColor Glow,bool Through)
    {
        const int32 Pieces=32;
        for(double S:{-1.,1.})
        {
            const auto Point=[&](int32 I,double Offset)
            {
                const double T=double(I)/Pieces;
                const double Along=X+Length*(T-.5);
                const double Lift=T*(1.-T)*4.;
                const double ArchZ=FMath::Lerp(SoundGrade(X-Length*.5),SoundGrade(X+Length*.5),T)+Lift*Rise;
                return FVector(Along,AxisY+S*(20.54+(Through?-2.5:6.14)*Lift),ArchZ+Offset);
            };
            for(int32 J=1;J<=Pieces;++J)
            {
                const FVector Hanger=Point(J,0.),Prior=Point(J-1,0.);
                const FVector Base=Main(Hanger.X)+South*(S*18.64);
                City.Pole(Prior,Hanger,1.35,1.35,Paint,6,EMat::Metal);
                City.Pole(Prior+Up(1.36),Hanger+Up(1.36),.17,.17,Glow,5,EMat::Lamp);
                City.Pole(Prior-Up(2.73),Hanger-Up(2.73),.57,.57,Steel,6,EMat::Metal);
                City.Pole(J%2?Prior:Hanger,(J%2?Hanger:Prior)-Up(2.73),.32,.32,Paint,4,EMat::Metal);
                if(J==Pieces) continue;
                City.Pole(Hanger-Up(.39),Base-Up(.71),.116,.116,Steel,5,EMat::Metal);
                City.Box(Base+Up(.85),FVector(1.48,.87,2.56),Paint);
                if(J%2==0) City.Box(Hanger+Up(1.49),FVector(.84,1.11,.79),Cream,EMat::Lamp);
                if(Through&&S<0.&&J%3==1&&J>=4&&J<=28)
                {
                    const FVector Mirror(Hanger.X,2.*AxisY-Hanger.Y,Hanger.Z);
                    City.Pole(Hanger,Mirror,.94,.94,Paint,6,EMat::Metal);
                    City.Pole(Hanger-Up(.94),Mirror-Up(.94),.16,.16,Glow,4,EMat::Lamp);
                }
            }
        }
        for(double S:{-1.,1.})
        {
            const FVector C=Main(X+S*Length*.5);
            const double H=C.Z-Data.Bed(C.X,C.Y);
            City.Solid(C-Up(1.95+H*.5),FVector(11.45,48.,H),Slate,EMat::Matte,East,false);
            City.Box(C-Up(2.82),FVector(14.23,52.,3.22),Paint,EMat::Metal,East,true);
            City.Box(C-Up(C.Z-.06),FVector(16.73,53.59,4.53),Stone);
        }
    }

    void Rest()
    {
        // A separate panoramic pit apron is open along the north shoulder.
        // At the two tapered ends the cross seams share the road vertices.
        const FVector North=-South;
        constexpr double D0=162.,D1=750.;
        const auto Point=[&](double X)
        {
            const double W=1.73+54.*Ramp(D0,328.,X)*Ramp(D1,585.,X);
            return Main(X)+North*(18.+W);
        };
        for(double X=D0;X<D1;X+=14.)
        {
            const FVector A=Main(X)+North*18.,B=Main(X+14.)+North*18.;
            const FVector L=Point(X),M=Point(X+14.);
            City.Quad(L,M,B,A,RGB(0x717A7D),EMat::Road);
            City.RoadMask(L,1.,-2.,-2.);
            Data.Floor(L,M,B,A);
            City.Quad(L-Up(1.83),A-Up(1.83),B-Up(1.83),M-Up(1.83),Slate);
            Rail(L,M,Aqua,true);
            if(X>300.&&X<595.)
            {
                City.RoadLine(A+Up(.042),B+Up(.042),.4,White);
                City.RoadLine(A+North*15.+Up(.042),B+North*15.+Up(.042),.22,White);
                City.RoadLine(A+North*15.+Up(.042),L+Up(.042),.22,White);
                if(FMath::RoundToInt(X)%28==8)
                    City.Loose(A+North*2.,EProp::Post);
            }
        }
        for(double X:{310.,439.,568.})
        {
            const FVector Center=Main(X)+North*43.;
            Support(Center,East,0);
            City.Box(Center-Up(2.61),FVector(7.,65.,2.23),Steel,EMat::Metal,East,true);
            Lamp(Center+North*29.,South,Aqua);
        }

        const FVector C=Main(533.)+North*55.;
        City.Solid(C+Up(3.6),FVector(73.,24.,7.6),Ink);
        for(int32 J=0;J<8;++J)
        {
            const FVector Front=C+South*12.16+East*((J-3.5)*8.91);
            City.ShopGlass(Front-East*4.16+Up(.27),Front+East*4.16+Up(.27),5.25,Blue,J);
            City.Box(Front+Up(3.43)+East*4.34,FVector(.41,.68,6.88),Pearl);
        }
        City.Box(C+Up(7.56),FVector(79.,37.,1.25),Pearl,EMat::Metal,East,true);
        City.Box(C+Up(7.04),FVector(79.2,37.4,.38),Orange,EMat::Lamp,East,true);
        for(double S:{-1.,1.})
        {
            City.Board(C+East*(S*39.67)+Up(7.21),East*S,35.,2.88,TEXT("LOOKOUT"),Ink,Aqua);
            City.Box(C+East*(S*34.45)+South*16.+Up(3.52),FVector(.94,.94,7.37),Steel);
        }
        City.Board(C+South*18.91+Up(7.21),South,47.,3.27,TEXT("NORTH SOUND    /    LOOKOUT"),Ink,Cream);
        for(int32 K=0;K<5;++K) City.Bench(Main(360.+K*23.)+North*64.,North);
        for(int32 K=0;K<3;++K)
        {
            const FVector Base=Main(368.+K*36.)+North*58.;
            const double H=22.+9.*K;
            const FVector Top=Base+Up(H)+East*(4.+K*2.);
            City.Pole(Base,Top,.51,.31,Steel,6);
            City.Tri(Base+Up(2.),Base+East*24.+Up(4.),Top, K%2?Orange:Aqua);
            City.Box(Top,FVector(.64,.61,.65),White,EMat::Lamp);
        }
    }

    void Gantry(FVector Base,FVector Forward,double W,const TCHAR* Front,const TCHAR* Back,FColor Hue)
    {
        const FVector R=Right(Forward);
        for(double S:{-1.,1.})
        {
            const FVector Foot=Base+R*(S*(W+.76));
            City.Solid(Foot+Up(5.57),FVector(1.12,1.22,12.82),Steel,EMat::Metal,Forward,false);
            City.Box(Foot+Up(1.79),FVector(1.49,1.58,3.62),Ink,EMat::Metal,Forward,true);
            City.Box(Foot+Up(2.62),FVector(1.56,1.64,.49),Hue,EMat::Lamp,Forward);
            City.Pole(Foot+Up(7.97),Foot-R*(S*5.5)+Up(10.77),.34,.31,Pearl,6);
        }
        const FVector C=Base+Up(11.36);
        City.Box(C,FVector(1.68,2.*W+3.7,1.67),Slate,EMat::Metal,Forward,true);
        Data.Wall(C,FVector(2.24,2.*W+3.7,4.22),Forward,false);
        for(double S:{-1.,1.})
        {
            const FVector Out=Forward*S,Along=Right(Out);
            const FVector Panel=C+Out*1.14;
            const double Width=W*1.61;
            City.Board(Panel,Out,Width,4.46,S<0.?Front:Back,Ink,Pearl);
            City.Box(Panel-Up(2.19),FVector(Width,.36,.24),Hue,EMat::Lamp,Along,true);
            for(double Side:{-1.,1.})
            {
                const FVector Flag=Panel+Along*(Side*(Width*.5+1.91));
                City.Box(Flag,FVector(3.49,.27,4.44),Blue,EMat::Matte,Along,true);
                City.Text(Flag+Out*.21,Out,TEXT("N2"),1.37,White);
            }
            for(int32 K=-1;K<=1;++K)
            {
                const FVector Light=Panel+Out*.33+Along*(K*W*.49)-Up(1.49);
                for(double Side:{-1.,1.})
                    City.Pole(Light-Up(.36),Light+Along*(.56*Side)+Up(.29),.094,.094,Hue,4,EMat::Lamp);
            }
        }
    }

    void Markers()
    {
        Gantry(Main(-3702.),East,18.,TEXT("NORTH SOUND"),TEXT("BAYWATER"),Gold);
        Gantry(Main(-2820.),East,18.,TEXT("SABLE CAY"),TEXT("BAYWATER"),Aqua);
        Gantry(Main(-1546.),East,18.,TEXT("7  /  LOOKOUT"),TEXT("AIRPORT"),Gold);
        Gantry(Main(-335.),East,18.,TEXT("LOOKOUT  500"),TEXT("AURORA"),Aqua);
        Gantry(Main(1112.),East,18.,TEXT("SABLE CAY"),TEXT("LOOKOUT  400"),Gold);
        Gantry(Main(2414.),East,18.,TEXT("SABLE   AHEAD"),TEXT("NORTH SOUND"),Aqua);
        Gantry(Main(3201.),East,18.,TEXT("SUNSTONE  400"),TEXT("TUNNEL  200"),Gold);
        Gantry(Main(4040.),East,18.,TEXT("EAST LIMIT"),TEXT("NORTH SOUND"),Aqua);
        const auto Gate=[&](int32 ID,int32 Index,const TCHAR* Sign,const TCHAR* Reverse,FColor Tint)
        {
            const auto& Path=Line[ID];
            Gantry(Path[Index],(Path[Index+1]-Path[Index-1]).GetSafeNormal2D(),LaneHalf[ID],Sign,Reverse,Tint);
        };
        Gate(2,34,TEXT("NORTH SOUND"),TEXT("CITY   /   AIRPORT"),Aqua);
        Gate(2,103,TEXT("BAYWATER  /  EAST"),TEXT("AURORA"),Gold);
        Gate(3,48,TEXT("BAYWATER"),TEXT("AURORA"),Gold);
        Gate(1,52,TEXT("SUNSTONE"),TEXT("SABLE CAY"),Orange);
        Gate(4,29,TEXT("BRAKE  300"),TEXT("NORTH SOUND"),Rose);

        for(int32 I=0;I<8;++I)
        {
            const double X=-3702.+I*1000.;
            const FVector C=Main(X);
            if(X>WestPortal&&X<EastPortal) continue;
            for(double S:{-1.,1.})
            {
                const FVector P=C+South*(S*18.41);
                if(Junction(P,0,3.)||(X>140.&&X<760.&&S<0.)) continue;
                City.Pole(P,P+Up(4.47),.17,.13,Ink,5);
                for(double Face:{-1.,1.})
                {
                    const FVector F=East*Face;
                    City.Board(P+F*.31+Up(3.67),F,4.17,1.98,
                        *FString::Printf(TEXT("%d KM"),I),Blue,Cream);
                }
            }
        }
        for(double X:{-3702.,4040.})
        {
            const FVector C=Main(X)+Up(.082);
            for(int32 I=-17;I<18;++I)
            {
                const FVector V=C+South*I;
                City.Stripe(V-East,V,1.,I%2?Ink:White);
                City.Stripe(V,V+East,1.,I%2?White:Ink);
            }
        }
        for(int32 I=0;I<6;++I)
        {
            const FVector P(4588.-85.*I,AxisY,26.);
            for(double S:{-1.,1.})
            {
                const FVector Q=P+South*(S*15.91);
                City.Board(Q+Up(3.37),-East,5.67,1.81,*FString::Printf(TEXT("%d M"),100*(I+1)),Ink,I<3?Rose:Gold);
                City.Pole(Q,Q+Up(4.1),.13,.12,Steel,5);
                for(int32 K=0;K<4;++K)
                {
                    const FVector V=Q+East*(K*4.)-South*(S*1.26)+Up(.07);
                    City.Stripe(V,V-South*(S*5.6),.32,I<3?Rose:White);
                }
            }
        }
        for(int32 I=68;I<136;I+=4)
        {
            const FVector P=Line[4][I],F=(Line[4][I+1]-Line[4][I-1]).GetSafeNormal2D();
            const FVector Out=Right(F),Base=P+Out*15.45;
            City.Pole(Base,Base+Up(4.15),.13,.12,Ink,4);
            City.Board(Base+Up(3.39),-Out,8.14,2.65,TEXT("<<<"),Ink,Gold);
        }
    }

    void Build()
    {
        for(int32 I=0;I<5;++I) Surface(I);
        ReturnCatch();
        Tunnel();
        Suspension();
        Arch(-1080.,564.,68.,Pearl,Aqua,false);
        Arch(1830.,576.,62.,Red,Gold,true);
        Rest();
        Markers();
    }
};
}

void FCity::NorthSound()
{
    FExpress Link(*this);
    Link.Build();
}
}
