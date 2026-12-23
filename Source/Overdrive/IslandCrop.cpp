#include "IslandPrivate.h"
#include "IslandVale.h"

namespace OD
{
void FIsland::ResetHarvest(bool Active,bool Spraying)
{
    if(!Data) return;
    auto& Plot=Data->Field;
    Spraying=Active&&Spraying;
    for(auto& Row:Plot.Strips)
    {
        Row.Dirty|=Plot.Spraying!=Spraying||Row.Mask!=0;
        Row.Mask=0;
    }
    Plot.Active=Active;
    Plot.Spraying=Spraying;
    Plot.Score=0;
}

int32 FIsland::HarvestCount() const
{
    return Data?Data->Field.Score:0;
}

uint32 FIsland::HarvestMask(int32 Row) const
{
    return Data&&Row>=0&&Row<FHarvestField::Rows?Data->Field.Strips[Row].Mask:0u;
}

bool FIsland::HarvestDone(int32 Index) const
{
    return Index>=0&&Index<FHarvestField::Count&&
           (HarvestMask(Index/FHarvestField::Cols)&(1u<<(Index%FHarvestField::Cols)))!=0;
}

void FIsland::SetHarvestMask(int32 Row,uint32 Mask)
{
    if(!Data||Row<0||Row>=FHarvestField::Rows) return;
    auto& Plot=Data->Field;
    auto& Strip=Plot.Strips[Row];
    if(Strip.Mask==Mask) return;
    const uint32 Changed=Mask^Strip.Mask;
    for(uint32 Bit=1u;Bit;Bit<<=1u)
        if(Changed&Bit) Plot.Score+=(Mask&Bit)?1:-1;
    Strip.Mask=Mask;
    Strip.Dirty=true;
}

int32 FIsland::TreatField(FVector Center,float Radius)
{
    if(!Data||!Data->Field.Active||Radius<=0.f) return 0;
    using Crop=FHarvestField;
    const double X=Center.X-Crop::FirstX,Y=Center.Y-Crop::FirstY;
    if(X< -Radius||X>Crop::Length*Crop::Cols+Radius||Y< -Radius||Y>Crop::Rows*Crop::Width+Radius) return 0;
    const int32 Low=FMath::Max(0,FMath::FloorToInt((X-Radius)/Crop::Length));
    const int32 High=FMath::Min(Crop::Cols-1,FMath::FloorToInt((X+Radius)/Crop::Length));
    const int32 First=FMath::Max(0,FMath::FloorToInt((Y-Radius)/Crop::Width));
    const int32 Last=FMath::Min(Crop::Rows-1,FMath::FloorToInt((Y+Radius)/Crop::Width));
    const int32 Old=HarvestCount();
    for(int32 R=First;R<=Last;++R)
    {
        uint32 Mask=HarvestMask(R);
        for(int32 C=Low;C<=High;++C)
        {
            const uint32 Bit=1u<<C;
            if((Mask&Bit)==0&&FVector::DistSquared2D(Crop::Cell(R*Crop::Cols+C),Center)<=Radius*Radius)
                Mask|=Bit;
        }
        SetHarvestMask(R,Mask);
    }
    return HarvestCount()-Old;
}

namespace Aurora
{
void FCropStrip::Render(bool Spraying)
{
    Dirty=false;
    if(!Mesh.IsValid()) return;
    const auto* Section=Mesh->GetProcMeshSection(0);
    if(!Section) return;
    if(Standing.IsEmpty())
        for(const auto& V:Section->ProcVertexBuffer)
        {
            Standing.Add(V.Position);
            Gold.Add(V.Color);
        }
    TArray<FVector> Current=Standing;
    TArray<FColor> Color=Gold;
    const int32 Stride=Standing.Num()/FHarvestField::Cols;
    for(int32 I=0;I<FHarvestField::Cols;++I)
    {
        if(!(Mask&(1u<<I))) continue;
        for(int32 K=I*Stride;K<(I+1)*Stride;++K)
        {
            if(Spraying)
            {
                // Use the stalk's original shading for each treated leaf.
                const auto Hue=Gold[K];
                Color[K]=FColor(uint8(Hue.R*.12),uint8(FMath::Min(253.,1.5*Hue.G+18.)),
                                uint8(FMath::Min(230.,.54*Hue.G+12.)));
            }
            else
            {
                const double Z=FHarvestField::Level*100.;
                Current[K].Z=Z+(Current[K].Z-Z)*.097;
                Color[K]=Shade(Gold[K],.44);
            }
        }
    }
    Mesh->UpdateMeshSection(0,Current,{},{},Color,{});
}

namespace Vale
{
void FValley::CropPlot()
{
    if(!City.Owner) return;
    using Crop=FHarvestField;
    const int32 Old=City.Detail,Key=City.PropKey;
    const FVector E=FVector::ForwardVector,S=FVector::RightVector;
    const FColor Earth=RGB(0x744924),Leaf=RGB(0x998038),Amber=RGB(0xD99432);
    const FColor Ivory=RGB(0xFAE8B5),Gold=RGB(0xF9D784),Ink=RGB(0x40503B);
    const double Length=Crop::Cols*Crop::Length;
    FRandomStream Seeds(941307);
    for(int32 R=0;R<Crop::Rows;++R)
    {
        const FVector Start=Crop::Cell(R*Crop::Cols)-E*(Crop::Length*.5);
        City.Stripe(Start+Up(.032),Start+E*Length+Up(.032),Crop::Width-.04,R%2?Earth:Shade(Earth,.83));
        for(double Side:{-1.,1.})
        {
            const FVector Furrow=Start+S*(Side*2.59)+Up(.047);
            City.Stripe(Furrow,Furrow+E*Length,.21,Shade(Earth,.69));
            const FVector Wick=Start+S*(Side*1.1)+Up(.044);
            City.Stripe(Wick,Wick+E*Length,.22,Shade(Leaf,.76));
        }
        for(double Side:{-1.,1.})
        {
            const FVector Pole=Start+E*(Side>0.?Length+.64:-.64);
            City.Box(Pole+Up(.035),FVector(.34,2.86,.064),R%2?Ivory:Amber,EMat::Lamp,E);
            if(R==0||R==Crop::Rows-1)
            {
                const FVector Flag=Pole+S*(R==0?-4.:4.);
                City.Box(Flag+Up(.61),FVector(.13,.18,1.34),Ink);
                City.Box(Flag+Up(1.31),FVector(.27,.34,.32),Amber,EMat::Lamp,E);
            }
            const FVector Mark=Pole+E*(Side*3.61)+Up(.049);
            const FVector Label=Pole+E*(Side*6.85)+Up(.051);
            const TCHAR Number[]={TCHAR('0'+(R+1)/10),TCHAR('0'+(R+1)%10),0};
            City.Stripe(Label-E*1.37,Label+E*1.37,4.16,Ink);
            City.Paint(Label+Up(.017),-E*Side,Number,1.77,Ivory);
            City.Stripe(Mark-S*1.71-E*(Side*1.69),Mark,.27,Ivory);
            City.Stripe(Mark+S*1.71-E*(Side*1.69),Mark,.27,Ivory);
        }
        // A fixed number of vertices per cell allows a single draw per
        // row. Only changed rows upload, even at high physics tick rates.
        City.Detail=20;
        City.PropKey=R;
        for(int32 I=0;I<Crop::Cols;++I)
        {
            const FVector P=Crop::Cell(R*Crop::Cols+I);
            const double Height=Seeds.FRandRange(1.03f,1.23f);
            for(int32 J=-2;J<=2;++J)
            {
                const FVector A=P+S*(J*.965)-E*2.5,B=A+E*5.;
                const double H=Height+Seeds.FRandRange(-.12f,.09f);
                const FColor Tint=Mix(Amber,Gold,Seeds.FRand());
                // Low straw darkens the bottom of each furrow. Above it
                // narrow, staggered ears lean in the prevailing breeze.
                const FVector Top=Up(H*.55)+S*.08;
                City.Quad(A-S*.36,B-S*.36,B+Top,A+Top,Leaf);
                City.Quad(A+Top,B+Top,B+S*.36,A+S*.36,Shade(Tint,.7));
                for(int32 K=0;K<8;++K)
                {
                    const double Offset=Seeds.FRandRange(-.15f,.15f);
                    const double Rise=H+Seeds.FRandRange(-.21f,.22f);
                    const FVector Q=A+E*((K+.5)*.625+Offset)+S*(K%2?-.174:.174);
                    const FVector Axis=Az(K*2.43+Offset);
                    const FVector Root=Q+Up(.11);
                    const FVector Ear=Q+S*(.13+Offset*.5)+E*(.11+Offset)+Up(Rise);
                    const FColor Grain=Mix(Tint,Gold,Seeds.FRandRange(.16f,.82f));
                    City.Quad(Root-Axis*.25,Root+Axis*.25,Ear+Axis*.14,Ear-Axis*.13,
                              K%2?Shade(Tint,.93):Amber);
                    City.Tri(Root-Right(Axis)*.45,Root+Right(Axis)*.45,Ear,Tint);
                    City.Tri(Ear-Axis*.137,Ear+Axis*.143,Ear+Up(.31)+S*.147,Grain);
                }
            }
        }
        City.Detail=Old;
        City.PropKey=Key;
    }
}
}
}
}
