#include "IslandPrivate.h"

namespace OD::Aurora
{
namespace
{
struct FPierMeet
{
    FCity& City;
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Porcelain=RGB(0xF6EEE0),Ink=RGB(0x151C32),Steel=RGB(0x3A5167),Alloy=RGB(0xB3C9D5);
    const FColor Magenta=RGB(0xFF4589),Citrus=RGB(0xFFD040),Aqua=RGB(0x3DFCE3),Cloud=RGB(0xBEE8F1);
    const FColor Violet=RGB(0x6A3879),Marine=RGB(0x155566),Glass=RGB(0x235072);
    static constexpr double SurfaceZ=4.055;
    explicit FPierMeet(FCity& In):City(In){}

    void Truss(FVector A,FVector B,FVector Cross,int32 Count)
    {
        City.Pole(A+Cross,B+Cross,.092,.092,Alloy,6,EMat::Metal);
        City.Pole(A-Cross,B-Cross,.092,.092,Alloy,6,EMat::Metal);
        for(int32 J=0;J<Count;++J)
        {
            const FVector C=FMath::Lerp(A,B,J/double(Count));
            const FVector D=FMath::Lerp(A,B,(J+1.)/Count);
            const FVector Side=J%2?Cross:-Cross;
            City.Pole(C+Side,D-Side,.052,.052,Steel,5,EMat::Metal);
        }
    }

    void SoundStage()
    {
        const FVector C(160.,-1211.86,SurfaceZ);
        // The drum deck is a usable observation platform overlooking the pier.
        City.Solid(C+Up(.69),FVector(29.6,10.72,1.38),Ink);
        for(int32 I=0;I<8;++I)
        {
            const double H=(I+1)*.1725;
            const FVector Step=C+South*(5.63+.54*(7-I));
            City.Solid(Step+Up(H*.5),FVector(12.46,.54,H),Steel);
            City.Box(Step+Up(H+.009)+South*.17,FVector(12.41,.092,.018),I%2?Cloud:Citrus,EMat::Lamp);
        }
        for(double S:{-1.,1.})
        {
            const FVector Anchor=C+East*(S*13.66);
            for(double Y:{-4.31,4.31})
            {
                const FVector Point=Anchor+South*Y;
                Truss(Point,Point+Up(11.22),East*.37,11);
                City.D.Wall(Point+Up(5.66),FVector(.84,.48,11.32),East,false);
                City.Box(Point+Up(1.94),FVector(1.43,1.21,1.14),Violet);
            }
            const FVector Speaker=Anchor-East*(S*2.42)+South*2.32;
            City.Solid(Speaker+Up(4.11),FVector(3.44,2.81,5.46),Ink);
            for(int32 J=0;J<3;++J)
            {
                const FVector Driver=Speaker+Up(2.37+1.75*J)+South*1.41;
                City.Pole(Driver,Driver+South*.17,.86,.73,J%2?Aqua:Magenta,14,EMat::Lamp);
                City.Pole(Driver+South*.18,Driver+South*.38,.69,.23,Steel,14);
                City.Pole(Driver+South*.38,Driver+South*.48,.23,.03,Ink,12);
            }
            City.Box(C+East*(S*10.54)+South*5.46+Up(.82),FVector(8.34,.26,.24),S>0.?Magenta:Aqua,EMat::Lamp);
            City.Board(C+East*(S*10.54)+South*5.58+Up(.44),South,7.55,.76,
                       S>0.?TEXT("AFTER DARK"):TEXT("PEARL FM"),Ink,Cloud);
        }
        Truss(C-East*13.72+South*4.3+Up(11.27),C+East*13.72+South*4.3+Up(11.27),Up(.3),24);
        const FVector Canopy=C+Up(11.82);
        City.Box(Canopy,FVector(29.81,11.22,.57),Violet,EMat::Matte,East,true);
        City.Box(Canopy+South*5.61,FVector(29.8,.19,.29),Aqua,EMat::Lamp);
        City.D.Wall(Canopy,FVector(29.81,11.22,.57));
        City.Solid(C-South*4.52+Up(6.34),FVector(26.9,.67,10.),Ink);
        const FVector Screen=C-South*4.14+Up(7.19);
        // A sunset grid and record label are visible through the wheel spokes.
        for(int32 J=0;J<11;++J)
        {
            const double Y=J*.526-2.63;
            const double Span=FMath::Sqrt(3.08*3.08-Y*Y);
            const FVector Center=Screen+Up(Y);
            City.Box(Center,FVector(Span*2.,.13,.39),Mix(Magenta,Citrus,J*.1),EMat::Lamp);
        }
        for(int32 K=-21;K<=21;++K)
        {
            if(FMath::Abs(K)<=5) continue;
            const double H=1.3+3.6*FMath::Square(FMath::Sin(.56*K+1.34));
            const FVector Column=Screen+East*(K*.58)-Up(3.7);
            City.Box(Column+Up(H*.5),FVector(.31,.11,H),K%3?Violet:Marine,EMat::Lamp);
            City.Box(Column+Up(H+.33),FVector(.32,.11,.31),K%3?Magenta:Aqua,EMat::Lamp);
        }
        City.Solid(C+Up(2.09),FVector(9.14,2.17,1.42),Glass,EMat::Glass);
        City.Text(C+Up(2.07)+South*1.12,South,TEXT("PEARL FM"),.76,Cloud);
        for(double S:{-1.,1.})
        {
            const FVector Deck=C+East*(S*2.21)+Up(2.82);
            City.Pole(Deck,Deck+Up(.078),.78,.77,Ink,20);
            City.Ring(Deck+Up(.092),.57,.076,Aqua,18);
            City.Ring(Deck+Up(.099),.01,.21,Magenta,12);
        }
        for(int32 J=-4;J<=4;++J)
        {
            const FVector A=C+East*(J*2.85)+South*4.28+Up(10.99);
            City.Pole(A,A+South*.46-Up(.82),.32,.44,Ink,7);
            City.Pole(A+South*.46-Up(.82),A+South*.52-Up(.91),.39,.36,J%2?Aqua:Magenta,8,EMat::Lamp);
        }
        if(City.Owner) City.D.StreetLight(C+Up(10.6)+South*2.,Magenta,680.f,24.f);
    }

    void Booth(int32 I)
    {
        const bool West=I<5;
        const FVector Slot=FCarMeet::Slot(I);
        const FVector Out=West?East:-East,Across=-Right(Out);
        const FVector Base=Slot-Out*17.69;
        const FColor Hue=West?Aqua:Magenta,Team=West?Marine:Violet;
        const FString Marker=FString::Printf(TEXT("%02d"),I+1);
        static const TCHAR* Labels[]={TEXT("DRIVE"),TEXT("RALLY"),TEXT("SHIFT"),TEXT("BOOST"),TEXT("NITRO"),
                                      TEXT("COAST"),TEXT("CREW"),TEXT("ARCO"),TEXT("VEGA"),TEXT("LINE")};
        City.Solid(Base+Up(.13),FVector(10.76,5.68,.26),Ink,EMat::Matte,Across);
        City.Solid(Base-Out*2.68+Up(2.54),FVector(10.68,.37,4.82),Team,EMat::Matte,Across);
        City.Box(Base-Out*2.46+Up(2.51),FVector(9.9,.09,3.76),Ink,EMat::Matte,Across);
        City.Text(Base-Out*2.37+Up(2.57),Out,*Marker,2.78,Hue);
        const FVector Peak=Base+Up(7.34);
        const auto Corner=[&](int32 K)
        {
            return Base+Across*((K==0||K==3)?-5.54:5.54)+Out*(K<2?-3.19:5.93)+Up(5.18);
        };
        for(int32 K=0;K<4;++K)
        {
            const FVector A=Corner(K),B=Corner((K+1)%4);
            City.Tri(A,B,Peak,K%2?Team:Porcelain);
            City.Tri(A-Up(.056),Peak-Up(.056),B-Up(.056),K%2?Team:Porcelain);
            City.Pole(A,B,.11,.11,Steel,5);
            City.Pole(A,Peak,.09,.08,Alloy,5,EMat::Metal);
            City.Pole(A-Up(5.18),A,.092,.083,Steel,6);
            City.D.Wall(A-Up(2.59),FVector(.24,.24,5.18),Across,false);
            City.Pole(A-Up(1.06),A-Up(.21),.125,.125,Hue,5,EMat::Lamp);
        }
        const FVector Front=Base+Out*5.96;
        City.Board(Front+Up(4.91),Out,11.26,1.26,*FString::Printf(TEXT("%s / %s"),*Marker,Labels[I]),Ink,Hue);
        City.Solid(Base+Out*1.79+Up(.84),FVector(7.56,1.09,1.16),Team,EMat::Matte,Across);
        City.Box(Base+Out*1.79+Up(1.48),FVector(7.84,1.21,.12),Porcelain,EMat::Matte,Across);
        City.Box(Base+Out*2.37+Up(1.18),FVector(7.52,.064,.072),Hue,EMat::Lamp,Across);
        City.Detail=2;
        for(double S:{-1.,1.})
        {
            const FVector Rack=Base+Out*1.78+Across*(S*2.34)+Up(1.54);
            for(int32 J=-2;J<=2;++J)
            {
                const FVector A=Rack+Across*(J*.46);
                City.Pole(A,A+Up(.34),.157,.158,J%2?Team:Ink,8);
                City.Pole(A+Up(.22),A+Up(.31),.163,.163,J%2?Hue:Citrus,8);
                City.Pole(A+Up(.34),A+Up(.42),.09,.076,Steel,6);
            }
        }
        City.Detail=0;
        if(City.Owner)
        {
            City.D.StreetLight(Front+Up(4.38),RGB(0xFFD599),330.f,16.f);
            City.D.StreetLight(Base+Out*.49+Up(4.71),RGB(0xFFBB6B),216.f,12.f);
            City.D.StreetLight(Slot+Up(6.87),Mix(Hue,Porcelain,.67),246.f,14.f);
        }
    }

    void Display(int32 I)
    {
        const FVector C=FCarMeet::Slot(I)+Up(.026);
        const FVector F=Az(FMath::DegreesToRadians(double(FCarMeet::Yaw(I))));
        const FVector R=Right(F);
        const FColor Team=I<5?Marine:Violet,Hue=I<5?Aqua:Magenta;
        const auto Deck=[&](FVector Center,double Length,double Width,FColor Tint)
        {
            const FVector U=F*Length*.5,V=R*Width*.5;
            City.Quad(Center-U-V,Center+U-V,Center+U+V,Center-U+V,Tint,EMat::Road);
        };
        // These are flush resin inlays. The contact surface remains level for
        // the widest cars, and visitors can walk all the way around them.
        Deck(C,11.63,7.49,Team);
        Deck(C+Up(.013),10.19,6.78,Ink);
        for(double S:{-1.,1.})
        {
            const FVector A=C+Up(.029)+R*(S*3.17);
            City.Stripe(A-F*4.92,A+F*4.92,.096,Hue,EMat::Lamp);
            City.Stripe(A+F*4.92,A+F*4.92-R*(S*2.26),.096,Hue,EMat::Lamp);
            City.Stripe(A-F*4.92,A-F*4.92-R*(S*2.26),.096,Hue,EMat::Lamp);
            for(int32 K=0;K<3;++K)
            {
                const FVector P=C+Up(.032)+F*(S*(3.58+K*.41));
                City.Stripe(P-R*.88,P,.137,Hue);
                City.Stripe(P+R*.88,P,.137,Hue);
            }
        }
        const FVector Step=FCarMeet::WalkUp(I)+Up(.069);
        City.Ring(Step,.628,.055,Citrus,24,EMat::Lamp);
        City.Ring(Step,.497,.022,Porcelain,24);
        City.Paint(C+F*7.66+Up(.016),-F,*FString::Printf(TEXT("%02d"),I+1),2.04,Porcelain);
        City.Paint(C-F*7.35+Up(.016),F,TEXT("PEARL"),1.11,Porcelain);
        for(double S:{-1.,1.})
        {
            const FVector Point=C+South*(S*5.81);
            City.Stripe(Point-East*8.55,Point+East*8.55,.108,Team);
        }
    }

    void Avenue()
    {
        for(double S:{-1.,1.})
        {
            const FVector Foot(160.+S*15.86,-1143.,SurfaceZ);
            Truss(Foot,Foot+Up(12.09),South*.46,12);
            City.Solid(Foot+Up(1.41),FVector(1.31,1.54,2.82),Ink);
            City.D.Wall(Foot+Up(5.8),FVector(.54,1.09,11.6),East,false);
            City.Box(Foot+Up(1.81),FVector(1.42,1.65,.43),S<0.?Aqua:Magenta,EMat::Lamp);
            const FVector End(160.+S*36.39,-1136.07,SurfaceZ);
            City.Solid(End+Up(.43),FVector(41.08,.48,.86),Steel);
            City.Box(End+Up(.88),FVector(41.2,.53,.15),S<0.?Aqua:Magenta,EMat::Lamp);
            for(int32 J=-2;J<=2;++J)
            {
                const FVector P=End+East*(J*8.12);
                City.Box(P+Up(.46),FVector(.43,.66,.92),Alloy);
            }
            // A line of staggered pennants and bollards leads back to the
            // highway. Keep the entire existing central lane clear for starts.
            for(int32 K=0;K<9;++K)
            {
                const FVector P(160.+S*14.34,-882.-K*29.6,SurfaceZ);
                const FColor Team=S>0.?Magenta:Aqua;
                City.Pole(P,P+Up(8.31),.112,.092,Steel,6,EMat::Metal);
                City.Pole(P+Up(8.28),P+Up(8.68),.16,.15,Team,6,EMat::Lamp);
                const FVector Edge=P-East*(S*1.29)+Up(6.);
                City.Box(Edge,FVector(2.36,.11,4.13),S>0.?Violet:Marine);
                City.Box(Edge+Up(1.91),FVector(2.42,.14,.21),Team,EMat::Lamp);
                for(double Dir:{-1.,1.})
                {
                    const FVector Banner=Edge+South*(Dir*.089);
                    City.Text(Banner+Up(.44),South*Dir,TEXT("P"),1.33,Team);
                    City.Text(Banner-Up(1.17),South*Dir,TEXT("MEET"),.37,Porcelain);
                }
                if(K%2==0&&City.Owner) City.D.StreetLight(P-East*(S*1.68)+Up(8.11),Cloud,549.f,23.f);
            }
            for(int32 K=0;K<32;++K)
            {
                const FVector P(160.+S*11.81,-871.-K*8.28,SurfaceZ+.033);
                City.Stripe(P,P-South*5.32,.25,K%2?Porcelain:(S>0.?Magenta:Aqua));
            }
            const FVector LaneEdge(160.+S*11.88,-1145.,SurfaceZ+.034);
            City.Stripe(LaneEdge,LaneEdge-South*26.,.24,Porcelain);
        }
        const FVector Hub(160.,-1143.,SurfaceZ+11.42);
        Truss(Hub-East*15.86,Hub+East*15.86,Up(.58),36);
        City.Board(Hub+South*.74,South,31.83,3.68,TEXT("PEARL   /   CAR MEET"),Ink,Aqua);
        City.Board(Hub-South*.74,-South,31.83,3.68,TEXT("A1   /   CRUISE"),Ink,Citrus);
        City.D.Wall(Hub,FVector(31.76,1.8,3.67),East,false);
        for(double S:{-1.,1.})
        {
            const FVector A=Hub+East*(S*10.);
            City.Pole(A-Up(1.14),A-Up(2.14),.33,.51,Steel,8);
            City.Pole(A-Up(2.14),A-Up(2.24),.47,.46,Cloud,8,EMat::Lamp);
            if(City.Owner) City.D.StreetLight(A-Up(2.29),Cloud,697.f,25.f);
        }
        City.Paint(FVector(160.,-1121.,SurfaceZ+.029),-South,TEXT("PEARL"),3.48,Porcelain);
        City.Paint(FVector(160.,-885.,SurfaceZ+.029),South,TEXT("EXIT"),3.81,Porcelain);
        for(int32 I=0;I<16;++I)
            for(int32 J=0;J<2;++J)
            {
                const FVector P(160.+(I-7.5)*1.33,-1143.+(J-.5)*1.33,SurfaceZ+.03);
                City.Stripe(P-East*.665,P+East*.665,1.33,(I+J)%2?Ink:Porcelain);
            }
    }
};
}

void FCity::CarMeet()
{
    // #93 is a map and GPS centreline only. Its driving surface and rails
    // were built with the pier and the southern beach promenade.
    TArray<FVector> Spine;
    for(int32 I=0;I<=62;++I)
    {
        const double Y=FMath::Lerp(-800.,-1171.,I/62.);
        Spine.Add(FVector(160.,Y,Y> -806.?4.:Y> -1135.5?4.05:4.055));
    }
    Map.Roads.Add(MoveTemp(Spine));
    Map.RoadWidths.Add(26.f);
    FPierMeet Meet(*this);
    Meet.Avenue();
    Meet.SoundStage();
    for(int32 I=0;I<FCarMeet::Count;++I)
    {
        Meet.Booth(I);
        Meet.Display(I);
    }
}
}
