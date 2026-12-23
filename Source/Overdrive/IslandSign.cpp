#include "IslandPrivate.h"

namespace OD::Aurora
{
// A small original monoline alphabet for physical signs. Pairs of digits trace a
// stroke on a four-by-six grid, spaces lift the pen. No runtime font or textures.
static const char* Shape(TCHAR Letter)
{
    static const char* Letters[]={
        "0602204246 0343", "06003041423303 3344453606", "40301001051646",
        "06002042442606", "40000646 0333", "400006 0333",
        "401001051636454323", "0006 4046 0343", "0040 2026 0646",
        "00404145361605", "0006 400346", "000646",
        "0600234046", "06004640", "103041453616050110", "06003041423303",
        "103041453616050110 2346", "06003041423303 2346", "40100102133344453606",
        "0040 2026", "000516364540", "002640", "0005234540", "0046 4006",
        "002340 2326", "00400646"
    };
    static const char* Numbers[]={
        "103041453616050110", "012026 0646", "00103041420646",
        "003041423313 3344453606", "300444 3036",
        "4000033344453606", "40100105163645443303",
        "004016", "103041423313020110 1304051636454433", "06364541301001021343"
    };
    if(Letter>='A'&&Letter<='Z') return Letters[Letter-'A'];
    if(Letter>='0'&&Letter<='9') return Numbers[Letter-'0'];
    if(Letter=='-') return "0343";
    if(Letter=='/') return "0640";
    if(Letter=='>') return "004306";
    if(Letter=='<') return "400346";
    return "";
}

void FCity::Text(FVector C,FVector Out,const TCHAR* Word,double Height,FColor Color,EMat M)
{
    Letters(C,-Right(Out),FVector::UpVector,Out,Word,Height,Color,M);
}

void FCity::Paint(FVector C,FVector Facing,const TCHAR* Word,double Height,FColor Color)
{
    Letters(C,Right(Facing),Facing,FVector::UpVector,Word,Height,Color,EMat::Matte);
}

void FCity::Letters(FVector C,FVector Along,FVector Vertical,FVector Out,const TCHAR* Word,double Height,FColor Color,EMat M)
{
    if(!Owner) return;
    const int32 Count=FCString::Strlen(Word);
    const double Unit=Height/6.,Spacing=Unit*5.95,Radius=Unit*.47;
    FVector Left=C-Along*((Count-1)*Spacing*.5+2.*Unit)+Vertical*(3.*Unit);
    for(int32 I=0;I<Count;++I)
    {
        const char* S=Shape(Word[I]);
        bool First=true;
        FVector Last=FVector::ZeroVector;
        while(*S)
        {
            if(*S==' ') { First=true; ++S; continue; }
            if(!S[1]) break;
            const FVector V=Left+Along*(Unit*(S[0]-'0'))-Vertical*(Unit*(S[1]-'0'));
            if(!First)
            {
                const FVector D1=(V-Last).GetSafeNormal();
                const FVector Extend=D1*(Radius*.61),Side=(Out^D1)*Radius;
                Quad(Last-Extend-Side,V+Extend-Side,V+Extend+Side,Last-Extend+Side,Color,M);
            }
            Last=V;
            First=false;
            S+=2;
        }
        Left+=Along*Spacing;
    }
}

void FCity::Board(FVector C,FVector Out,double Width,double Height,const TCHAR* Word,FColor Panel,FColor Ink)
{
    const FVector X=Right(Out);
    Box(C,FVector(Width,.28,Height),Panel,EMat::Matte,X,true);
    Box(C+Up(Height*.475),FVector(Width,.35,Height*.05),Ink,EMat::Lamp,X);
    const double Size=FMath::Min(Height*.50,Width*.84/FMath::Max(1,FCString::Strlen(Word)));
    Text(C+Out*.177,Out,Word,Size,Ink);
}

void FCity::Signal(FVector Center,FVector Forward)
{
    if(!Owner) return;
    if(D.Signals.IsEmpty()) D.Signals.SetNum(12);
    const int32 GroupID=FMath::RoundToInt((Center.X+600.)/400.)+4*FMath::RoundToInt((Center.Y+400.)/400.);
    const int32 Saved=Detail;
    const FVector Side=Right(Forward);
    const FVector Base=Center-Forward*13.9+Side*13.6;
    const FVector Mast=Base+Up(7.4);
    const FColor Steel=RGB(0x53616A),Dark=RGB(0x243440);
    Pole(Base,Mast,.16,.115,Steel,5);
    Pole(Mast,Mast-Side*10.9,.14,.085,Steel,5);
    for(double Span:{5.1,10.2})
    {
        const FVector Lamp=Mast-Side*Span-Up(.68);
        Box(Lamp,FVector(.38,.67,1.62),Dark,EMat::Matte,Forward,true);
        Detail=12;
        PropKey=GroupID;
        D.Signals[GroupID].Direction.Add(FMath::Abs(Forward.X)>.5?1:0);
        for(int32 I=0;I<3;++I)
        {
            const FVector Glass=Lamp-Forward*.212+Up((I-1)*.48);
            const FColor Hue=I==0 ? RGB(0x29CA96) : I==1 ? RGB(0x5F4935) : RGB(0x6A322F);
            for(int32 K=0;K<8;++K)
            {
                const auto Edge=[&](int32 L)
                {
                    const double U=L*.25*PI;
                    return Glass+Side*(.177*FMath::Cos(U))+Up(.177*FMath::Sin(U));
                };
                Tri(Glass,Edge(K),Edge(K+1),Hue,EMat::Lamp);
            }
        }
        Detail=Saved;
    }
    static const TCHAR* Avenues[]={TEXT("WEST ST"),TEXT("AVIATION"),TEXT("QUAY ST"),
        TEXT("PORT AV"),TEXT("PALMS AV"),TEXT("VISTA ST"),TEXT("NEON ST")};
    static const TCHAR* Streets[]={TEXT("SUNSET"),TEXT("CIVIC ST"),TEXT("GARDEN")};
    const int32 X=FMath::Clamp(FMath::RoundToInt(Center.X/200.)+3,0,6);
    const int32 Y=FMath::Clamp(FMath::RoundToInt(Center.Y/400.)+1,0,2);
    const TCHAR* Street=FMath::Abs(Forward.X)>.5?Avenues[X]:Streets[Y];
    Board(Mast-Side*2.30-Up(.55),-Forward,4.55,.96,Street,RGB(0x165648),RGB(0xDBE2DD));
}
}
