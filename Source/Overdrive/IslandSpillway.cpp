#include "IslandPrivate.h"

namespace OD::Aurora
{
void BuildPumpworks(FCity& City);

namespace
{
struct FSpillway
{
    FCity& City;
    FIslandData& Data;
    TArray<FVector> Line,Pump;
    TArray<FVector> Side,Verge;
    TArray<double> Heights;
    static constexpr double RoadEdge=13.,WallWidth=20.,Lip=RoadEdge+WallWidth;
    static constexpr double Half=11.7;
    static constexpr int32 Strips=9;
    static constexpr int32 SlideCount=28;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Stone=RGB(0xA0927C),Damp=RGB(0x64757A),White=RGB(0xF1EFE4),Ink=RGB(0x233345);
    const FColor Safety=RGB(0xFDB72C),Orange=RGB(0xEE4E29),Blue=RGB(0x1988BC),Teal=RGB(0x40F3C9);
    const FColor Steel=RGB(0x526474),Ivory=RGB(0xD5C7A9),Red=RGB(0xB9372B),Tar=RGB(0x484E56);

    explicit FSpillway(FCity& In):City(In),Data(In.D)
    {
        Line=Ribbon({
            {2820.,600.,4.05},
            {2820.,689.,3.88},
            {2780.,782.,2.1},
            {2778.,859.,1.45},
            {2814.,937.,1.32},
            {2872.,1043.,1.2},
            {2898.,1124.,1.2},
            {2897.,1198.,1.25},
            {2849.,1268.,1.25},
            {2748.,1342.,1.16},
            {2701.,1425.,1.18},
            {2724.,1506.,1.23},
            {2801.,1576.,1.24},
            {2849.,1656.,1.32},
            {2848.,1760.,1.32},
            {2784.,1848.,1.24},
            {2744.,1912.,1.15},
            {2744.,1970.,1.05}
        },false,4.);
        for(int32 K=1;K<=SlideCount;++K)
        {
            const double Z=1.05-5.75*Ramp(0.,SlideCount,K);
            Line.Add(FVector(2744.,1970.+K*5.,Z));
        }
    }

    static double StripHeight(double X)
    {
        return FMath::Lerp(8.20,4.012,Ramp(2410.,2520.,X));
    }

    void Cut()
    {
        // Lower only the channel bed. Outside the liner the old coastal
        // terrain and seabed are still used, including both bridge landings.
        for(int32 J=0;J<=NY;++J)
        {
            const double Y=Y0+J*Grid;
            if(Y<625.||Y>2200.) continue;
            for(int32 I=0;I<=NX;++I)
            {
                const double X=X0+I*Grid;
                // Cut the tail of Ochre Basin back from the western launch
                // apron. Its groomed strip crosses the level A1 at x=2600.
                if(X>=2150.&&X<2600.&&Y>=740.&&Y<=880.)
                {
                    const double Weight=Ramp(2150.,2180.,X)*Ramp(66.,34.,FMath::Abs(Y-814.));
                    float& Soil=Data.Height[J*(NX+1)+I];
                    const double Target=FMath::Max(Grade,StripHeight(X)-.63);
                    if(Soil>Target) Soil=float(FMath::Lerp(double(Soil),Target,Weight));
                }
                if(X<2610.||X>3020.) continue;
                const FVector V(X,Y,0.);
                double Best=1.e6,Cap=Grade;
                for(int32 K=1;K<Line.Num();++K)
                {
                    const FVector P=Line[K-1];
                    if(FMath::Abs(P.Y-Y)>105.) continue;
                    const FVector D=Line[K]-P;
                    const double T=FMath::Clamp(((X-P.X)*D.X+(Y-P.Y)*D.Y)/D.SizeSquared2D(),0.,1.);
                    const FVector Foot=P+D*T;
                    const double R=FVector::DistSquared2D(Foot,V);
                    if(R<Best) { Best=R; Cap=Foot.Z-1.34; }
                }
                if(Best>8100.) continue;
                float& Ground=Data.Height[J*(NX+1)+I];
                if(Ground<=Cap) continue;
                const double Weight=Ramp(90.,39.,FMath::Sqrt(Best));
                Ground=float(FMath::Lerp(double(Ground),Cap,Weight));
            }
        }
    }

    static FVector Edge(const TArray<FVector>& Path,int32 I)
    {
        const int32 A=FMath::Max(I-1,0),B=FMath::Min(I+1,Path.Num()-1);
        return Right(Path[B]-Path[A]).GetSafeNormal2D();
    }

    void Profile()
    {
        const auto Under=[](double Delta,double Weight)
        {
            return 1.-Weight*Ramp(85.,21.,FMath::Abs(Delta));
        };
        for(int32 I=0;I<Line.Num();++I)
        {
            const double Y=Line[I].Y;
            const double RampUp=Ramp(623.,754.,Y)*Ramp(2040.,1875.,Y);
            const double Top=RampUp*Under(Y-860.,.65)*Under(Y-1124.,.4)*Under(Y-1700.,.65);
            Side.Add(Edge(Line,I));
            Heights.Add(13.2*Top);
        }
        Pump=Ribbon({
            {2600.,860.,4.04},
            {2650.,860.,6.2},
            {2710.,860.,13.8},
            {2778.,860.,16.7},
            {2860.,860.,13.8},
            {2930.,860.,8.8},
            {3000.,925.,7.8},
            {3034.,1030.,6.4},
            {3022.,1175.,6.5},
            {2941.,1334.,8.5},
            {2930.,1440.,7.2},
            {2992.,1545.,7.2},
            {3005.,1632.,9.6},
            {2962.,1692.,14.1},
            {2900.,1700.,16.4},
            {2790.,1700.,16.1},
            {2715.,1700.,10.4},
            {2658.,1651.,5.8},
            {2610.,1552.,4.18},
            {2600.,1502.,4.05}
        },false,5.);
        for(int32 I=0;I<Pump.Num();++I)
        {
            FVector& P=Pump[I];
            const double A=Ramp(21.,58.,FVector::Dist2D(P,Pump[0]));
            P.Z=FMath::Lerp(4.04,P.Z,A);
            Verge.Add(Edge(Pump,I));
        }
    }

    FVector Point(int32 I,double Sign,double X) const
    {
        const double U=FMath::Clamp((X-RoadEdge)/WallWidth,0.,1.);
        return Line[I]+Side[I]*(Sign*X)+Up(Heights[I]*U*U);
    }

    void Bowl(int32 I,double S)
    {
        const auto Strip=[&](double X,double W,FColor C,EMat Type=EMat::Matte)
        {
            const double L=X-.5*W*S,R=X+.5*W*S;
            const FVector A=Point(I-1,S,L),B=Point(I,S,L),C1=Point(I,S,R),D=Point(I-1,S,R);
            City.Quad(A+Up(.069),B+Up(.069),C1+Up(.069),D+Up(.069),C,Type);
        };
        for(int32 J=0;J<Strips;++J)
        {
            const double X=RoadEdge+WallWidth*double(J)/Strips,Y=X+WallWidth/Strips;
            const double L=S>0.?X:Y,R=S>0.?Y:X;
            const FVector A=Point(I-1,S,L),B=Point(I,S,L),C=Point(I,S,R),D=Point(I-1,S,R);
            const FColor Tint=J==0?Mix(Stone,Damp,.47):Shade(Stone,(I/5)%2?.98:1.02);
            City.Quad(A,B,C,D,Tint,EMat::Road);
            Data.BankedFloor(A,B,C,D,ESurface::Asphalt,
                float(Heights[I-1]/(Strips*Strips)),float(Heights[I]/(Strips*Strips)));
            // Expansion joints align to the actual joints in the slab.
            if(I%5==0&&City.Owner)
            {
                const FVector H=Up(.026);
                City.Quad(A+H,FMath::Lerp(A,B,.033)+H,FMath::Lerp(D,C,.033)+H,D+H,Steel);
            }
        }
        const FVector P=Point(I-1,S,Lip),Q=Point(I,S,Lip);
        const FVector R=Point(I-1,S,Lip+3.2),T=Point(I,S,Lip+3.2);
        if(S>0.) City.Quad(P,Q,T,R,Steel);
        else City.Quad(R,T,Q,P,Steel);
        Data.Floor(P,Q,T,R);
        const auto Foot=[&](int32 K)
        {
            const FVector V=Point(K,S,Lip+13.);
            return FVector(V.X,V.Y,Data.Bed(V.X,V.Y)-.1);
        };
        const FVector U=Foot(I-1),V=Foot(I);
        if(S>0.) City.Quad(R,T,V,U,Stone);
        else City.Quad(U,V,T,R,Stone);
        Data.Floor(R,T,V,U,ESurface::Gravel);
        if(P.Y<636.||P.Y>2010.) return;
        Strip(Lip-.74,1.31,I%2?Safety:Ink);
        Strip(Lip-1.62,.145,Teal,EMat::Lamp);
        Strip(16.42,.51,Blue);
        Strip(17.19,.21,White);
        Strip(25.1,.19,Ink);
        if(I%3) Strip(25.56,.55,Orange);
        if(I%12==0)
        {
            City.Pole(R,R+Up(2.71),.081,.067,Ink,5);
            City.Box(R+Up(2.78),FVector(.31,.27,.34),Orange,EMat::Lamp);
        }
    }

    void Chute()
    {
        for(int32 I=1;I<Line.Num();++I)
        {
            const FVector A=Line[I-1],B=Line[I],U=Side[I-1],V=Side[I];
            const FVector L=A-U*RoadEdge,R=A+U*RoadEdge,Q=B-V*RoadEdge,T=B+V*RoadEdge;
            City.Quad(L,Q,T,R,I%9?Damp:Shade(Damp,.96),EMat::Road);
            Data.BankedFloor(L,Q,T,R);
            for(double S:{-1.,1.})
            {
                Bowl(I,S);
                const FVector X=A+U*(S*11.65)+Up(.027),Y=B+V*(S*11.65)+Up(.027);
                City.Stripe(X,Y,.24,White);
                if(I%3==0) City.Stripe(X+U*(S*.52),Y+V*(S*.52),.33,Teal,EMat::Lamp);
            }
            if(I%4==0) City.Stripe(A+Up(.033),B+Up(.033),.18,Safety);
        }
        TArray<FVector> Dry,Slide;
        const int32 At=Line.Num()-1-SlideCount;
        for(int32 I=0;I<=At;++I) Dry.Add(Line[I]);
        for(int32 I=At;I<Line.Num();++I) Slide.Add(Line[I]);
        City.Map.Roads.Add(MoveTemp(Dry));
        City.Map.RoadWidths.Add(25.f);
        City.Map.Roads.Add(MoveTemp(Slide));
        City.Map.RoadWidths.Add(25.f);
    }

    bool OnSpillway(FVector P,double W) const
    {
        for(const FVector& A:Line)
            if(FVector::DistSquared2D(P,A)<W*W) return true;
        return false;
    }

    void Viaduct()
    {
        double Span=0.;
        for(int32 I=1;I<Pump.Num();++I)
        {
            const FVector A=Pump[I-1],B=Pump[I],U=Verge[I-1],V=Verge[I];
            const FVector F=(B-A).GetSafeNormal2D();
            const double L=FVector::Dist2D(A,B);
            const FVector W=U*Half,Q=V*Half;
            const FVector C=(A+B)*.5;
            City.Quad(A-W,B-Q,B+Q,A+W,Tar,EMat::Road);
            City.RoadMask(A-W,1.3,1.,1.);
            Data.BankedFloor(A-W,B-Q,B+Q,A+W);
            if(C.X<2639.) continue;
            const bool Lift=C.X>2680.;
            const FVector Rock=Up(1.54);
            if(Lift)
            {
                City.Quad(A+W-Rock,B+Q-Rock,B-Q-Rock,A-W-Rock,Steel);
                Data.Wall(C-Up(1.17),FVector(L+.3,Half*2.,.71),F,false);
                if(I%6==0)
                    City.Box(B-Up(1.84),FVector(.72,Half*2.+.2,.94),Steel,EMat::Metal,F,true);
            }
            for(double S:{-1.,1.})
            {
                const FVector P=A+W*S,R=B+Q*S;
                const FVector Edge=U*S,Next=V*S;
                if(!Lift)
                {
                    const FVector X=P+Edge*5.,Y=R+Next*5.;
                    const FVector Foot(X.X,X.Y,Data.Bed(X.X,X.Y)-.08);
                    const FVector Tip(Y.X,Y.Y,Data.Bed(Y.X,Y.Y)-.08);
                    City.Quad(P,R,Tip,Foot,Stone);
                    Data.Floor(P,R,Tip,Foot,ESurface::Gravel);
                }
                const auto Bar=[&](double Offset,double Width,FColor Tint)
                {
                    City.RoadLine(A+Edge*Offset+Up(.031),B+Next*Offset+Up(.031),Width,Tint);
                };
                Bar(.22,.17,Safety);
                Bar(Half-1.46,.33,White);
                if(I%2==0) Bar((Half-1.5)*.5,.18,White);
                const FVector H=Up(1.2);
                City.Quad(P-Rock,R-Rock,R+H,P+H,Steel);
                City.Quad(P-Edge*.037+Up(.51),R-Next*.037+Up(.51),
                          R-Next*.037+Up(.95),P-Edge*.037+Up(.95),I%3?White:Orange);
                City.Quad(P+H,R+H,R+H+Next*.52,P+H+Edge*.52,White);
                City.Quad(P+H+Edge*.52,R+H+Next*.52,R-Rock,P-Rock,Blue);
                Data.Wall((P+R)*.5+Up(.58),FVector(L+.35,.44,1.88),F,false);
                if(I%3==0) City.Box(P+H+Up(.08),FVector(.72,.38,.16),Teal,EMat::Lamp,F);
                if(I%12==0&&!(P.X>2995.&&FMath::Abs(P.Y-1082.)<45.))
                {
                    City.Pole(P,P+Up(7.2),.136,.11,Steel,5);
                    City.Pole(P+Up(7.18),P+Up(8.82)-Edge*2.39,.123,.088,Steel,5);
                    const FVector Lamp=P+Up(8.81)-Edge*2.93;
                    City.Box(Lamp,FVector(.61,1.91,.17),White,EMat::Lamp,F,true);
                    if(City.Owner) Data.StreetLight(Lamp-Up(.17),White,348.f,20.f);
                }
            }
            Span+=L;
            if(Span<69.||!Lift||OnSpillway(B,55.)) continue;
            const double Depth=B.Z-Data.Bed(B.X,B.Y);
            if(Depth<3.) continue;
            Span=0.;
            City.Solid(B-Up(Depth*.5+1.67),FVector(4.6,7.8,Depth),Ivory,EMat::Matte,F,false);
            City.Box(B-Up(2.14),FVector(5.8,Half*1.71,1.38),Blue,EMat::Metal,F,true);
            City.Box(B-Up(3.2),FVector(4.76,8.04,1.17),Orange,EMat::Matte,F);
        }
        City.Map.Roads.Add(Pump);
        City.Map.RoadWidths.Add(float(Half*2.));
    }

    // Six vehicles can form up in the basin before crossing Ochre Basin
    // broadside. Keep this junction flat, and leave it free of signs and
    // barriers so the rally loop can be run in both directions.
    void GridStrip()
    {
        const auto Center=[](double X) { return FVector(X,814.,StripHeight(X)); };
        constexpr double Radius=14.;
        const auto Soil=[&](FVector P)
        {
            P.Z=Data.Bed(P.X,P.Y)-.06;
            return P;
        };
        for(int32 I=0;I<64;++I)
        {
            const double X=2200.+5.*I;
            const FVector A=Center(X),B=Center(X+5.);
            const FVector V=South*Radius;
            City.Quad(A-V,B-V,B+V,A+V,Tar,EMat::Road);
            Data.Floor(A-V,B-V,B+V,A+V,ESurface::Asphalt);
            const bool Crossing=X>=2310.&&X<2410.;
            for(double S:{-1.,1.})
            {
                const FVector L=A+V*S,H=B+V*S;
                const FVector U=Soil(L+South*(11.*S)),W=Soil(H+South*(11.*S));
                City.Quad(L,H,W,U,Damp);
                Data.Floor(L,H,W,U,ESurface::Gravel);
                if(Crossing) continue;
                City.Stripe(L+Up(.038),H+Up(.038),.41,White);
                City.Stripe(L-South*(.62*S)+Up(.041),H-South*(.62*S)+Up(.041),.47,I%4?Teal:Ink);
                if(I%4==0)
                    City.Box(L-South*(1.15*S)+Up(.017),FVector(.47,.27,.055),Teal,EMat::Lamp);
                if(X>2412.&&I%5==1)
                    City.Stripe(L-South*(5.*S)+Up(.046),B+Up(.046),.41,Teal);
                if(X>=2230.&&X<=2305.&&I%3==0)
                {
                    const FVector End=B+South*(S*4.7)-East*(S>0.?3.5:0.)+Up(.043);
                    City.Stripe(End-South*2.24,End+South*2.24,.27,White);
                    for(double Offset:{-2.2,2.2})
                        City.Stripe(End+South*Offset,End+South*Offset-East*1.48,.24,White);
                }
            }
            if(!Crossing&&I%2==0) City.Stripe(A+Up(.037),B+Up(.037),.18,White);
        }
        const FVector Base=Center(2200.),L=Base-South*Radius,R=Base+South*Radius;
        const FVector U=Soil(L-East*33.),W=Soil(R-East*33.);
        City.Quad(U,L,R,W,Damp);
        Data.Floor(U,L,R,W,ESurface::Gravel);
        City.Paint(Center(2216.)+Up(.06),East,TEXT("EAST  RUN"),3.24,Teal);
    }

    void Leap(bool Reverse)
    {
        constexpr double FlatZ=4.045,TakeOff=121.,TouchDown=228.,Coast=340.;
        const FVector Begin=Reverse?FVector(3030.,1750.,FlatZ):FVector(2600.,814.,FlatZ);
        const FVector F=Reverse?-East:East,R=Right(F);
        const FColor Dye=Reverse?Orange:Teal;
        // Two identical jumps, opposite headings. A 104 m eased run-in
        // gives both axles time to load before the final 17 degree tangent.
        const auto Height=[&](double S)
        {
            if(S<TouchDown)
            {
                const double V=FMath::Clamp((S-17.)/(TakeOff-17.),0.,1.);
                const double Seam=Reverse?0.:.033*Ramp(51.,18.,S);
                return (14.8-FlatZ)*V*V*V-Seam;
            }
            return (11.8-FlatZ)*FMath::Square(FMath::Clamp((Coast-S)/(Coast-TouchDown),0.,1.));
        };
        const auto Center=[&](double S) { return Begin+F*S+Up(Height(S)); };
        const auto Span=[&](double Start,double End,int32 N,double HalfSpan,bool Launch)
        {
            FVector A=Center(Start);
            const FVector W=R*HalfSpan;
            for(int32 J=1;J<=N;++J)
            {
                const double T=double(J)/N;
                const FVector B=Center(FMath::Lerp(Start,End,T));
                City.Quad(A-W,B-W,B+W,A+W,Tar,EMat::Road);
                Data.Floor(A-W,B-W,B+W,A+W,ESurface::Stunt);
                for(double S:{-1.,1.})
                {
                    const FVector L=A+W*S,H=B+W*S;
                    const FVector U(L.X,L.Y,Data.Bed(L.X,L.Y)-.46);
                    const FVector V(H.X,H.Y,Data.Bed(H.X,H.Y)-.46);
                    if(S<0.) City.Quad(L,U,V,H,Steel);
                    else City.Quad(H,V,U,L,Steel);
                    const FVector In=R*(-.76*S)+Up(.035);
                    City.Stripe(L+In,H+In,1.22,J%2?Dye:White);
                    City.Stripe(L+In-R*S,H+In-R*S,.18,Dye,EMat::Lamp);
                    if((Launch&&T<.30)||(!Launch&&T>.92)) continue;
                    const FVector P=(L+H)*.5;
                    const double Z=P.Z-FlatZ+.55,Length=FVector::Dist2D(A,B)+.1;
                    Data.Wall(P+Up(.07-Z*.5),FVector(Length,.42,Z+.68),F,false);
                    City.Quad(L,H,H+Up(.46),L+Up(.46),J%4?Ink:Dye);
                }
                if(Launch&&J%7==0&&J<N-2)
                {
                    const FVector EndP=B+Up(.06);
                    for(double S:{-1.,1.})
                        City.Stripe(A+R*(4.7*S)+Up(.06),EndP,.58,Dye);
                }
                if(!Launch&&J%5==0) City.Stripe(A+Up(.026),B+Up(.026),.19,White);
                A=B;
            }
            const FVector P=Center(Launch?End:Start);
            City.Solid(P-Up(6.86),FVector(.39,2.*HalfSpan,12.59),Steel,EMat::Metal,F,false);
            City.Box(P-Up(.67),FVector(.42,2.*HalfSpan,.69),Dye,EMat::Lamp,F);
        };
        Span(0.,TakeOff,56,11.,true);
        Span(TouchDown,Coast,45,16.8,false);
        // The south run-in hangs over the sea with a broad turning apron.
        // Drivers can approach from the pump station beneath the viaduct.
        const double StartLength=Reverse?138.:80.;
        const FVector P=Center(0.)-F*(StartLength*.5);
        City.Slab(P-Up(.12),FVector(StartLength,40.,.24),Tar,EMat::Road);
        City.Slab(Center(Coast)+F*38.-Up(.12),FVector(76.,36.,.24),Tar,EMat::Road);
        if(!Reverse) GridStrip();
        if(Reverse)
        {
            City.Solid(Begin-F*137.8+Up(.54),FVector(.57,40.,1.36),Ink,EMat::Matte,F,false);
            for(double S:{-1.,1.})
            {
                const FVector Edge=P+R*(19.8*S);
                City.Solid(Edge-F*17.+Up(.54),FVector(104.,.45,1.31),Steel,EMat::Metal,F,false);
                City.Box(Edge-F*17.+Up(1.),FVector(104.,.51,.21),Dye,EMat::Lamp,F);
                for(double D:{8.,54.,98.,132.})
                {
                    const FVector Root=Begin-F*D+R*(S*14.1);
                    const double H=Root.Z-Data.Bed(Root.X,Root.Y);
                    City.Solid(Root-Up(H*.5+.64),FVector(4.,4.,H),Steel,EMat::Metal,F,false);
                }
            }
        }
        // Keep the approach number visible from the beltway and from
        // inside a low cockpit. The aperture stays clear up to eight metres.
        const FVector Start=Center(35.);
        City.Paint(Center(7.)+Up(.071),F,TEXT("185"),4.27,White);
        City.Board(Start+Up(9.37),-F,23.5,3.07,TEXT("185  KPH"),Ink,Dye);
        for(double S:{-1.,1.})
        {
            const FVector Post=Start+R*(S*11.74);
            City.Solid(Post+Up(4.59),FVector(.58,.57,10.63),Steel,EMat::Metal,F,false);
            City.Box(Post+Up(6.38),FVector(.68,.66,1.39),Dye,EMat::Lamp);
            const FVector Light=Center(TakeOff)+R*(S*10.7);
            City.Pole(Light,Light+Up(3.74),.16,.14,Ink,6);
            City.Pole(Light+Up(3.74),Light+Up(5.39),.16,.14,Dye,6,EMat::Lamp);
            const FVector Flag=Center(TouchDown)+R*(S*16.34);
            City.Pole(Flag,Flag+Up(7.86),.167,.118,Ink,6);
            City.Box(Flag+Up(5.34),FVector(.41,1.45,5.47),Dye,EMat::Lamp,F);
            City.Box(Flag+Up(6.73),FVector(.51,1.56,.94),Ink,EMat::Matte,F);
            for(double M:{238.,262.,286.,310.})
            {
                const FVector A=Center(M)+R*(S*12.94)+Up(.094);
                City.Stripe(A,A-R*(S*4.19),.39,White);
            }
            City.Box(Center(TouchDown)-Up(2.01)+R*(S*6.1),FVector(.58,11.2,.48),White,EMat::Lamp,F);
        }
        if(Reverse)
        {
            // Wide, level return from the shore to the offshore runway.
            const FVector A(2962.,1704.,FlatZ),B(3058.,1704.,FlatZ);
            const FVector C(3058.,1730.,FlatZ),D(3030.,1730.,FlatZ);
            const FVector E(3000.,1722.,FlatZ),G(2962.,1722.,FlatZ);
            City.Quad(A,B,C,D,Tar,EMat::Road);
            City.Quad(A,D,E,G,Tar,EMat::Road);
            Data.Floor(A,B,C,D);
            Data.Floor(A,D,E,G);
            City.Solid(B-South*.03-East*47.+Up(.52),FVector(91.,.39,1.18),Steel,EMat::Metal,East,false);
            City.Solid(B+South*13.+Up(.52),FVector(.4,26.,1.19),Steel,EMat::Metal,East,false);
            City.Paint(FVector(2998.,1713.,4.091),East,TEXT("JUMP"),3.18,Safety);
        }
    }

    void Gates()
    {
        for(double Y:{723.,948.,1270.,1570.,1902.})
        {
            int32 I=1;
            while(I<Line.Num()-1&&Line[I].Y<Y) ++I;
            const FVector P=Line[I],R=Side[I],F=-Right(R);
            const FColor Color=Y>1850.?Blue:Orange;
            const FVector Top=P+Up(13.54);
            for(double S:{-1.,1.})
            {
                const FVector Foot=P+R*(S*35.26);
                const double Height=Heights[I];
                City.Solid(Foot+Up(Height*.5+6.75),FVector(2.69,2.64,14.11-Height),Steel,EMat::Matte,F,false);
                City.Box(Foot+Up(13.16),FVector(4.21,3.61,2.42),Color,EMat::Matte,F);
                for(int32 J=0;J<5;++J)
                {
                    const FVector A=Top+R*(S*7.*J),B=A+R*(S*7.);
                    City.Pole(A-Up(.65),B+Up(1.78),.11,.11,Ivory,4);
                    City.Pole(A+Up(1.78),B-Up(.65),.11,.11,Ivory,4);
                }
            }
            City.Solid(Top-Up(.69),FVector(73.,1.58,.71),Steel,EMat::Metal,R,false);
            City.Solid(Top+Up(1.77),FVector(73.,1.58,.47),Color,EMat::Matte,R,false);
            const TCHAR* Name=Y<800.?TEXT("SPILLWAY"):Y>1850.?TEXT("OPEN WATER"):TEXT("EASTPORT");
            City.Board(Top-F*.99+Up(.51),-F,24.,3.12,Name,Ink,White);
            City.Board(Top+F*.99+Up(.51),F,24.,3.12,TEXT("QUAY"),Ink,Teal);
            City.Box(Top-Up(1.22),FVector(26.,.83,.16),Teal,EMat::Lamp,R,true);
            if(City.Owner) Data.StreetLight(Top-Up(1.44),Teal,437.f,24.f);
        }
        for(double S:{-1.,1.})
            for(int32 I=0;I<6;++I)
            {
                const FVector P(2744.+S*(22.+3.*I),2050.+31.*I,0.);
                City.Pole(P-Up(.51),P+Up(.83),.92,.62,Orange,8);
                City.Pole(P+Up(.83),P+Up(1.36),.62,.21,White,8);
                City.Box(P+Up(1.47),FVector(.41,.41,.28),Teal,EMat::Lamp);
            }
    }
};
}

void FCity::CutSpillway()
{
    FSpillway(*this).Cut();
}

void FCity::Spillway()
{
    FSpillway Works(*this);
    Works.Profile();
    Works.Chute();
    Works.Viaduct();
    Works.Gates();
    Works.Leap(false);
    Works.Leap(true);
    BuildPumpworks(*this);
}
}
