#include "IslandMirador.h"
#include "IslandCanopy.h"

namespace OD::Aurora::Mirador
{
namespace
{
struct FTrailSigns
{
    FHill& Hill;
    FCity& City;
    FIslandData& Data;
    const TArray<FVector>& P;
    const TArray<FVector>& Across;
    const TArray<double>& Meter;

    void Portal(FVector Foot,FVector F,bool Start)
    {
        const FVector R=Right(F);
        const FVector Crown=Foot+Up(8.13);
        const FColor Glow=Start?Hill.Sky:Hill.Sun;
        for(double Side:{-1.,1.})
        {
            const FVector Edge=Foot+R*(Side*7.36);
            City.Solid(Edge+Up(3.83),FVector(.88,.74,9.38),Hill.Timber,EMat::Matte,F,false);
            City.Box(Edge+Up(.25),FVector(1.25,1.12,2.4),Hill.Steel,EMat::Matte,F,true);
            for(double D:{-1.,1.})
            {
                City.Pole(Edge+F*(.48*D)+Up(4.7),Crown+F*(.48*D)+R*(3.84*Side),.173,.18,Hill.Birch);
                City.Box(Edge+F*(.46*D)+Up(3.01),FVector(.13,.19,2.67),Glow,EMat::Lamp,F);
            }
            City.Box(Edge+Up(8.46),FVector(1.24,1.1,.74),Hill.Green,EMat::Metal,F);
            City.Box(Edge+Up(8.92),FVector(1.34,1.21,.19),Glow,EMat::Lamp,F);
            City.Box(Edge+Up(7.84)-R*(Side*1.19),FVector(.75,1.78,1.63),Hill.Orange,EMat::Matte,F,true);
            for(int32 I=-1;I<=1;++I)
                City.Box(Edge-F*.409+Up(7.85)-R*(Side*1.19+.36*I),FVector(.09,.194,1.16),
                         I==0?Hill.Milk:Glow,EMat::Lamp,F);
        }
        City.Box(Crown+Up(.73),FVector(1.24,16.74,.25),Hill.Dark,EMat::Matte,F,true);
        City.Box(Crown+Up(.91),FVector(.84,16.05,.17),Hill.Birch,EMat::Matte,F);
        City.Board(Crown-Up(.28),-F,10.95,1.91,Start?TEXT("MIRADOR"):TEXT("PORT AURORA"),Hill.Navy,Glow);
        City.Text(Crown+F*.157-Up(.28),F,Start?TEXT("OBSERVATORY"):TEXT("TRAIL END"),.82,Hill.Cream);
        City.Box(Crown-Up(1.33),FVector(.81,11.38,.156),Glow,EMat::Lamp,F,true);
        Data.StreetLight(Crown-Up(1.53),Glow,940.f,21.f);
        if(!Start) return;
        for(int32 J=-9;J<9;++J)
            for(int32 K=0;K<2;++K)
            {
                const FVector Q=Foot+R*(J*.6+.3)-F*(K*.6+.85)+Up(.066);
                City.Stripe(Q-R*.302,Q+R*.302,.603,((J+K)&1)?Hill.Milk:Hill.Dark);
            }
        City.Paint(Foot-F*6.+Up(.069),F,TEXT("DOWNHILL"),1.36,Hill.Milk);
        for(int32 J=0;J<8;++J)
        {
            const FVector Q=Foot-F*(10.+J*9.2)+Up(.076)+R*(J%2==0?2.32:-2.32);
            City.Stripe(Q-R*1.36,Q+R*1.36,.18,Hill.Sun);
            for(double Side:{-1.,1.})
                City.Stripe(Q+R*(Side*1.26),Q+R*(Side*1.26)-F*1.74,.17,Hill.Sun);
        }
    }

    void Guidance(int32 I,const TCHAR* Word,const FColor Ink)
    {
        const FVector F=(P[I+1]-P[I-1]).GetSafeNormal2D();
        const FVector Face=(-F-Right(F)*.36).GetSafeNormal2D();
        const FVector Post=P[I]+Across[I]*6.96;
        City.Pole(Post-Up(1.65),Post+Up(2.8),.135,.108,Hill.Timber);
        City.Board(Post+Up(2.16),Face,3.12,1.28,Word,Hill.Dark,Ink);
        City.Box(Post+Up(1.49),FVector(.5,3.26,.14),Hill.Orange,EMat::Matte,Face,true);
        City.Box(Post+Up(.94),FVector(.25,.41,.38),Ink,EMat::Lamp,F);
    }

    void Suspension(double Start,double End,int32 Spans)
    {
        // Cables and battens follow the cambered deck, even through the
        // changing-radius section around the second ravine.
        const double Pitch=(End-Start)/Spans;
        for(double Side:{-1.,1.})
        {
            FVector Last=FVector::ZeroVector;
            int32 Bay=-1;
            for(int32 I=1;I<P.Num()-1;++I)
            {
                const double S=Meter[I];
                if(S<Start||S>End) continue;
                const double Phase=(S-Start)/Pitch;
                const int32 Cell=FMath::RoundToInt(Phase);
                const double D=FMath::Abs(Cell-Phase);
                const FVector F=(P[I+1]-P[I-1]).GetSafeNormal2D();
                const FVector Anchor=P[I]+Across[I]*(Side*5.69);
                const FVector Cable=Anchor+Up(2.19+5.24*(1.-2.*D)*(1.-2.*D));
                if(Bay>=0) City.Pole(Last,Cable,.096,.096,Hill.Dark,5);
                if(D<.047&&Cell!=Bay)
                {
                    City.Box(Anchor+Up(3.13),FVector(.57,.49,8.97),Hill.Timber,EMat::Matte,F,true);
                    City.Box(Anchor+Up(7.41),FVector(.82,.67,.61),Hill.Steel,EMat::Metal,F,true);
                    City.Box(Anchor+Up(7.84),FVector(.92,.8,.29),Hill.Sun,EMat::Lamp,F);
                    City.Pole(Anchor-Up(.85),Anchor-Right(F)*(Side*2.61)-Up(3.12),.24,.27,Hill.Loam);
                    City.Pole(Anchor+Up(6.79),Anchor-Right(F)*(.82*Side)+Up(6.79),.116,.109,Hill.Dark);
                    City.Box(Anchor-Right(F)*(.82*Side)+Up(6.64),FVector(.27,.71,.17),Hill.Cream,EMat::Lamp,F);
                    if(Side>0.) Data.StreetLight(P[I]+Up(6.4),Hill.Milk,710.f,22.f);
                    Bay=Cell;
                }
                else if(I%3==0)
                {
                    City.Pole(Anchor+Up(.29),Cable,.046,.046,Hill.Steel,4);
                    City.Box(Anchor+Up(.45),FVector(.27,.74,.24),Hill.Birch,EMat::Matte,F);
                }
                Last=Cable;
            }
        }
    }

    void Approach()
    {
        const TArray<FVector>& Link=City.Map.Roads[Spur];
        for(double Side:{-1.,1.})
        {
            const FVector Post=Link[0]+FVector(11.81*Side,15.72,1.59);
            City.Pole(Post-Up(3.),Post+Up(2.71),.22,.19,Hill.Birch);
            City.Board(Post+Up(1.96),-Hill.South,6.78,1.38,TEXT("OBSERVATORY"),Hill.Navy,Hill.Cream);
            City.Board(Post+Up(.52),-Hill.South,6.77,1.16,TEXT("BIKE PARK"),Hill.Green,Hill.Sun);
            City.Box(Post+Up(2.72),FVector(6.96,.75,.18),Hill.Timber);
            City.Pole(Post+Up(2.83),Post+Up(3.46),.13,.13,Hill.Dark);
            City.Box(Post+Up(3.49),FVector(.53,.53,.63),Hill.Sky,EMat::Lamp);
        }
        double S=0.,Next=22.;
        for(int32 I=1;I<Link.Num();++I)
        {
            const FVector F=(Link[I]-Link[I-1]).GetSafeNormal2D();
            const double Length=FVector::Dist2D(Link[I],Link[I-1]);
            S+=Length;
            if(S<19.||S>257.) continue;
            if(I%3==1) City.Stripe(Link[I]+Up(.088),Link[I-1]+Up(.088),.156,Hill.Sun);
            if(S<Next) continue;
            Next+=21.;
            const double Side=I%2==0?1.:-1.;
            const FVector Edge=Link[I]+Right(F)*(Side*7.23);
            const FVector Arm=Edge-Right(F)*(Side*1.41)+Up(5.39);
            City.Pole(Edge-Up(.82),Edge+Up(5.78),.15,.104,Hill.Dark);
            City.Pole(Edge+Up(5.78),Arm,.13,.084,Hill.Timber);
            City.Box(Arm-Up(.16),FVector(.58,.56,.37),Hill.Milk,EMat::Lamp,F);
            City.Box(Arm+Up(.1),FVector(.71,.71,.19),Hill.Green,EMat::Matte,F);
            Data.StreetLight(Arm-Up(.4),Hill.Milk,740.f,21.f);
        }
    }

    void GroundCover()
    {
        if(!City.Owner) return;
        // Frame the crest in small wind-bent stands, preserving the
        // central sightline to Crosswind and the views between switchbacks.
        FRandomStream Trees(23106);
        for(FVector Center:{FVector(-185.,1328.,0.),FVector(-193.,1281.,0.),FVector(-234.,1321.,0.),
                            FVector(-291.,1259.,0.),FVector(-325.,1237.,0.),FVector(-386.,1211.,0.),
                            FVector(-294.,1468.,0.),FVector(-210.,1465.,0.),FVector(-351.,1447.,0.),
                            FVector(-512.,1106.,0.),FVector(-542.,941.,0.),FVector(-652.,749.,0.)})
        {
            for(int32 K=0;K<29;++K)
            {
                const double Distance=4.39*FMath::Sqrt(double(K));
                FVector Foot=Center+Az(K*2.4+Center.X*.4)*Distance;
                FVector N;
                Foot.Z=Data.Bed(Foot.X,Foot.Y,&N);
                if(N.Z<.48||Foot.Z<7.||Reserved(Foot,5.4)||!City.Open(Foot,5.2,29,29)) continue;
                const double Height=Trees.FRandRange(8.3f,18.1f)*(1.-Distance*.011);
                Canopy::Pine(City,Foot,Height,Trees.FRand());
            }
        }
        const int32 Previous=City.Detail;
        City.Detail=2;
        const FColor Fern=RGB(0x526F33),Leaf=RGB(0x92A746),Rush=RGB(0xCDB259);
        const FColor Bloom=RGB(0xFC8958),Stone=RGB(0x877668);
        FRandomStream Scatter(2810391);
        for(int32 I=11;I<P.Num()-34;I+=2)
        {
            const double S=Meter[I];
            if(S<18.||S>2125.||(S>388.&&S<518.)||(S>1114.&&S<1250.)||(S>1705.&&S<1816.)) continue;
            const double Side=Scatter.FRand()<.5?-1.:1.;
            // Anchor the plants on the sloping shoulder. The ground grid sits
            // metres below that surface.
            const FVector A=P[I]+Across[I]*(Side*7.01);
            const FVector B=A+Across[I]*(Side*6.92);
            const FVector Toe(B.X,B.Y,Data.Bed(B.X,B.Y)-.11);
            if(A.Z-Toe.Z>8.25) continue;
            const FVector D=(Toe-A).GetSafeNormal();
            const FVector F=(P[I+1]-P[I-1]).GetSafeNormal();
            const FVector N=((F^D)*Side).GetSafeNormal();
            const FVector Origin=FMath::Lerp(A,Toe,Scatter.FRandRange(.015f,.37f));
            const FColor Tint=I%17<4?Rush:Leaf;
            if(I%10==1)
            {
                const double R=Scatter.FRandRange(.36f,1.39f);
                const FVector Top=Origin+N*(R*.37);
                City.Pole(Origin-N*(.81*R),Top,R,R*.66,Stone,5);
                City.Pole(Top,Top+D*(.143*R)+N*(R*.23),R*.66,.015,Shade(Stone,1.145),5);
                continue;
            }
            const double Height=Scatter.FRandRange(.28f,1.21f);
            for(int32 K=0;K<8;++K)
            {
                const double T=.481*I+2.398*K;
                const FVector R=F*FMath::Cos(T)+D*FMath::Sin(T);
                const FVector Stem=Origin+R*(Height*.339)-N*.17;
                const FVector W=(N^R)*(.137*Height);
                const FVector Tip=Stem+N*(Height*(1.36-.075*K))+R*(Height*(.21+.079*K));
                const FVector Bend=FMath::Lerp(Stem,Tip,.53)+N*(.173*Height);
                const FColor Blade=Mix(Fern,Tint,(K+1)*.125);
                City.Tri(Stem,Bend-W,Bend+W,Blade);
                City.Tri(Bend+W,Bend-W,Tip,Shade(Blade,1.19));
                if(K<3&&I%7==0)
                {
                    City.Tri(Tip,Tip+W*.71+N*.11,Tip-W*.71+N*.11,Bloom);
                    City.Tri(Tip,Tip+R*.09+N*.14,Tip-R*.09+N*.14,Hill.Sun);
                }
            }
        }
        City.Detail=Previous;
    }

    void Build()
    {
        GroundCover();
        Approach();
        Portal(P[0],-Hill.East,true);
        Portal(FVector(-710.72,643.,4.04),-Hill.South,false);
        Suspension(389.,516.,3);
        Suspension(1116.,1248.,3);
        Suspension(1707.,1814.,3);
        const auto Mark=[&](double At,const TCHAR* Word,FColor Hue)
        {
            for(int32 I=1;I<P.Num()-1;++I)
                if(Meter[I]>=At)
                {
                    Guidance(I,Word,Hue);
                    return;
                }
        };
        for(double S:{36.,431.,706.,1818.}) Mark(S-22.,TEXT("JUMP"),Hill.Sun);
        for(double S:{965.,1531.}) Mark(S-21.,TEXT("DROP"),Hill.Orange);
        for(double S:{289.,1347.}) Mark(S-24.,TEXT("WAVES"),Hill.Sky);
        Mark(500.,TEXT("500 M"),Hill.Milk);
        Mark(1000.,TEXT("1 KM"),Hill.Milk);
        Mark(1500.,TEXT("1.5 K"),Hill.Milk);
        Mark(2000.,TEXT("2 KM"),Hill.Milk);
        double Post=24.,Arrow=19.;
        for(int32 I=2;I<P.Num()-2;++I)
        {
            const double S=Meter[I];
            if(S>2141.) break;
            const FVector F=(P[I+1]-P[I-1]).GetSafeNormal2D();
            const double Tilt=Across[I].Z;
            if(S>Post)
            {
                Post+=FMath::Abs(Tilt)>.052?7.8:17.67;
                for(double Side:{-1.,1.})
                {
                    const FVector Q=P[I]+Across[I]*(Side*5.63);
                    City.Pole(Q-Up(1.07),Q+Up(.84),.094,.079,Hill.Timber,5);
                    City.Box(Q+Up(.88),FVector(.19,.18,.24),Side>0.?Hill.Sky:Hill.Sun,EMat::Lamp,F);
                }
            }
            if(FMath::Abs(Tilt)>.047&&S>Arrow)
            {
                const double Side=Tilt>0.?1.:-1.;
                const FVector Sign=P[I]+Across[I]*(Side*6.37)+Up(1.71);
                const FVector Axis=Right(F)*.831-F*(.556*Side);
                const FVector Face=Right(Axis);
                City.Pole(Sign-Up(3.2),Sign,.111,.08,Hill.Loam,5);
                City.Box(Sign,FVector(2.37,.177,1.27),Hill.Navy,EMat::Matte,Axis,true);
                for(double X:{-.77,-.077,.61})
                {
                    const FVector Tip=Sign+Axis*(X-.104*Side)+Face*.156;
                    for(double Y:{-1.,1.})
                        City.Pole(Tip,Tip+Axis*(.413*Side)+Up(.461*Y),.109,.109,Hill.Sun,4,EMat::Lamp);
                }
                Arrow=S+17.28;
            }
            // The takeoff zone is a sequence of edge teeth. Keep the
            // material, camber and true ground normal under the wheels.
            bool Warn=false;
            for(double Lip:{36.,431.,706.,965.,1531.,1818.})
                if(Lip-S>=0.&&Lip-S<16.) Warn=true;
            if(!Warn&&I%5!=0) continue;
            for(double Side:{-1.,1.})
            {
                const FVector A=P[I]-Across[I]*(Side*4.98),B=P[I+1]-Across[I+1]*(Side*4.98);
                City.Stripe(A+Up(.067),B+Up(.067),Warn?.62:.164,Warn?(I%2?Hill.Sun:Hill.Orange):Hill.Birch);
            }
        }
    }
};
}

void TrailArt(FHill& Hill,const TArray<FVector>& Across,const TArray<double>& Meter)
{
    FTrailSigns Signs{Hill,Hill.City,Hill.Data,Hill.City.Map.Roads[Run],Across,Meter};
    Signs.Build();
}
}
