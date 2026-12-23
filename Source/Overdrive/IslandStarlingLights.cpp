#include "IslandStarlingPrivate.h"

namespace OD::Aurora::Starling
{
void FVenue::Lighting()
{
    using T=FStarling;
    const TArray<FVector>& P=City.Map.Roads[T::GP];
    TArray<double> S;
    S.Add(0.);
    for(int32 I=1;I<P.Num();++I)
    {
        const double Next=S.Last()+FVector::Dist(P[I-1],P[I]);
        S.Add(Next);
    }
    const auto IndexAt=[&](double D)
    {
        int32 L=0,H=P.Num()-1;
        while(L<H)
        {
            const int32 K=(L+H)/2;
            if(S[K]<D) L=K+1;
            else H=K;
        }
        return FMath::Clamp(L,1,P.Num()-2);
    };
    const auto Direction=[&](int32 I) { return (P[I+1]-P[I-1]).GetSafeNormal2D(); };
    const auto TrackEdge=[&](int32 I,double Offset)
    {
        return P[I]+(Right(Direction(I))+Up(Bank(P,I)))*Offset;
    };
    const FColor Ice=RGB(0xDFEFFF),Amber=RGB(0xFFB638),Gold=RGB(0xFF861E),Frame=RGB(0x182738);
    struct FTurn { double Apex,Side; const TCHAR* Number; };
    constexpr FTurn Turns[]={
        {372.,1.,TEXT("01")},{633.,-1.,TEXT("02")},{1020.,1.,TEXT("03")},
        {1354.,-1.,TEXT("04")},{1587.,1.,TEXT("05")},{2133.,1.,TEXT("06")},
        {2357.,1.,TEXT("07")},{2588.,-1.,TEXT("08")},{2947.,1.,TEXT("09")},
        {3212.,1.,TEXT("10")},{3665.,1.,TEXT("11")}
    };
    for(const FTurn& Turn:Turns)
    {
        const double Side=Turn.Side;
        const int32 I=IndexAt(Turn.Apex);
        const FVector F=Direction(I),R=Right(F);
        const FVector Anchor=TrackEdge(I,Side*20.78);
        const FVector Out=(-F*.76-R*(Side*.65)).GetSafeNormal2D();
        City.Pole(Anchor-Up(.24),Anchor+Up(6.75),.23,.15,Silver);
        City.Board(Anchor+Up(5.14),Out,5.57,3.28,Turn.Number,Blue,White);
        City.Box(Anchor+Up(6.84),FVector(.47,.47,.33),Amber,EMat::Lamp);
        // Each panel faces the approaching driver on the outside of the
        // turn. Marker distances are measured along the circuit.
        const TCHAR* Text[]={TEXT("150"),TEXT("100"),TEXT("50")};
        for(int32 K=0;K<3;++K)
        {
            const int32 J=IndexAt(Turn.Apex-150.+50.*K);
            const FVector Base=TrackEdge(J,-Side*18.82),Axis=Direction(J);
            const FColor InkColor=K==2?Lemon:Ice;
            City.Pole(Base,Base+Up(4.31),.132,.11,Silver,5);
            City.Board(Base+Up(3.34),-Axis,4.58,2.54,Text[K],Frame,InkColor);
            const FVector Toe=TrackEdge(J,-Side*13.86);
            for(int32 Mark=0;Mark<3-K;++Mark)
            {
                const FVector A=Toe+Axis*(.91*Mark)+Up(.146);
                City.Stripe(A,A-Axis*.29-Right(Axis)*(Side*2.64),.36,InkColor,EMat::Lamp);
            }
        }
        for(int32 K=-3;K<=3;++K)
        {
            const int32 J=IndexAt(Turn.Apex+K*9.83);
            const FVector Axis=Direction(J),Left=Right(Axis)*Side;
            const FVector View=(-Axis*.671+Left*.742).GetSafeNormal2D(),U=-Right(View)*Side;
            const FVector Base=TrackEdge(J,-Side*19.87);
            City.Box(Base+Up(2.36),FVector(.21,3.81,2.45),Frame,EMat::Matte,View);
            const FVector Tip=Base+View*.135+Up(2.36)+U*.865;
            const FVector Tail=Tip-U*1.68;
            for(double D:{-1.,1.})
                City.Quad(Tip,Tip-U*.73,Tail+Up(.96*D),Tail+U*.73+Up(.96*D),Amber,EMat::Lamp);
        }
        for(int32 K=-5;K<=5;++K)
        {
            const int32 J=IndexAt(Turn.Apex+K*5.);
            const FVector Base=TrackEdge(J,Side*12.41)+Up(.125);
            City.Box(Base,FVector(2.77,.33,.083),K%3?Amber:Gold,EMat::Lamp,Direction(J));
        }
    }
    // Alternating booms wash the asphalt while leaving at least 12 m
    // of headroom. Lights share the same nine scene slots as city lamps.
    const int32 Posts=124;
    for(int32 K=0;K<Posts;++K)
    {
        const double Dist=(K+.37)*T::Length/Posts;
        const int32 I=IndexAt(Dist);
        const FVector F=Direction(I),R=Right(F);
        const bool Main=Dist>T::On-43.&&Dist<T::Off+43.;
        const bool Fork=FMath::Abs(Dist-1791.)<42.;
        const double Side=Main?-1.:Fork?1.:(K%2?1.:-1.);
        if(Dist<39.||Dist>T::Length-39.) continue;
        const FVector Base=TrackEdge(I,21.12*Side);
        const FVector Root=Base+Up(17.5),Tip=Root-R*(Side*9.14)+Up(1.58);
        City.Pole(Base-Up(5.),Root+Up(.9),.41,.174,Slate,7,EMat::Metal);
        City.Pole(Root,Tip,.187,.151,Silver,5,EMat::Metal);
        City.Pole(Root-Up(2.91),FMath::Lerp(Root,Tip,.74),.116,.116,Slate,4);
        City.Box(Tip,FVector(4.65,1.44,.52),Navy,EMat::Metal,F,true);
        City.Box(Tip-Up(.293),FVector(4.42,1.38,.19),Ice,EMat::Lamp,F,true);
        City.Box(Root+Up(.91),FVector(.34,.34,.48),Red,EMat::Lamp);
        City.Box(Base+Up(4.86),FVector(.41,.49,3.61),K%3?Blue:Cyan,EMat::Lamp,F);
        if(City.Owner) Land.StreetLight(Tip-Up(.61)-R*(Side*3.61),K%4?Ice:Cream,3890.f,49.f);
    }
    for(int32 I=2;I<P.Num()-2;I+=3)
        for(double Side:{-1.,1.})
        {
            if(Side>0.&&S[I]>T::On-5.&&S[I]<T::Off+5.) continue;
            if(Side<0.&&FMath::Abs(S[I]-1791.)<23.) continue;
            const FVector Base=TrackEdge(I,Side*20.34);
            City.Box(Base+Up(.93),FVector(1.8,.29,.12),I%4?Ice:Cyan,EMat::Lamp,Direction(I));
        }
}
}
