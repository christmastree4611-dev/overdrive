#include "IslandBelvederePrivate.h"
#include "IslandCanopy.h"

namespace OD::Aurora::Belvedere
{
namespace
{
// The road clearance stencil is built once, in 16 m cells. This keeps
// grove placement independent of the number of samples on the two laps.
struct FPark
{
    FDowns& V;
    FCity& City;
    FRandomStream Trees{551901};
    const FColor Sage=RGB(0x72914A),Ochre=RGB(0xD49532),Lime=RGB(0xA3AB45);
    const FColor Fir=RGB(0x2C6341),Oak=RGB(0x4C7536),Terra=RGB(0xBD5423);
    const FColor Yew=RGB(0x214431),Spring=RGB(0x9AAF54);
    static constexpr int32 W=146,H=175;
    TArray<uint8> Mask;

    void Block(FVector A,double Rx,double Ry)
    {
        const int32 X=FMath::RoundToInt((A.X-5440.)/16.);
        const int32 Y=FMath::RoundToInt((A.Y+1320.)/16.);
        const int32 Dx=FMath::CeilToInt((Rx+9.)/16.);
        const int32 Dy=FMath::CeilToInt((Ry+9.)/16.);
        for(int32 J=FMath::Max(0,Y-Dy);J<=FMath::Min(H-1,Y+Dy);++J)
            for(int32 I=FMath::Max(0,X-Dx);I<=FMath::Min(W-1,X+Dx);++I)
                Mask[J*W+I]=1;
    }

    void Stencil()
    {
        Mask.Init(0,W*H);
        for(int32 ID=FBelvedere::Access;ID<=127;++ID)
        {
            const double Radius=ID==FBelvedere::GP?29.:ID==127?12.:17.;
            for(const FVector& P:City.Map.Roads[ID]) Block(P,Radius,Radius);
        }
        Block(FVector(6490.,1066.,0.),606.,205.);
        Block(FVector(6240.,-213.,0.),92.,53.);
        Block(FVector(7512.,791.,0.),67.,79.);
        Block(FVector(7520.,-609.,0.),62.,62.);
        Block(FVector(6507.,-943.,0.),65.,56.);
        Block(FVector(5711.,-158.,0.),56.,81.);
        Block(FVector(5790.,883.,0.),63.,71.);
    }

    void Copse(FVector O,int32 Count,double Spread,FColor Tone,bool Needle)
    {
        for(int32 J=0;J<Count;++J)
        {
            const double T=O.X*.311+2.4*J,Distance=Spread*FMath::Sqrt(double(J)/Count);
            FVector Root=O+Az(T)*(Distance+Trees.FRandRange(-1.3f,1.3f));
            const int32 I=FMath::RoundToInt((Root.X-5440.)/16.);
            const int32 K=FMath::RoundToInt((Root.Y+1320.)/16.);
            if(I<0||I>=W||K<0||K>=H||Mask[I+W*K]) continue;
            FVector N;
            Root.Z=V.Land.Bed(Root.X,Root.Y,&N);
            if(Root.Z<4.11||N.Z<.659) continue;
            const double Height=Trees.FRandRange(9.42f,19.1f)*(1.23-.39*J/Count);
            const double MixLevel=Trees.FRand();
            if(Needle&&J%4!=3)
                Canopy::Pine(City,Root,Height,MixLevel);
            else
                Canopy::Oak(City,Root,Height,Mix(Tone,Fir,.44*MixLevel),T,J%4==0);
        }
    }

    void Build()
    {
        Stencil();
        const FColor Hues[]={Sage,Fir,Ochre,Oak,Terra,Lime,Sage,Yew,Spring,Oak};
        for(int32 I=0;I<319;++I)
        {
            const FVector O(Trees.FRandRange(5530.f,7740.f),Trees.FRandRange(-1236.f,1368.f),0.);
            const int32 Count=Trees.RandRange(6,14);
            const double Span=Trees.FRandRange(22.f,56.f);
            Copse(O,Count,Span,Hues[I%10],I%5==0);
        }
        const FVector Avenues[]={
            {7355.,942.,0.},{7194.,1088.,0.},{7206.,829.,0.},{7294.,718.,0.},
            {7352.,601.,0.},{7431.,552.,0.},{7366.,404.,0.},{7210.,130.,0.},
            {7315.,48.,0.},{7456.,-145.,0.},{7262.,-620.,0.},{6150.,-427.,0.}
        };
        for(int32 I=0;I<int32(UE_ARRAY_COUNT(Avenues));++I)
            Copse(Avenues[I],18,59.,Hues[(I+3)%10],I%3==0);
    }
};

struct FLandmarks
{
    FDowns& V;
    FCity& City;
    FIslandData& Land;

    void Avenue(FVector A,FVector B,int32 Pieces,bool Autumn)
    {
        for(int32 I=0;I<=Pieces;++I)
        {
            FVector P=FMath::Lerp(A,B,double(I)/Pieces);
            P.Z=Land.Bed(P.X,P.Y);
            if(P.Z<4.) continue;
            const double Twist=I*2.41+P.X*.033;
            const FColor Hue=Autumn?RGB(0xBE712B):RGB(0x376338);
            Canopy::Oak(City,P,13.2+2.73*FMath::Cos(Twist),Shade(Hue,.86+.12*FMath::Sin(Twist)),Twist,true);
        }
    }

    void Hedge(FVector A,FVector B,int32 Pieces)
    {
        const FVector F=(B-A).GetSafeNormal2D();
        for(int32 I=0;I<Pieces;++I)
        {
            FVector P=FMath::Lerp(A,B,(I+.5)/Pieces);
            const double H=1.31+.26*FMath::Cos(I*.671);
            P.Z=Land.Bed(P.X,P.Y)+.48*H;
            City.Box(P,FVector(FVector::Dist2D(A,B)/Pieces+.148,1.62,H),V.Fir,EMat::Matte,F);
            City.Box(P+Up(H*.51),FVector(FVector::Dist2D(A,B)/Pieces+.174,1.6,.168),RGB(0x60833B),EMat::Matte,F);
        }
    }

    void Meadows()
    {
        Avenue(FVector(6200.,897.,0.),FVector(6700.,863.,0.),21,true);
        Avenue(FVector(6778.,833.,0.),FVector(6992.,849.,0.),11,false);
        Avenue(FVector(6113.,1220.,0.),FVector(6766.,1215.,0.),34,false);
        Avenue(FVector(6184.,1197.,0.),FVector(6260.,1197.,0.),4,true);
        Avenue(FVector(6814.,1109.,0.),FVector(6980.,1109.,0.),9,false);
        Hedge(FVector(6125.,1191.,0.),FVector(6767.,1191.,0.),89);
        Hedge(FVector(6125.,904.,0.),FVector(6329.,904.,0.),28);
        // Close to the track, put rhythm into the tree line. Small
        // clearings at the crest expose the sea and the opposing bank.
        const FLayout& Circuit=Lap();
        FRandomStream Row(231122);
        for(int32 I=60;I<Circuit.P.Num()-203;I+=4)
        {
            const double S=Circuit.S[I];
            if(S<372.||(S>5740.&&S<6250.)) continue;
            const double Side=I%8?1.:-1.;
            if(Side>0.&&((S>543.&&S<729.)||(S>2210.&&S<2366.)||
                (S>3345.&&S<3531.)||(S>4562.&&S<4756.))) continue;
            if((I/14)%5==0) continue;
            FVector P=Circuit.P[I]+Circuit.Across[I]*(Side*Row.FRandRange(36.4f,49.1f));
            if(P.X>7058.&&P.Y>885.) continue;
            FVector Normal;
            P.Z=Land.Bed(P.X,P.Y,&Normal);
            if(P.Z<4.72||Normal.Z<.72) continue;
            const double Height=Row.FRandRange(10.7f,16.9f);
            if(S>3980.&&S<5100.) Canopy::Pine(City,P,Height,Row.FRand());
            else
            {
                const FColor Hue=(I/14)%4?RGB(0x527F37):RGB(0xC7862A);
                Canopy::Oak(City,P,Height,Hue,I*.411,true);
            }
        }
    }
};
}

void Parkland(FDowns& V)
{
    if(!V.City.Owner) return;
    FPark Site{V,V.City};
    Site.Build();
    FLandmarks Grounds{V,V.City,V.Land};
    Grounds.Meadows();
}
}
