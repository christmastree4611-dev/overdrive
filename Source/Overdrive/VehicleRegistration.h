#pragma once

#include "VehicleDesign.h"

namespace OD::Coachwork::Registration {
// A compact stamped alphabet. A through Y are points on a five by five
// drafting grid. A space lifts the tool between disconnected strokes.
inline const char* Glyph(TCHAR C)
{
    static constexpr const char* Shapes[]={
        "FBDJTXVPF", "GCW UY", "FBDJONPUY", "ABDJNK NTXVU", "AKO EY",
        "EAKNTXVU", "DBFPVXTNK", "AEW", "KNJDBFK PVXTNKP", "OKFBDJTXV",
        "UFBDJY KO", "UADJNK NTXU", "JDBFPVXT", "UADJTXU", "EAKU YU KN",
        "UAE KN", "JDBFPVXTO MO", "AU EY KO", "AE CW UY", "BETXVP",
        "AU EK KY", "AUY", "UAM EY ME", "UAYE", "FBDJTXVPF",
        "UADJNK", "FBDJTXVPF MY", "UADJNK MY", "JDBFKN OTXVP NO", "AE CW",
        "APVXTE", "AWE", "AUMYE", "AY EU", "AMW EM", "AEUY"
    };
    return C>='0'&&C<='9'?Shapes[C-'0']:C>='A'&&C<='Z'?Shapes[10+C-'A']:"";
}

// A plate belongs to the model and its paint. Independent of spawn order,
// random streams and player names, it survives garage previews and replays.
inline void Code(const FDesign& D,TCHAR (&Text)[7])
{
    const FString Tag=D.Spec.Id.ToUpper();
    const int Last=Tag.Len()-1;
    Text[0]=Last>=0?Tag[0]:'P';
    Text[1]=Last>1?Tag[1]:'A';
    Text[2]=Last>0?Tag[Last]:'R';
    for (int I=1;I<Last;I++)
    {
        const TCHAR C=Tag[I];
        if (C!='A'&&C!='E'&&C!='I'&&C!='O'&&C!='U') {Text[1]=C;break;}
    }
    uint32 Serial=17;
    for (TCHAR C:Tag) Serial=Serial*37+uint32(C);
    const FColor Coat=D.Paint.Color;
    Serial+=Coat.R*353+Coat.G*167+Coat.B*53;
    for (int I=5;I>=3;I--) { Text[I]=TCHAR('0'+Serial%10); Serial/=10; }
    Text[6]=0;
}

inline void Fit(FDesign& D,FMesh& M,P At,double Scale=1.)
{
    const bool Period=D.PeriodCabin(),Commercial=D.Commercial();
    const bool Dark=Period||(!Commercial&&!D.Profile);
    const FFinish Light(235,238,222,EMat::Matte),Navy(16,24,38,EMat::Matte);
    const FFinish Face=Dark?Navy:Commercial?FFinish(251,188,56,EMat::Matte):Light;
    const FFinish Ink=Dark?(Period?FFinish(244,204,112,EMat::Matte):Light):Navy;
    const FFinish Tab=Period?FFinish(104,42,33,EMat::Matte):FFinish(6,96,169,EMat::Matte);
    auto Q=[&](double Right,double Height,double Depth=0.){return At+P(-Depth,Right,Height)*Scale;};
    M.Press(Period?Gold:Grey,Q(0,0,-.019),P(.046,.425,.128)*Scale,.009*Scale,.396);
    M.Block(Face,Q(0,0,.006),P(.011,.407,.107)*Scale);
    M.Block(Tab,Q(-.177,0,.012),P(.004,.043,.101)*Scale);
    auto Stroke=[&](FFinish Tone,P From,P To,double Width)
    {
        const P Step=(To-From).GetSafeNormal()*(Scale*Width*.5);
        if (Step.IsNearlyZero()) return;
        const P Edge=X^Step;
        M.Quad(Tone,From-Step+Edge,To+Step+Edge,To+Step-Edge,From-Step-Edge,-X);
    };
    Stroke(Light,Q(-.192,.011,.017),Q(-.177,-.008,.017),.006);
    Stroke(Light,Q(-.177,-.008,.017),Q(-.162,.011,.017),.006);
    Stroke(Amber,Q(-.185,-.019,.018),Q(-.169,-.019,.018),.0064);
    for (double Side:{-1.,1.}) M.Rod(Gun,Q(.197,.036*Side,.011),Q(.197,.036*Side,.016),.0049*Scale,6);
    TCHAR Text[7];
    Code(D,Text);
    constexpr double Axis[]={0.,.205,.5,.795,1.};
    for (int I=0;I<6;I++)
    {
        const double Left=-.132+I*.052+(I>2?.013:0.);
        auto Point=[&](char Dot){
            const int K=Dot-'A';
            return Q(Left+.034*Axis[K%5],.031-.062*Axis[K/5],.015);
        };
        const char* Path=Glyph(Text[I]);
        for (;*Path;Path++)
        {
            if (*Path==' '||Path[1]==0||Path[1]==' ') continue;
            Stroke(Ink,Point(*Path),Point(Path[1]),.0092);
        }
    }
    M.Block(Ink,Q(.021,0,.015),P(.004,.011,.009)*Scale);
}
}
