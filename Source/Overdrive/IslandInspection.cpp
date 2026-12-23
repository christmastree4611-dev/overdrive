#include "IslandPrivate.h"

namespace OD
{
using namespace Aurora;

// Both faces of the weighbridge use one section. Only its colours change
// when a vehicle enters or leaves the calibrated section of the deck.
void FIsland::Weigh(FVector VehiclePos,float MassKg)
{
    if(!Data) return;
    FBalance& Balance=Data->Balance;
    if(!Balance.Screen.IsValid()) return;
    const bool OnPlate=FMath::Abs(VehiclePos.X-1018.)<5.52 && FMath::Abs(VehiclePos.Y+135.)<16. &&
                       FMath::Abs(VehiclePos.Z-5.32)<1.52;
    const int32 Mass=OnPlate?FMath::Clamp(FMath::RoundToInt(MassKg),0,99999):0;
    if(Balance.Shown==Mass) return;
    Balance.Shown=Mass;
    Balance.PaintDigits(Mass,Mass,10000);
}

// Seven-segment digits share one section. The weighbridge repeats a value on
// both faces, Vector shows two distances and Crosswind has three speed rows.
void Aurora::FBalance::PaintDigits(int32 First,int32 Second,int32 HighestPower,int32 Third)
{
    if(!Screen.IsValid()) return;
    constexpr uint8 Digits[]={0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};
    const FColor Bright=FLinearColor::FromSRGBColor(RGB(0x69FFE2)).ToFColor(false);
    const FColor Off=FLinearColor::FromSRGBColor(RGB(0x12212B)).ToFColor(false);
    const auto* Section=Screen->GetProcMeshSection(0);
    if(!Section) return;
    if(Positions.IsEmpty())
        for(const auto& Vertex:Section->ProcVertexBuffer) Positions.Add(Vertex.Position);
    TArray<FColor> Colors;
    Colors.Reserve(Positions.Num());
    for(int32 Value:{First,Second,Third})
    {
        if(Value<0) continue;
        for(int32 Power=HighestPower;Power>=1;Power/=10)
        {
            const int32 Unit=Value/Power;
            const int32 Code=Unit||Power==1?Digits[Unit%10]:0;
            for(int32 K=0;K<7;++K)
                for(int32 V=0;V<4;++V)
                    Colors.Add((Code&(1<<K))?Bright:Off);
        }
    }
    if(Colors.Num()==Positions.Num()) Screen->UpdateMeshSection(0,Positions,{},{},Colors,{});
}
}

namespace OD::Aurora
{
void FCity::Inspection()
{
    const FVector C(1018.,-135.,5.32),East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Silver=RGB(0x98A5AB),Steel=RGB(0x465365),Gold=RGB(0xFFB329),Green=RGB(0x62FFD9);
    const FColor Coal=RGB(0x1A2A39),White=RGB(0xE4EBE4),Teal=RGB(0x1D7587);
    Slab(FVector(1018.,-135.,3.98),FVector(88.,174.,.14),Steel,EMat::Road);
    Slab(C-Up(.68),FVector(12.,36.,1.36),Silver,EMat::Metal);
    for(double S:{-1.,1.})
    {
        const FVector P=C+South*(18.*S),Q=C+South*(34.*S)-Up(1.24),W=East*6.;
        Quad(P-W,P+W,Q+W,Q-W,Silver,EMat::Metal);
        D.Floor(P-W,P+W,Q+W,Q-W);
        for(double K:{-1.,1.})
        {
            Tri(P+W*K,Q+W*K,P+W*K-Up(1.28),Steel);
            const FVector Offset=East*(K*5.78)+Up(.024);
            Stripe(P+Offset,Q+Offset,.35,Gold);
            Stripe(P+Offset,C+Offset,.35,Gold);
            Stripe(C+East*(K*.95)+Up(.03),P+East*(K*.95)+Up(.03),.54,Steel);
        }
        for(int32 I=-2;I<=2;++I)
            if(I!=0) Stripe(P+East*(I*1.31)+Up(.032),Q+East*(I*1.31)+Up(.032),.34,Steel);
        const FVector Gate(1018.,-135.+28.*S,4.05),Out=-South*S,Across=-Right(Out);
        const FVector Screen=Gate+Up(10.25);
        for(double K:{-1.,1.})
        {
            const FVector Root=Gate+East*(K*8.);
            Solid(Root+Up(5.17),FVector(.66,.78,10.41),Coal);
            Box(Root+Up(2.82),FVector(.74,.82,1.83),Gold);
            Loose(Root-South*(S*2.1),EProp::Drum);
        }
        Solid(Screen,FVector(16.92,.49,3.54),Coal);
        Box(Screen+Up(1.86),FVector(16.99,.58,.22),Teal);
        Box(Screen-Up(1.86),FVector(16.99,.58,.22),Green,EMat::Lamp);
        Text(Screen+Across*5.51+Out*.26,Out,TEXT("KG"),1.58,Green);
        Text(Screen-Out*.26,-Out,TEXT("WEIGH IN"),1.65,White);
        Detail=9;
        PropKey=0;
        for(int32 I=0;I<5;++I)
        {
            const FVector Digit=Screen+Out*.29+Across*(1.96*(I-2)-1.43);
            constexpr double DX[]={0.,.69,.69,0.,-.69,-.69,0.};
            constexpr double DZ[]={1.24,.62,-.62,-1.24,-.62,.62,0.};
            for(int32 K=0;K<7;++K)
            {
                const bool FlatSegment=K==0||K==3||K==6;
                const FVector Mid=Digit+Across*DX[K]+Up(DZ[K]);
                const FVector U=Across*(FlatSegment?.62:.103),V=Up(FlatSegment?.106:.51);
                Quad(Mid-U-V,Mid-U+V,Mid+U+V,Mid+U-V,Coal,EMat::Lamp);
            }
        }
        Detail=0;
        Paint(Gate+South*(S*22.)+Up(.03),-South*S,TEXT("SCALE"),3.92,White);
    }
    const FVector Booth(998.,-135.,4.05);
    Solid(Booth+Up(2.15),FVector(12.,21.,4.3),Silver);
    Solid(Booth+Up(5.91),FVector(12.12,21.46,3.21),RGB(0x225C7D),EMat::Glass);
    Box(Booth+Up(7.81),FVector(15.,24.,.71),Coal,EMat::Matte,East,true);
    Box(Booth+Up(7.47),FVector(15.1,24.1,.21),Green,EMat::Lamp);
    Board(Booth+East*6.2+Up(2.46),East,19.55,2.41,TEXT("VECTOR  /  TECH"),Teal,White);
    for(int32 I=-3;I<=3;++I)
    {
        const FVector Q(1043.,-135.+I*8.,4.08);
        Stripe(Q-East*8.,Q+East*8.,.21,White);
        if(I>-3) Paint(Q-South*4.,-East,*FString::Printf(TEXT("0%d"),I+3),1.6,White);
    }
}
}
