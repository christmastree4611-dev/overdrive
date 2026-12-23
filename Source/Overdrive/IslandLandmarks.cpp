#include "IslandPrivate.h"

namespace OD::Aurora
{
bool FCity::Landmark(FVector Base,FVector Size,int32 Style)
{
    const int32 X=FMath::RoundToInt(Base.X),Y=FMath::RoundToInt(Base.Y);
    if(X==-59&&Y==-341)
    {
        Showroom();
        return true;
    }
    if(FMath::Abs(X)>800) return false;
    const bool Round=(X==-259&&Y==-59)||(X==341&&Y==-259)||(X==459&&Y==141)||
        (X==-341&&Y==259)||(X==659&&Y==459)||(X==-659&&Y==459)||(X==141&&Y==59);
    const bool Deco=Y==-541 && (X==-741||X==-659||X==-459||X==-259||X==-59||X==141||
        X==341||X==459||X==541||X==659||X==741);
    if(!Round&&!Deco) return Neighborhood(Base,Size,Style);
    const FVector East=FVector::ForwardVector,North=-FVector::RightVector;
    const FColor Ink=RGB(0x274053),Sea=RGB(0x398899),Pearl=RGB(0xEBEBDD),Copper=RGB(0xA76441);
    const FColor Lime=RGB(0xA4EF75),Jade=RGB(0x38D7B9),Rose=RGB(0xFC5772),Ice=RGB(0xB9EAFC);
    const FColor Accent=Style<2?Rose:Style==2?Lime:Jade;
    if(Round)
    {
        constexpr int32 Facets=20;
        const double R=FMath::Min(Size.X,Size.Y)*.46;
        const bool SkyportRoof=X==141&&Y==59;
        const double H=SkyportRoof?164.-Base.Z:FMath::Clamp(Size.Z*1.18+14.,46.,154.);
        const double FloorPitch=(H-8.)/FMath::FloorToInt((H-8.)/4.05);
        const FVector RoofCenter=Base+Up(H);
        const FColor Tint=Style%2?RGB(0x39769B):RGB(0x387C7A);
        const auto Band=[&](double Elevation,double Radius,double Thickness,FColor Color,EMat MaterialType)
        {
            Pole(Base+Up(Elevation),Base+Up(Elevation+Thickness),Radius,Radius,Color,Facets,MaterialType);
        };
        for(double Z=8.;Z<H-.1;Z+=FloorPitch)
        {
            const bool Major=FMath::RoundToInt((Z-8.)/FloorPitch)%4==0;
            Band(Z,R+(Major?.47:.08),Major?.85:.27,Major?Pearl:Ink,EMat::Matte);
        }
        Band(.0,R+1.82,.68,Ink,EMat::Matte);
        Band(4.31,R+1.83,3.69,Ink,EMat::Matte);
        Band(5.17,R+1.97,.26,Accent,EMat::Lamp);
        Band(7.4,R+2.95,.56,Pearl,EMat::Matte);
        Ring(Base+Up(7.96),R-.21,3.19,Pearl,Facets);
        Band(H-.71,R+.63,1.06,Pearl,EMat::Matte);
        Ring(RoofCenter+Up(.35),0.,R+.63,Ink,Facets);
        Band(H+.36,R+.55,.51,Accent,EMat::Lamp);
        Ring(RoofCenter+Up(.87),R+.15,.4,Pearl,Facets);
        FRandomStream Rooms(X*1024+Y);
        for(int32 I=0;I<Facets;++I)
        {
            const FVector F=Az(I*2.*PI/Facets),G=Az((I+1)*2.*PI/Facets);
            const FVector Out=(F+G).GetSafeNormal(),Along=Right(Out);
            const FVector A=Base+F*R,B=Base+G*R;
            const FVector W=Along*.19;
            Quad(A+Up(7.8),B+Up(7.8),B+Up(H),A+Up(H),Tint,EMat::Glass);
            Pole(A+Up(7.75),A+Up(H),.27,.27,I%4?Ink:Pearl,5);
            const FVector C=A+F*1.81,D1=B+G*1.81;
            Pole(C,C+Up(7.71),.46,.46,Pearl,6);
            ShopGlass(C+W+Up(.65),D1-W+Up(.65),3.71,Sea,Style+I/3);
            D.Wall((C+D1)*.5+Up(3.9),FVector(FVector::Dist(C,D1)+.17,.64,7.8),Along,false);
            D.Wall((A+B)*.5+Up((H+8.)*.5),FVector(FVector::Dist(A,B)+.28,.64,H-8.),Along,false);
            D.Face(RoofCenter+Up(.35),RoofCenter+F*(R+.63)+Up(.35),RoofCenter+G*(R+.63)+Up(.35),ESurface::Asphalt);
            if(!Owner) continue;
            if(I%5==0)
            {
                Board((C+D1)*.5+Out*.38+Up(6.39),Out,8.33,1.83,TEXT("HALO"),Ink,Ice);
                D.StreetLight((C+D1)*.5+Out*1.88+Up(5.),Ice,79.f,14.f);
            }
            Detail=3;
            for(double Z=8.;Z<H-1.;Z+=FloorPitch)
            {
                if(Rooms.FRand()>.37f) continue;
                const FVector L=FMath::Lerp(A,B,.12)+Out*.09+Up(Z+1.13);
                const FVector M=FMath::Lerp(A,B,.88)+Out*.09+Up(Z+1.13);
                const FVector Top=Up(FloorPitch*.5);
                const FColor Glow=Shade(Rooms.FRand()>.33f?Ice:RGB(0xFFD092),Rooms.FRandRange(.31f,.79f));
                Quad(L,M,M+Top,L+Top,Glow,EMat::Lamp);
            }
            Detail=0;
        }
        if(SkyportRoof) return true;
        Ring(RoofCenter+Up(.38),R*.61,.5,Pearl);
        Paint(RoofCenter+Up(.43),East,TEXT("H"),R*.63,Pearl);
        for(double S:{-1.,1.})
        {
            const FVector P=RoofCenter+North*(S*R*.84);
            Pole(P,P+Up(13.),.48,.16,Ink);
            Box(P+Up(13.3),FVector(.51,.51,.61),Rose,EMat::Lamp);
        }
        return true;
    }

    // Tiered hotels along the beachfront. Arched shaded storefronts meet
    // horizontal balcony bands and individually lettered illuminated spines.
    const FColor Pastel[]={RGB(0xE5AA92),RGB(0x90CFC1),RGB(0xF3DDA3),RGB(0xCCD2EC),RGB(0xF2BBC4)};
    const TCHAR* Names[]={TEXT("SOL"),TEXT("VISTA"),TEXT("CORAL"),TEXT("DUNE"),TEXT("LIDO")};
    const FColor Stucco=Pastel[Style];
    const double W=Size.X,L=Size.Y,H=FMath::Clamp(Size.Z,20.,47.);
    const FVector Front=Base+North*(L*.5),Top=Base+Up(H);
    Solid(Base+Up(H*.5),FVector(W,L,H),Stucco);
    Solid(Top+Up(1.72),FVector(W*.71,L*.77,3.44),Pearl);
    Solid(Top+Up(4.47),FVector(W*.52,L*.54,2.07),Stucco);
    Box(Top+Up(5.64),FVector(W*.54,L*.56,.41),Pearl);
    const int32 Bays=FMath::RoundToInt(W/7.4);
    const double Pitch=W/Bays;
    for(int32 I=0;I<Bays;++I)
    {
        const FVector Center=Front+East*(-W*.5+(I+.5)*Pitch);
        const FVector P=Center-East*(Pitch*.5);
        ShopGlass(P+North*.08+East*.22+Up(.44),P+North*.08+East*(Pitch-.22)+Up(.44),4.24,Sea,Style+I);
        Box(P+North*.81+Up(2.14),FVector(.51,1.71,4.28),Pearl);
        Detail=1;
        const FVector Hub=Center+North*1.52+Up(3.6);
        const auto Arc=[&](int32 J)
        {
            const double A=J*PI/8.;
            return Hub+East*((Pitch-.5)*.5*FMath::Cos(A))+Up(1.78*FMath::Sin(A));
        };
        for(int32 J=0;J<8;++J) Pole(Arc(J),Arc(J+1),.29,.29,Pearl,4);
        Detail=0;
        if(I%2==0&&Owner) D.StreetLight(Hub+North*.15+Up(1.06),RGB(0xFFD295),86.f,13.f);
    }
    for(double Z=6.;Z<H-2.84;Z+=3.84)
    {
        Box(Base+Up(Z),FVector(W+2.04,L+2.04,.48),Pearl,EMat::Matte,East,true);
        Box(Front+Up(Z+.62)+North*1.08,FVector(W+2.12,.37,.52),Accent);
        for(double S:{-1.,1.})
        {
            Box(Base+Up(Z+1.96)+North*(L*.5+.07)*S,FVector(W-1.,.28,1.94),Sea,EMat::Glass);
            Box(Base+Up(Z+1.96)+East*(W*.5+.07)*S,FVector(.28,L-1.,1.94),Sea,EMat::Glass);
        }
        for(int32 J=0;J<Bays;++J)
        {
            const FVector Q=Front+East*(-W*.5+(J+.5)*Pitch)+North*.22+Up(Z+.94);
            Box(Q+Up(.99)+East*(Pitch*.5),FVector(.59,.22,2.21),Pearl);
            if((J+Style+FMath::FloorToInt(Z))%3!=0) continue;
            Detail=3;
            Quad(Q-East*(Pitch*.31),Q+East*(Pitch*.31),Q+East*(Pitch*.31)+Up(1.7),Q-East*(Pitch*.31)+Up(1.7),
                 RGB(0x967250),EMat::Lamp);
            Detail=0;
        }
    }
    const FVector Spine=Front+North*1.7+Up(5.6);
    Box(Spine+Up(H*.56),FVector(7.4,2.48,H*1.12),Pearl);
    Box(Spine+North*1.32+Up(H*.47),FVector(4.5,.24,H*.91),Ink);
    const int32 Count=FCString::Strlen(Names[Style]);
    const double Spacing=FMath::Min(4.64,H*.78/Count);
    for(int32 J=0;J<Count;++J)
    {
        const TCHAR Letter[]={Names[Style][J],0};
        const FVector Q=Spine+North*1.52+Up(H*.47+((Count-1)*.5-J)*Spacing);
        Text(Q,North,Letter,Spacing*.76,Accent,EMat::Neon);
    }
    for(double S:{-1.,1.})
    {
        const FVector Rib=Spine+East*(S*3.18)+North*1.27;
        Box(Rib+Up(H*.53),FVector(.38,.17,H*1.04),Accent,EMat::Lamp);
        Pole(Rib+Up(H),Rib+Up(H+4.),.16,.13,Copper,5);
    }
    return true;
}
}
