#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FFeeder
{
    FVector A,B;
    double Profile(double Distance) const
    {
        return FMath::Lerp(A.Z,B.Z,Ramp(17.,FVector::Dist2D(A,B)-15.,Distance));
    }
};
const FFeeder Feeders[]={
    {{-2100.,600.,4.},{-2100.,738.,8.}},
    {{1270.,600.,4.},{1270.,751.,8.}},
    {{1010.,1800.,4.},{1010.,1660.,9.}},
    {{-2600.,885.,4.},{-2480.,885.,12.}}
};
}

// Keep approximate arc-length spacing for suspension probes, AI lookahead and
// checkpoint sampling. Centripetal tangents avoid cusps at short hairpin entries.
TArray<FVector> Ribbon(const TArray<FVector>& Control,bool Loop,double Spacing)
{
    TArray<FVector> Out;
    const int32 N=Control.Num();
    const auto Node=[&](int32 I)
    {
        if(Loop) return Control[(I+N)%N];
        if(I<0) return Control[0]*2.-Control[1];
        if(I>=N) return Control[N-1]*2.-Control[N-2];
        return Control[I];
    };
    for(int32 I=0;I<(Loop?N:N-1);++I)
    {
        const FVector A=Node(I-1),B=Node(I),C=Node(I+1),E=Node(I+2);
        const double L=(C-B).Size();
        const double In=FMath::Sqrt((B-A).Size()),Mid=FMath::Sqrt(L),Last=FMath::Sqrt((E-C).Size());
        const FVector V=((B-A)/In-(C-A)/(Mid+In)+(C-B)/Mid)*Mid;
        const FVector W=((C-B)/Mid-(E-B)/(Mid+Last)+(E-C)/Last)*Mid;
        const int32 Count=FMath::CeilToInt(L/Spacing);
        for(int32 J=0;J<Count;++J)
            Out.Add(FMath::CubicInterp(B,V,C,W,double(J)/Count));
    }
    const FVector Endpoint=Loop?Out[0]:Control.Last();
    Out.Add(Endpoint);
    return Out;
}

void FCity::CutRoads()
{
    const auto Add=[&](const TArray<FVector>& Points,double Width,int32 Style,bool Loop)
    {
        FRoute& R=Scenic.AddDefaulted_GetRef();
        R.Points=Ribbon(Points,Loop);
        if(!Loop)
            for(FVector& P:R.Points)
                P.Z=FMath::Lerp(4.,P.Z,Ramp(17.,63.,FMath::Min(FVector::Dist2D(P,Points[0]),
                                                                FVector::Dist2D(P,Points.Last()))));
        R.Width=Width;
        R.Style=Style;
    };

    // 29. Mirador Pass ascends the east face, crests in the centre and descends
    // through a broad sequence of sweepers to the southern expressway.
    Add({
        {0.,600.,4.},{0.,690.,5.},{-90.,747.,14.},{-302.,754.,33.},{-500.,788.,48.},
        {-562.,853.,55.},{-480.,919.,70.},{-150.,913.,100.},{140.,978.,124.},
        {464.,895.,90.},{563.,940.,80.},{548.,1057.,90.},{430.,1100.,104.},
        {196.,1167.,133.},{10.,1210.,155.},{-234.,1165.,137.},{-427.,1113.,113.},
        {-566.,1205.,95.},{-455.,1320.,96.},{-260.,1360.,119.},{0.,1430.,127.},
        {330.,1370.,99.},{548.,1440.,78.},{490.,1550.,64.},{200.,1589.,41.},
        {32.,1650.,19.},{0.,1730.,8.},{0.,1800.,4.}
    },17.,2,false);

    // 30. Cedar Ridge. A high-grip gravel loop among the pines, west of the inlet.
    Add({
        {-2130.,1540.,10.},{-2370.,1510.,19.},{-2470.,1360.,16.},
        {-2430.,1090.,18.},{-2480.,885.,12.},{-2380.,760.,9.},{-2100.,738.,8.},
        {-1890.,780.,20.},{-1800.,894.,22.},{-2000.,986.,36.},{-2110.,890.,35.},
        {-2270.,940.,29.},{-2200.,1080.,43.},{-2000.,1160.,54.},{-1860.,1270.,34.},
        {-1950.,1410.,21.}
    },16.,7,true);

    // 31. Ochre Basin. Fast desert stage with a dogleg, two crests and a jump.
    Add({
        {1640.,1550.,20.},{1240.,1580.,26.},{1010.,1660.,9.},{900.,1510.,6.},
        {1020.,1360.,15.},{996.,1160.,18.},{908.,974.,10.},{986.,776.,12.},
        {1270.,751.,8.},{1430.,917.,23.},{1710.,813.,17.},{1950.,895.,22.},
        {2200.,744.,10.},{2410.,870.,9.},{2350.,1070.,18.},{2470.,1250.,15.},
        {2350.,1520.,14.},{2140.,1600.,19.},{1990.,1420.,25.},{2180.,1210.,30.},
        {2040.,1100.,33.},{1660.,1180.,18.},{1400.,1080.,26.},{1230.,1200.,35.},
        {1370.,1330.,31.},{1740.,1310.,27.},{1870.,1430.,33.},{1830.,1530.,26.}
    },18.,4,true);

    // The eastern starting strip crosses the dirt circuit at grade. Ease
    // the loop onto the common deck, with a 2 cm lip to show the paint.
    for(FVector& P:Scenic[2].Points)
        if(P.X>2260.&&P.X<2440.)
            P.Z=FMath::Lerp(8.18,P.Z,Ramp(26.,62.,FMath::Abs(P.Y-814.)));

    // 32. Eastport freight loop.
    Add({
        Flat(2700,0),Flat(2700,-290),Flat(2750,-420),Flat(2920,-428),Flat(3000,-354),
        Flat(2990,-175),Flat(2890,-110),Flat(2890,90),Flat(3010,180),Flat(3020,400),
        Flat(2900,532),Flat(2770,520),Flat(2700,389)
    },21.,2,true);

    // 33. Aurora Grand Prix.
    Add({
        Flat(-1600,370),Flat(-1280,370),Flat(-1112,320),Flat(-1100,178),
        Flat(-1190,128),Flat(-1330,202),Flat(-1490,126),Flat(-1640,198),
        Flat(-1910,146),Flat(-2200,150),Flat(-2340,206),Flat(-2330,318),
        Flat(-2200,380),Flat(-2110,278),Flat(-2000,310),Flat(-1990,460),
        Flat(-1910,496),Flat(-1770,396)
    },19.,5,true);

    // Cut the sampled terrain before generating render vertices. Keep the nearest
    // centreline elevation in each overlap, including on both sides of a hairpin.
    TArray<float> Distance, Target;
    Distance.Init(1.e7f,D.Height.Num());
    Target.Init(0.f,D.Height.Num());
    for(int32 K=0;K<3;++K)
    {
        const auto& Points=Scenic[K].Points;
        for(int32 I=1;I<Points.Num();++I)
        {
            const FVector P=Points[I-1],V=Points[I]-P;
            const double Inv=1./V.SizeSquared2D();
            const int32 X=FMath::RoundToInt((P.X-X0)/Grid),Y=FMath::RoundToInt((P.Y-Y0)/Grid);
            for(int32 J=Y-6;J<=Y+6;++J)
                for(int32 U=X-6;U<=X+6;++U)
                {
                    const FVector Q(X0+U*Grid,Y0+J*Grid,0.);
                    const double T=FMath::Clamp(((Q.X-P.X)*V.X+(Q.Y-P.Y)*V.Y)*Inv,0.,1.);
                    const FVector Hit=P+V*T;
                    const double Sep=FVector::Dist2D(Q,Hit);
                    const int32 ID=U+J*(NX+1);
                    if(Sep<Distance[ID])
                    {
                        Distance[ID]=float(Sep);
                        // A road bed grades into the undisturbed hill across ~70 m.
                        Target[ID]=float(Hit.Z-(K==0?1.72:1.18));
                    }
                }
        }
    }
    for(int32 I=0;I<Distance.Num();++I)
    {
        if(Distance[I]>=105.f) continue;
        D.Height[I]=FMath::Lerp(Target[I],D.Height[I],float(Ramp(39.,105.,Distance[I])));
    }
    // Keep the full motorway width level through each junction. Cut only the
    // small amount of raised terrain that overlaps a feeder's eased approach.
    for(const FFeeder& Spur:Feeders)
    {
        const FVector F=(Spur.B-Spur.A).GetSafeNormal2D();
        const double Length=FVector::Dist2D(Spur.A,Spur.B);
        const int32 BX=FMath::RoundToInt((Spur.A.X-X0)/Grid),BY=FMath::RoundToInt((Spur.A.Y-Y0)/Grid);
        for(int32 V=BY-10;V<=BY+10;++V)
            for(int32 U=BX-10;U<=BX+10;++U)
            {
                const FVector Q=FVector(X0+U*Grid,Y0+V*Grid,0.)-Spur.A;
                const double Along=FMath::Clamp(Q|F,0.,Length);
                const double Dist=(Q-F*Along).Size2D();
                if(Dist>43.) continue;
                const double Cap=Spur.Profile(Along)-.05-.51*Ramp(0.,24.,Along);
                float& Height=D.Height[U+V*(NX+1)];
                if(Height>Cap) Height=float(FMath::Lerp(Cap,double(Height),Ramp(23.,43.,Dist)));
            }
    }
    // Level the cargo terminal to match the quay and concrete apron.
    for(int32 Y=0;Y<=NY;++Y)
        for(int32 X=0;X<=NX;++X)
        {
            const double U=X0+X*Grid,V=Y0+Y*Grid;
            if(U>=2620.&&U<=3080.&&V>=-560.&&V<=630.) D.Height[X+Y*(NX+1)]=float(Grade);
        }
}

void FCity::Hills()
{
    for(int32 K=0;K<Scenic.Num();++K)
    {
        const FRoute& Route=Scenic[K];
        const auto& P=Route.Points;
        const double R=Route.Width*.5;
        Lane(P,Route.Width,Route.Style);
        const bool Loop=P.Last().Equals(P[0]);
        const bool Circuit=Route.Style==5;
        const auto Side=[&](int32 I)
        {
            const int32 Max=P.Num()-1;
            const FVector A=I>0 ? P[I-1] : (Loop?P[Max-1]:P[0]*2.-P[1]);
            const FVector B=I<Max ? P[I+1] : (Loop?P[1]:P[Max]*2.-P[Max-1]);
            const FVector V=Right(P[I]-A).GetSafeNormal(),W=Right(B-P[I]).GetSafeNormal();
            return (V+W)/FMath::Max(.1,1.+(V|W));
        };
        for(double Sign:{-1.,1.})
        {
            FVector U=Side(0)*Sign;
            for(int32 I=1;I<P.Num();++I)
            {
                const FVector V=Side(I)*Sign;
                const FVector A=P[I-1]+U*R,B=P[I]+V*R;
                if(K<3)
                {
                    const FVector Q=A+U*8.,W=B+V*8.;
                    const FVector E(Q.X,Q.Y,D.Bed(Q.X,Q.Y)-.07);
                    const FVector C(W.X,W.Y,D.Bed(W.X,W.Y)-.07);
                    const FColor Gravel=K==2 ? RGB(0xCE945D) : K==1 ? RGB(0x887960) : RGB(0x908573);
                    Quad(A,B,C,E,Gravel);
                    D.Floor(A,B,C,E,ESurface::Gravel);
                }
                if(Circuit)
                {
                    const FColor Red=RGB(0xEC472D),White=RGB(0xF0E9DF);
                    const FVector Mid=(A+B)*.5+Up(.025);
                    Stripe(A+Up(.025),Mid,1.15,Red);
                    Stripe(Mid,B+Up(.025),1.15,White);
                }
                const bool ExitStrip=K==2&&B.X>2180.&&FMath::Abs(B.Y-814.)<21.;
                const bool Lookout=K==0&&FMath::Abs(B.X-10.)<15.&&B.Y>1207.&&B.Y<1230.;
                if((I%5)==0 && K<3&&!ExitStrip&&!Lookout)
                {
                    const FVector Post=B+V*.5-Up(.18);
                    Loose(Post,EProp::Guide,V.GetSafeNormal2D(),TEXT(""),Sign<0.?RGB(0xFFC132):RGB(0xF04825));
                }
                U=V;
            }
        }
    }
    Lane({Flat(2600,0),Flat(2700,0)},22.,2);
    Lane({Flat(-2500,210),Flat(-2340,206)},18.,2);
    Lane({Flat(-1640,0),Flat(-1640,198)},18.,2);

    for(const FFeeder& Spur:Feeders)
    {
        const FVector F=(Spur.B-Spur.A).GetSafeNormal2D(),W=Right(F);
        const double Length=FVector::Dist2D(Spur.A,Spur.B);
        const int32 Steps=FMath::CeilToInt(Length/3.);
        // Match the longitudinal grade of the receiving dirt road instead of
        // running the ramp up through its outside lane.
        const FGround G=D.Trace(Spur.B-F*5.+Up(2.),FVector::DownVector,4.);
        const double GradeAtEnd=G.Hit?FMath::Clamp((G.Point.Z-Spur.B.Z)/5.,-.034,.034):0.;
        TArray<FVector> L;
        for(int32 I=0;I<=Steps;++I)
        {
            const double T=double(I)/Steps,Dst=T*Length;
            FVector P=FMath::Lerp(Spur.A,Spur.B,T);
            P.Z=Spur.Profile(Dst)+GradeAtEnd*(Length-Dst)*Ramp(Length-32.,Length-9.,Dst);
            L.Add(P);
        }
        Lane(L,14.,4);
        for(int32 I=1;I<L.Num();++I)
            for(double S:{-1.,1.})
            {
                const FVector A=L[I-1]+W*(7.*S),B=L[I]+W*(7.*S);
                FVector P=A+W*(6.*S),Q=B+W*(6.*S);
                P.Z=D.Bed(P.X,P.Y)-.05;
                Q.Z=D.Bed(Q.X,Q.Y)-.05;
                Quad(A,B,Q,P,RGB(0x977451));
                D.Floor(A,B,Q,P,ESurface::Gravel);
            }
    }
    // 41–43. A second deck with dedicated on-ramps from the coastal belt.
    Viaduct(Ribbon({{-2320.,-700.,4.},{-2220.,-700.,4.8},{-1980.,-700.,14.2},
                    {-1720.,-700.,22.},{-1490.,-700.,22.},{0.,-700.,22.},
                    {1490.,-700.,22.},{1720.,-700.,22.},{1980.,-700.,14.2},
                    {2220.,-700.,4.8},{2320.,-700.,4.}},false),true);
    for(double S:{-1.,1.})
        Viaduct(Ribbon({{2020.*S,-784.,4.},{1910.*S,-770.,4.4},{1770.*S,-755.,9.},
                        {1530.*S,-749.,19.},{1410.*S,-742.,22.},{1330.*S,-722.,22.},
                        {1220.*S,-708.,22.}},false),false);
    Tunnel();
    // 44. The handling oval interleaves sweepers and a tightening double apex.
    Lane(Ribbon({Flat(1230,-220),Flat(1530,-220),Flat(1700,-160),Flat(1860,-220),
                 Flat(2170,-220),Flat(2320,-153),Flat(2265,-82),Flat(1920,-69),
                 Flat(1720,-111),Flat(1500,-70),Flat(1280,-72),Flat(1120,-139)},true),18.,5);
    // 45. Half-pipe and the adjoining four-surface brake test.
    BankTest();
    TestSigns();
}

void FCity::ShoreTrails()
{
    const auto BuildTrail=[&](const TArray<FVector>& Controls,bool Gravel)
    {
        TArray<FVector> P=Ribbon(Controls,false);
        const double Half=9.45;
        double Distance=0.;
        for(int32 I=0;I<P.Num();++I)
        {
            if(I) Distance+=FVector::Dist2D(P[I],P[I-1]);
            // Small rolling crests between gate positions. The surface fades into
            // undisturbed ground at the start and finish to keep the grid level.
            const double ValeApproach=Gravel?Ramp(29.,85.,FMath::Abs(P[I].Y-600.)):1.;
            const double Envelope=Ramp(0.,65.,Distance)*Ramp(0.,65.,FVector::Dist2D(P[I],P.Last()))*ValeApproach;
            const double Ripple=.29*(1.+FMath::Sin(Distance*.039))+.084*(1.+FMath::Cos(Distance*.092));
            const double Rise=1.41*FMath::Pow(FMath::Max(0.,FMath::Sin(Distance*.014)),6.);
            const FVector Edge=Right(P[FMath::Min(I+1,P.Num()-1)]-P[FMath::Max(I-1,0)]).GetSafeNormal()*Half;
            const double Bottom=FMath::Max3(D.Bed(P[I].X,P[I].Y),
                D.Bed(P[I].X+Edge.X,P[I].Y+Edge.Y),D.Bed(P[I].X-Edge.X,P[I].Y-Edge.Y));
            P[I].Z=.05+Bottom+Envelope*(Rise+Ripple);
        }
        Map.Roads.Add(P);
        Map.RoadWidths.Add(float(2.*Half));
        const auto Side=[&](int32 I)
        {
            return Right(P[FMath::Min(I+1,P.Num()-1)]-P[FMath::Max(I-1,0)]).GetSafeNormal();
        };
        const FColor Surface=Gravel?RGB(0x9E9890):RGB(0xE6C489);
        const ESurface Contact=Gravel?ESurface::Gravel:ESurface::Sand;
        FRandomStream Scatter(Gravel?419:1481);
        for(int32 I=1;I<P.Num();++I)
        {
            const FVector A=P[I-1],B=P[I],L=Side(I-1),R=Side(I);
            const FVector V=A-L*Half,W=B-R*Half,Q=B+R*Half,Z=A+L*Half;
            Quad(V,W,Q,Z,Shade(Surface,Scatter.FRandRange(.97f,1.03f)),EMat::Road);
            RoadMask(V,Half,-1.,-1.);
            D.Floor(V,W,Q,Z,Contact);
            for(double Sign:{-1.,1.})
            {
                const FVector Start=A+L*(Half*Sign),End=B+R*(Half*Sign);
                FVector Inner=Start+L*Sign*8.,Outer=End+R*Sign*8.;
                Inner.Z=D.Bed(Inner.X,Inner.Y)-.07;
                Outer.Z=D.Bed(Outer.X,Outer.Y)-.07;
                Quad(Start,End,Outer,Inner,Shade(Surface,.88),EMat::Road);
                D.Floor(Start,End,Outer,Inner,Contact);
                if(I%6==0&&(!Gravel||FMath::Abs(End.Y-600.)>22.))
                {
                    const FVector Rail=End+R*Sign*.65;
                    Loose(Rail-Up(.2),EProp::Guide,R,TEXT(""),RGB(0xE06D2C));
                }
                if(I%4==0)
                {
                    FVector Rock=B+R*(Sign*Scatter.FRandRange(32.f,52.f));
                    Rock.Z=D.Bed(Rock.X,Rock.Y);
                    const bool BridgeFoot=Rock.X>1900.&&Rock.X<2035.&&Rock.Y<2020.;
                    if(!BridgeFoot&&Rock.Z>1.2&&Open(Rock,13.)&&
                       (Rock.Y>1884.||Rock.X<-2640.))
                    {
                        const bool Tree=Gravel&&(I%12)==0;
                        const double Size=Tree?Scatter.FRandRange(9.f,16.f):Scatter.FRandRange(1.9f,6.f);
                        if(Gravel&&FMath::Abs(Rock.Y-600.)<33.) continue;
                        if(Tree) Pine(Rock,Size);
                        else Boulder(Rock,Size,!Gravel);
                    }
                }
            }
        }
    };
    // 47 and 48. The coastal rally stages use the same spines as the race gates.
    BuildTrail({Flat(-2700,-700),Flat(-2678,-505),Flat(-2680,-315),Flat(-2700,-136),
        Flat(-2760,120),Flat(-2660,315),Flat(-2680,471),Flat(-2760,665),Flat(-2710,866),
        Flat(-2660,1050),Flat(-2710,1275),Flat(-2770,1460),Flat(-2700,1670)},true);
    BuildTrail({Flat(-1130,1910),Flat(-870,1970),Flat(-610,1890),Flat(-370,1940),
        Flat(-80,2010),Flat(135,1915),Flat(380,1870),Flat(710,1940),Flat(980,1880),
        Flat(1190,1940),Flat(1390,1990),Flat(1610,1900),Flat(1840,1930),Flat(2090,2010),
        Flat(2310,1920)},false);
}
}
