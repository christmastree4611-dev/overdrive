#include "IslandPrivate.h"

namespace OD::Aurora
{
void FCity::Banner(FVector P,FVector Out,int32 Style)
{
    if(!Owner) return;
    const FColor Steel=RGB(0x485866),Ink=RGB(0x20374B),Ivory=RGB(0xE9E8DB);
    const FColor Color=P.Y<-430.?RGB(0x24BEAD):P.X>420.?RGB(0xEB4B68):
                       P.Y>345.?RGB(0x6FAB57):P.X<-435.?RGB(0x3F95D6):RGB(0xF4AF2B);
    const FVector Across=Right(Out),Bar=Across*(Style%2?1.:-1.);
    const FVector Top=P+Up(7.6),A=Top+Bar*.24,B=Top+Bar*1.98;
    const FVector Fold=Out*.18-Up(3.7);
    Pole(Top,Top+Bar*2.11,.055,.055,Steel,4);
    Quad(A,B,B+Fold,A+Fold,Color);
    for(double S:{-1.,1.})
    {
        const FVector Offset=Out*(S*.023);
        // A coastal sunrise split by three diagonal racing stripes.
        const FVector Mid=(A+B)*.5+Offset;
        for(int32 K=0;K<9;++K)
        {
            const auto Arc=[&](int32 I)
            {
                const double Angle=PI*I/9.;
                return Mid+Across*(.65*FMath::Cos(Angle))+Fold*(.34-.17*FMath::Sin(Angle));
            };
            Tri(Mid+Fold*.34,Arc(K),Arc(K+1),Ivory);
        }
        for(int32 K=0;K<3;++K)
        {
            const FVector Q=Mid+Fold*(.49+.127*K);
            const FVector D1=Across*.68+Fold*.062;
            Quad(Q-D1,Q+D1,Q+D1+Fold*.078,Q-D1+Fold*.078,Ink);
        }
    }
}

void FCity::Beltway()
{
    const FVector East=FVector::ForwardVector,South=FVector::RightVector;
    const FColor Steel=RGB(0x435466),Silver=RGB(0xCBD1CB),White=RGB(0xE7F0DE);
    const FColor Teal=RGB(0x176C64),Royal=RGB(0x1E5279),Amber=RGB(0xFFAF32);

    const auto Gantry=[&](FVector C,FVector F,const TCHAR* Forward,const TCHAR* Reverse)
    {
        const FVector R=Right(F);
        for(double S:{-1.,1.})
        {
            const FVector P=C+R*(S*18.85);
            Solid(P+Up(1.2),FVector(1.83,1.83,2.5),Silver,EMat::Matte,F,false);
            Solid(P+Up(7.),FVector(.69,.69,9.5),Steel,EMat::Matte,F,false);
            Pole(P+Up(2.8),P+Up(3.7),.56,.56,Amber,6);
            Box(P+Up(11.74),FVector(1.91,1.91,.41),Silver);
        }
        Box(C+Up(10.4),FVector(38.36,.74,1.3),Steel,EMat::Matte,R,true);
        D.Wall(C+Up(10.4),FVector(38.36,1.81,3.89),R,false);
        for(double S:{-1.,1.})
        {
            const FVector Face=-F*S;
            const FVector P=C+Face*1.26+R*(S*8.46)+Up(10.57);
            const FVector X=R*S;
            const TCHAR* Name=S>0.?Forward:Reverse;
            Box(P,FVector(16.94,.26,4.31),Teal,EMat::Matte,X,true);
            Box(P-X*6.1+Face*.16,FVector(3.78,.14,3.65),Royal,EMat::Matte,X);
            Text(P-X*6.1+Face*.257,Face,TEXT("A1"),1.26,White);
            Text(P+X*2.07+Face*.164+Up(.36),Face,Name,
                 FMath::Min(1.58,11.58/FMath::Max(1,FCString::Strlen(Name))),White);
            for(double U:{-1.,1.})
            {
                Box(P+Up(U*2.05),FVector(17.,.31,.11),White,EMat::Lamp,X);
                Box(P+X*(U*8.42),FVector(.13,.31,4.14),White,EMat::Lamp,X);
            }
            for(double T:{-.81,4.85})
            {
                const FVector V=P+Face*.175+X*T-Up(1.27);
                Box(V+Up(.28),FVector(.24,.035,.43),White,EMat::Lamp,X);
                Tri(V-X*.51+Up(.10),V-Up(.45),V+X*.51+Up(.10),White,EMat::Lamp);
            }
            Pole(P-X*6.,P-X*6.-Face*1.12,.21,.21,Steel,5);
            Pole(P+X*6.,P+X*6.-Face*1.12,.21,.21,Steel,5);
        }
    };
    Gantry(Flat(-1154.,-800.),East,TEXT("CENTRAL"),TEXT("AIRPORT"));
    Gantry(Flat(1098.,-800.),East,TEXT("VECTOR"),TEXT("MARINA"));
    Gantry(Flat(2600.,-330.),South,TEXT("EASTPORT"),TEXT("SUNSET"));
    Gantry(Flat(2600.,1130.),South,TEXT("BASIN"),TEXT("EASTPORT"));
    Gantry(Flat(566.,1800.),East,TEXT("OCHRE"),TEXT("MIRADOR"));
    Gantry(Flat(-1110.,1800.),East,TEXT("MIRADOR"),TEXT("CEDAR"));
    Gantry(Flat(-2600.,1120.),South,TEXT("KESTREL"),TEXT("AIRPORT"));
    Gantry(Flat(-2600.,-320.),South,TEXT("GRAND PRIX"),TEXT("SUNSET"));

    // Continuous edge shoulders and reflective bend markers. Keep junctions,
    // slip roads, test gates and the elevated approaches open.
    const auto& Route=Map.Roads[16];
    Detail=1;
    double SinceMarker=0.;
    for(int32 I=1;I<Route.Num();++I)
    {
        const FVector A=Route[I-1],B=Route[I];
        const FVector F=(B-A).GetSafeNormal2D(),R=Right(F);
        const double L=FVector::Dist2D(A,B);
        const bool Arc=L<32.;
        const int32 Samples=FMath::CeilToInt(L/33.);
        for(int32 J=1;J<=Samples;++J)
        {
            const FVector Start=FMath::Lerp(A,B,double(J-1)/Samples);
            const FVector End=FMath::Lerp(A,B,double(J)/Samples);
            SinceMarker+=L/Samples;
            for(double S:{-1.,1.})
            {
                const FVector Verge=(Start+End)*.5+R*(S*17.1);
                if(S<0.&&Verge.Y< -742.&&Verge.X>2260.) continue;
                if(S<0.&&Verge.X>2580.&&Verge.Y>1498.&&Verge.Y<1632.) continue; // Pump Road merge
                if(Verge.Y< -805.&&Verge.X> -2320.&&Verge.X< -1980.) continue;
                if(Verge.Y>1760.&&((Verge.X>1200.&&Verge.X<1880.)||(Verge.X<-1370.&&Verge.X>-1870.))) continue;
                if(!Open(Verge,15.,0,15)||!Open(Verge,15.,17)) continue;
                if(D.Bed(Verge.X,Verge.Y)<3.5) continue;
                const FVector Outside=R*(S*16.93)-Up(.024);
                Stripe(Start+Outside,End+Outside,2.1,RGB(0x77787A),EMat::Road);
                if(Arc&&S<0.)
                {
                    const FVector Edge=Verge+R*(S*1.56);
                    Box(Edge+Up(.76),FVector(L/Samples+.25,.27,.43),Silver,EMat::Metal,F);
                    Box(Edge+Up(.71)-R*(S*.15),FVector(L/Samples+.25,.05,.14),Steel,EMat::Matte,F);
                    Box(Edge+Up(.42),FVector(.31,.36,1.),Steel,EMat::Matte,F);
                    D.Wall(Edge+Up(.5),FVector(L/Samples+.28,.34,.98),F,false);
                    if(I%3==0)
                    {
                        Pole(Edge,Edge+Up(3.),.091,.081,Steel,4);
                        Board(Edge+Up(2.4),-F,3.14,1.63,TEXT(">>"),Steel,Amber);
                        Board(Edge+Up(2.4)+F*.35,F,3.14,1.63,TEXT("<<"),Steel,Amber);
                    }
                }
                else if(SinceMarker>=87.)
                    Loose(Verge+R*(S*1.31),EProp::Guide,F,TEXT(""),S>0.?Amber:RGB(0xEB6542));
            }
            if(SinceMarker>=87.) SinceMarker=0.;
        }
    }
    Detail=0;
}
}
